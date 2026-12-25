#include "Frameworks/GameModes/TDGameMode.h"

#include "Actors/GeProjectileBase.h"
#include "Actors/Tower/TDTowerBase.h"
#include "Camera/TDCameraPawn.h"
#include "Card/TDCardDeckComponent.h"
#include "Characters/Enemies/TDEnemyBase.h"
#include "Containers/Ticker.h"
#include "Controllers/TDPlayerControllerBase.h"
#include "DeveloperSettings/TDGameSettings.h"
#include "EngineUtils.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "Utils/GeDebugHelper.h"
#include "Utils/GeWorldHelper.h"
#include "Wave/TDWaveSubsystem.h"

ATDGameMode::ATDGameMode()
{
	PlayerControllerClass = ATDPlayerControllerBase::StaticClass();
	PlayerStateClass = ATDPlayerStateBase::StaticClass();
	GameStateClass = ATDGameStateBase::StaticClass();
	DefaultPawnClass = ATDCameraPawn::StaticClass();
}

void ATDGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (ATDGameStateBase* TDGameState = GetGameState<ATDGameStateBase>())
	{
		TDGameState->OnBaseHealthChanged.AddUObject(this, &ThisClass::HandleBaseHealthChanged);
		TDGameState->OnWaveMirrorChanged.AddUObject(this, &ThisClass::HandleWaveMirrorChanged);
	}
}

/**********************************************************************/
/*                            Base Health                             */
/**********************************************************************/

void ATDGameMode::HandleBaseHealthChanged(int32 NewBaseHealth)
{
	// 掉血不是判负条件，归零才是；重开一局时基地血从 0 抬回上限也会走这里
	if (NewBaseHealth > 0)
	{
		return;
	}

	EndGame(ETDGameResult::Defeat);
}

/**********************************************************************/
/*                            Game Result                             */
/**********************************************************************/

void ATDGameMode::EndGame(ETDGameResult Result)
{
	ATDGameStateBase* TDGameState = GetGameState<ATDGameStateBase>();
	if (!TDGameState || Result == ETDGameResult::None || TDGameState->IsGameEnded())
	{
		return;
	}

	TDGameState->SetGameResultOnServer(Result);

	// 结束后不再推进波次：摘掉定时器、清空存活计数，否则失败后场上怪死光还会走清场 / 排下一波
	if (UTDWaveSubsystem* Waves = GetWorld() ? GetWorld()->GetSubsystem<UTDWaveSubsystem>() : nullptr)
	{
		Waves->HandleGameEnded();
	}

	// 结束这一刻起速度控制失效：2 倍速的残局回到 1x，结算面板在正常速度下看
	ResetTimeControlOnServer();

	Debug::Print(
		Result == ETDGameResult::Victory ? TEXT("[Game] 胜利：全部波次清完") : TEXT("[Game] 失败：基地被摧毁"),
		TEXT("TD.GameOver"), 8.f, Result == ETDGameResult::Victory ? FColor::Green : FColor::Red);
}

void ATDGameMode::RestartMatch()
{
	UWorld* World = GetWorld();
	if (!World || !HasAuthority())
	{
		return;
	}

	ResetTimeControlOnServer();

	// 先把场上能残留的东西全收起来再统一销毁（边遍历边 Destroy 会改动 Actor 列表）；塔的 EndPlay 会放开格子占用
	TArray<AActor*> ActorsToDestroy;
	for (TActorIterator<ATDTowerBase> It(World); It; ++It)
	{
		ActorsToDestroy.Add(*It);
	}
	for (TActorIterator<ATDEnemyBase> It(World); It; ++It)
	{
		ActorsToDestroy.Add(*It);
	}
	for (TActorIterator<AGeProjectileBase> It(World); It; ++It)
	{
		ActorsToDestroy.Add(*It);
	}
	for (AActor* Actor : ActorsToDestroy)
	{
		if (IsValid(Actor))
		{
			Actor->Destroy();
		}
	}

	// 先复位结果，后面的复位回调（基地血抬满等）才不会被当成又一次结束
	if (ATDGameStateBase* TDGameState = GetGameState<ATDGameStateBase>())
	{
		TDGameState->ResetGameResultOnServer();
		TDGameState->ServerResetBaseHealth();
	}

	if (AGameStateBase* WorldGameState = World->GetGameState())
	{
		for (APlayerState* PlayerState : WorldGameState->PlayerArray)
		{
			if (ATDPlayerStateBase* TDPlayerState = Cast<ATDPlayerStateBase>(PlayerState))
			{
				TDPlayerState->ServerResetGold();
			}
		}
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (const ATDPlayerControllerBase* Controller = Cast<ATDPlayerControllerBase>(It->Get()))
		{
			if (UTDCardDeckComponent* CardDeck = Controller->GetCardDeck())
			{
				CardDeck->ResetCooldownsOnServer();
			}
		}
	}

	if (UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>())
	{
		Waves->ResetForRestart();
	}

	Debug::Print(TEXT("[Game] 重开一局"), TEXT("TD.GameOver"), 4.f, FColor::Cyan);
}

void ATDGameMode::HandleWaveMirrorChanged()
{
	const ATDGameStateBase* TDGameState = GetGameState<ATDGameStateBase>();
	if (TDGameState && TDGameState->GetWaveState() == ETDWaveState::Victory)
	{
		EndGame(ETDGameResult::Victory);
	}
}

/**********************************************************************/
/*                            Time Control                            */
/**********************************************************************/

