#include "Frameworks/GameModes/TDGameMode.h"

#include "Actors/GeProjectileBase.h"
#include "Actors/Tower/TDTowerBase.h"
#include "Camera/TDCameraPawn.h"
#include "Card/TDCardDeckComponent.h"
#include "Characters/Enemies/TDEnemyBase.h"
#include "Controllers/TDPlayerControllerBase.h"
#include "DeveloperSettings/TDGameSettings.h"
#include "EngineUtils.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "Utils/GeDebugHelper.h"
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

	NotifyTimeControlChangedOnServer();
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
	const float NewSpeed = WorldSettings->TimeDilation > 1.f ? 1.f : FastSpeed;

	ApplyGameSpeedOnServer(NewSpeed);

	Debug::Print(FString::Printf(TEXT("[Game] 速度 %.1fx"), NewSpeed),
		TEXT("TD.TimeControl"), 3.f, NewSpeed > 1.f ? FColor::Cyan : FColor::White);

	NotifyTimeControlChangedOnServer();
}

void ATDGameMode::ApplyGameSpeedOnServer(float Speed)
{
	UWorld* World = GetWorld();
	AWorldSettings* WorldSettings = World ? World->GetWorldSettings() : nullptr;
	if (!WorldSettings)
	{
		return;
	}

	// 时间膨胀在 WorldSettings 上，是复制属性：服务器改完客户端世界 Tick 一起变快
	WorldSettings->SetTimeDilation(Speed);
	// 暂停中世界时间冻结，不 ForceNetUpdate 这次改动不会复制（客户端 HUD 也就一直显示旧的）
	WorldSettings->ForceNetUpdate();
}

void ATDGameMode::ResetTimeControlOnServer()
{
	UWorld* World = GetWorld();
	AWorldSettings* WorldSettings = World ? World->GetWorldSettings() : nullptr;
	if (!WorldSettings)
	{
		return;
	}

	// ClearPause 摘掉 Pausers 并清空 PauserPlayerState（客户端跟着解暂停）；倍速回 1x 并催复制
	ClearPause();
	ApplyGameSpeedOnServer(1.f);

	NotifyTimeControlChangedOnServer();
}

void ATDGameMode::NotifyTimeControlChangedOnServer()
{
	UWorld* World = GetWorld();
	AWorldSettings* WorldSettings = World ? World->GetWorldSettings() : nullptr;
	if (!WorldSettings)
	{
		return;
	}

	// 暂停 / 倍速的真值在 WorldSettings 上，服务器是唯一写入口：改完顺手把新值推给每个控制器刷 HUD
	const bool bPaused = WorldSettings->GetPauserPlayerState() != nullptr;
	const float Speed = WorldSettings->TimeDilation;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (ATDPlayerControllerBase* Controller = Cast<ATDPlayerControllerBase>(It->Get()))
		{
			Controller->ClientSetTimeControl(bPaused, Speed);
		}
	}
}