void ATDGameMode::TogglePauseOnServer(APlayerController* Requester)
{
	UWorld* World = GetWorld();
	ATDGameStateBase* TDGameState = GetGameState<ATDGameStateBase>();
	AWorldSettings* WorldSettings = World ? World->GetWorldSettings() : nullptr;
	if (!Requester || !TDGameState || !WorldSettings || TDGameState->IsGameEnded())
	{
		return;
	}

	// 暂停与倍速都只写在 WorldSettings 上（同一通道原子复制，客户端靠它一起停 / 一起变快）
	const bool bNewPaused = WorldSettings->GetPauserPlayerState() == nullptr;
	if (bNewPaused && !Requester->SetPause(true))
	{
		return;
	}
	if (!bNewPaused)
	{
		Requester->SetPause(false);
	}

	// 暂停期间世界时间不再推进，不催一下不会重新进复制考虑列表（解暂停的置空同样不会自己催）
	WorldSettings->ForceNetUpdate();

	Debug::Print(bNewPaused ? TEXT("[Game] 已暂停") : TEXT("[Game] 继续"),
		TEXT("TD.TimeControl"), 3.f, bNewPaused ? FColor::Yellow : FColor::Cyan);
}

void ATDGameMode::ToggleGameSpeedOnServer()
{
	UWorld* World = GetWorld();
	ATDGameStateBase* TDGameState = GetGameState<ATDGameStateBase>();
	AWorldSettings* WorldSettings = World ? World->GetWorldSettings() : nullptr;
	if (!TDGameState || !WorldSettings || TDGameState->IsGameEnded())
	{
		return;
	}

	const UTDGameSettings* Settings = GetDefault<UTDGameSettings>();
	const float FastSpeed = FMath::Max(1.f, Settings->FastGameSpeedMultiplier);
	// 用玩家选的倍速判，不读 WorldSettings：顿帧期间那上面的值被压小过
	const float NewSpeed = BaseGameSpeed > 1.f ? 1.f : FastSpeed;

	ApplyGameSpeedOnServer(NewSpeed);

	Debug::Print(FString::Printf(TEXT("[Game] 速度 %.1fx"), NewSpeed),
		TEXT("TD.TimeControl"), 3.f, NewSpeed > 1.f ? FColor::Cyan : FColor::White);
}

void ATDGameMode::PlayClearHitStopOnServer()
{
	const ATDGameStateBase* TDGameState = GetGameState<ATDGameStateBase>();
	const UTDGameSettings* Settings = GetDefault<UTDGameSettings>();
	if (!HasAuthority() || !TDGameState || !Settings || TDGameState->IsGameEnded() || GeWorld::IsPaused(this))
	{
		return;
	}

	// 膨胀 >= 当前倍速等于没压，0 秒等于没顿：都直接跳过（倍速 2x 时 0.05 依然生效）
	const float Duration = Settings->ClearHitStopSeconds;
	const float HitStopDilation = FMath::Clamp(Settings->ClearHitStopTimeDilation, 0.0001f, 1.f);
	if (Duration <= 0.f || HitStopDilation >= BaseGameSpeed)
	{
		return;
	}

	// 上一轮还没到点（叠波 / 连续清场）：把旧回调摘掉，重新从头计满
	if (ClearHitStopTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(ClearHitStopTickerHandle);
		ClearHitStopTickerHandle.Reset();
	}

	bClearHitStopActive = true;
	ApplyTimeDilationOnServer();

	// 恢复按真实时间算：世界被压慢时，世界定时器 / Tick 的 DeltaSeconds 跟着变小，不能拿来计时
	ClearHitStopTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateWeakLambda(this, [this](float)
		{
			EndClearHitStopOnServer();
			return false;
		}),
		Duration
	);
}

void ATDGameMode::ApplyGameSpeedOnServer(float Speed)
{
	BaseGameSpeed = FMath::Max(Speed, 0.0001f);

	// 顿帧进行中只记下新倍速，等顿帧到点再写 WorldSettings（不然 F2 会把顿帧提前顶掉）
	if (!bClearHitStopActive)
	{
		ApplyTimeDilationOnServer();
	}
}

void ATDGameMode::ApplyTimeDilationOnServer()
{
	UWorld* World = GetWorld();
	AWorldSettings* WorldSettings = World ? World->GetWorldSettings() : nullptr;
	if (!WorldSettings)
	{
		return;
	}

	// 时间膨胀在 WorldSettings 上，是复制属性：服务器改完客户端世界 Tick 跟着一起变（顿帧也是靠这条同步给客户端）
	const float TargetDilation =
		bClearHitStopActive ? GetDefault<UTDGameSettings>()->ClearHitStopTimeDilation : BaseGameSpeed;
	WorldSettings->SetTimeDilation(TargetDilation);
	// 暂停中世界时间冻结，不 ForceNetUpdate 这次改动不会复制（客户端 HUD 也就一直显示旧的）
	WorldSettings->ForceNetUpdate();
}

void ATDGameMode::EndClearHitStopOnServer()
{
	// 自己从 Ticker 回调里进来，返回 false 就摘掉了，这里只需清句柄
	ClearHitStopTickerHandle.Reset();
	bClearHitStopActive = false;
	ApplyTimeDilationOnServer();
}

void ATDGameMode::ResetTimeControlOnServer()
{
	UWorld* World = GetWorld();
	AWorldSettings* WorldSettings = World ? World->GetWorldSettings() : nullptr;
	if (!WorldSettings)
	{
		return;
	}

	// 重开 / 结算时顿帧可能还没到点：把挂着的恢复回调摘掉，别让它事后再改膨胀
	if (ClearHitStopTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(ClearHitStopTickerHandle);
		ClearHitStopTickerHandle.Reset();
	}
	bClearHitStopActive = false;

	// ClearPause 摘掉 Pausers 并清空 PauserPlayerState（客户端跟着解暂停）；倍速回 1x 并催复制
	ClearPause();
	ApplyGameSpeedOnServer(1.f);
}
