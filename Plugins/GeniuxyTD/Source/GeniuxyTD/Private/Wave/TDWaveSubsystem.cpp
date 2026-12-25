#include "Wave/TDWaveSubsystem.h"

#include "Characters/Enemies/TDEnemyBase.h"
#include "DeveloperSettings/TDGameSettings.h"
#include "Engine/World.h"
#include "Frameworks/GameModes/TDGameMode.h"
#include "Frameworks/GameStates/TDGameStateBase.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Path/TDPathSpline.h"
#include "TimerManager.h"
#include "Types/TDEnemyDef.h"
#include "Types/TDWaveDef.h"
#include "Utils/GeDebugHelper.h"

void UTDWaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 自动开第一波：只排一次定时器，到点走和手动开波同一套逻辑（不算提前、不发奖励）
	const UTDGameSettings* Settings = GetDefault<UTDGameSettings>();
	if (Settings->bAutoStartFirstWave && IsServerSide())
	{
		SetWaveTimer(Settings->FirstWaveDelay);
	}
}

void UTDWaveSubsystem::Deinitialize()
{
	ClearAllTimers();
	Super::Deinitialize();
}

bool UTDWaveSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// 编辑器世界不该自动出兵（默认行为会把子系统建在 Editor 世界里，这里把它挡掉）
	return WorldType == EWorldType::Game || WorldType == EWorldType::GamePreview || WorldType == EWorldType::PIE;
}

/**********************************************************************/
/*                            Wave Control                            */
/**********************************************************************/

bool UTDWaveSubsystem::StartNextWave(bool bManualStart)
{
	if (!IsServerSide())
	{
		return false;
	}

	// 本局已结束（胜或负）：数字键 6 / 抢开都不能再开波
	if (const ATDGameStateBase* TDGameState = GetWorld() ? GetWorld()->GetGameState<ATDGameStateBase>() : nullptr)
	{
		if (TDGameState->IsGameEnded())
		{
			Debug::Print(TEXT("[Wave] 本局已结束，不再开波"), TEXT("TD.Wave.State"), 2.f, FColor::Red);
			return false;
		}
	}

	// 「下一波」按波号找而不是 +1：表里跳号也不会卡死（FindNext 返回比当前大的最小波号）
	const FTDWaveDef* NextWave = TDWaveDefs::FindNext(CurrentWaveIndex);
	if (!NextWave)
	{
		if (CurrentWaveIndex > 0)
		{
			Debug::Print(TEXT("[Wave] 已经是最后一波了"), TEXT("TD.Wave.State"), 3.f, FColor::Yellow);
		}
		else
		{
			Debug::Print(TEXT("[Wave] DT_Wave 里没有波次行（或表没登记）"), TEXT("TD.Wave.State"), 6.f, FColor::Red);
		}
		return false;
	}

	// 抢开（当前波还在出兵 / 清场）没有倒计时，给一次性奖励；波间 / 首波前按 WaveTimer 剩余秒数算
	const bool bMidWave = IsWaveInProgress();
	float SavedSeconds = 0.f;
	if (bManualStart && !bMidWave)
	{
		if (const UWorld* World = GetWorld())
		{
			SavedSeconds = FMath::Max(0.f, World->GetTimerManager().GetTimerRemaining(WaveTimer));
		}
	}

	CurrentWaveIndex = NextWave->WaveIndex;

	// 手动开波 / 提前开波都要作废「自动开下一波」的定时器，否则连着开两波
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(WaveTimer);
	}

	// 不等上一波清场：这一波直接加进出兵队列（叠波）
	FActiveWave& NewWave = ActiveWaves.AddDefaulted_GetRef();
	NewWave.WaveIndex = CurrentWaveIndex;

	Debug::Print(
		FString::Printf(TEXT("[Wave] 第 %d / %d 波开始 · %d 组"),
			CurrentWaveIndex, TDWaveDefs::GetWaveCount(), NextWave->SpawnGroups.Num()),
		TEXT("TD.Wave.State"), 4.f, FColor::Cyan);
	SetWaveState(ETDWaveState::Spawning);

	StartNextGroup(CurrentWaveIndex);

	if (bManualStart)
	{
		AwardEarlyWaveBonus(SavedSeconds, bMidWave);
	}
	return true;
}

void UTDWaveSubsystem::HandleGameEnded()
{
	ClearAllTimers();
	AliveCount = 0;

	// 失败时还停在出兵 / 清场中：转回空闲，场上残余敌人离场时就不会再触发清场 / 下一波
	if (State != ETDWaveState::Victory)
	{
		SetWaveState(ETDWaveState::Idle);
	}
}

void UTDWaveSubsystem::ResetForRestart()
{
	if (!IsServerSide())
	{
		return;
	}

	ClearAllTimers();
	AliveCount = 0;
	CurrentWaveIndex = 0;
	SetWaveState(ETDWaveState::Idle);

	// 和进关时一样：自动首波开着就重新排一次倒计时
	const UTDGameSettings* Settings = GetDefault<UTDGameSettings>();
	if (Settings->bAutoStartFirstWave)
	{
		SetWaveTimer(Settings->FirstWaveDelay);
	}

	Debug::Print(TEXT("[Wave] 重开一局：波次已复位"), TEXT("TD.Wave.State"), 4.f, FColor::Cyan);
}

void UTDWaveSubsystem::SetWaveState(ETDWaveState NewState)
{
	State = NewState;

	// HUD 在客户端：服务器写 GameState 的镜像，复制下去后 HUD 绑 OnWaveMirrorChanged 刷新
	if (ATDGameStateBase* GameState = GetWorld() ? GetWorld()->GetGameState<ATDGameStateBase>() : nullptr)
	{
		GameState->SyncWaveInfoOnServer(CurrentWaveIndex, State);
	}
}

void UTDWaveSubsystem::AwardEarlyWaveBonus(float SavedSeconds, bool bMidWave) const
{
	const UTDGameSettings* Settings = GetDefault<UTDGameSettings>();
	const int32 Bonus = bMidWave
		? Settings->EarlyWaveInstantBonus
		: FMath::RoundToInt(SavedSeconds * Settings->EarlyWaveGoldPerSecond);
	if (Bonus <= 0)
	{
		return;
	}

	const UWorld* World = GetWorld();
	AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	if (!GameState)
	{
		return;
	}

	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (ATDPlayerStateBase* TDPlayerState = Cast<ATDPlayerStateBase>(PlayerState))
		{
			TDPlayerState->ServerAddGold(Bonus);
		}
	}

	if (bMidWave)
	{
		Debug::Print(FString::Printf(TEXT("[Wave] 抢开第 %d 波，每人奖励 %d 金"), CurrentWaveIndex, Bonus),
			TEXT("TD.Wave.Early"), 4.f, FColor::Green);
	}
	else
	{
		Debug::Print(FString::Printf(TEXT("[Wave] 提前 %.1fs 开第 %d 波，每人奖励 %d 金"), SavedSeconds, CurrentWaveIndex, Bonus),
			TEXT("TD.Wave.Early"), 4.f, FColor::Green);
	}
}

/**********************************************************************/
/*                            Enemy Spawn                             */
/**********************************************************************/

ATDEnemyBase* UTDWaveSubsystem::SpawnEnemyOnServer(const FGameplayTag& EnemyTag)
{
	UWorld* World = GetWorld();
	if (!World || !IsServerSide())
	{
		return nullptr;
	}

	// 本局已结束就别再出兵：多出来的敌人既没有意义，也会一直占着存活数
	if (const ATDGameStateBase* TDGameState = World->GetGameState<ATDGameStateBase>())
	{
		if (TDGameState->IsGameEnded())
		{
			Debug::Print(TEXT("[Wave] 本局已结束，不再出兵"), TEXT("TD.Wave.Spawn"), 2.f, FColor::Red);
			return nullptr;
		}
	}

	const FTDEnemyDef* EnemyDef = TDEnemyDefs::Find(EnemyTag);
	if (!EnemyDef || !EnemyDef->EnemyClass)
	{
		Debug::Print(
			FString::Printf(TEXT("[Wave] 敌人「%s」在 DT_Actor_Enemy 里没行或没填 EnemyClass，跳过"), *EnemyTag.ToString()),
			TEXT("TD.Wave.Spawn"), 5.f, FColor::Orange);
		return nullptr;
	}

	// 出生点取路径起点；高度 Z 交给各敌人类自己对齐（走路的按胶囊半高，飞行按 FlyHeight）
	FVector SpawnLocation = FVector(0.f, 0.f, 100.f);
	if (const ATDPathSpline* Path = ATDPathSpline::FindFirstInWorld(this))
	{
		SpawnLocation = Path->GetLocationAtDistance(0.f) + FVector(0.f, 0.f, 100.f);
	}

	const FTransform SpawnTransform(FRotator::ZeroRotator, SpawnLocation);

	// 先 Deferred：身份 tag 必须在 FinishSpawning 之前写进去 —— BeginPlay 里 GAS 按它查属性行，
	// 晚一步就是全 0 属性（0 血 / 0 速）。分型靠这一句，所以快速敌人不用单开一个类
	ATDEnemyBase* Enemy = World->SpawnActorDeferred<ATDEnemyBase>(
		EnemyDef->EnemyClass, SpawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Enemy)
	{
		Debug::Print(TEXT("[Wave] 敌人生成失败"), TEXT("TD.Wave.Spawn"), 3.f, FColor::Red);
		return nullptr;
	}

	Enemy->SetCharacterTag(EnemyDef->EnemyTag);
	Enemy->FinishSpawning(SpawnTransform);

	// 存活数只经这里加减，和调试刷怪同一个入口
	NotifyEnemySpawned(Enemy);
	return Enemy;
}

/**********************************************************************/
/*                           Alive Enemies                            */
/**********************************************************************/

void UTDWaveSubsystem::NotifyEnemySpawned(AActor* Enemy)
{
	AliveCount = FMath::Max(0, AliveCount + 1);
	PrintAliveCount(TEXT("出场"), Enemy);
}

void UTDWaveSubsystem::NotifyEnemyRemoved(AActor* Enemy)
{
	// 死亡和到终点不可能同时发生，但重复回调不该把计数打成负数
	AliveCount = FMath::Max(0, AliveCount - 1);
	PrintAliveCount(TEXT("离场"), Enemy);

	// 清场只认这里：出完最后一组之后存活归零，这一波才算过
	TryFinishWave();
}

void UTDWaveSubsystem::PrintAliveCount(const FString& Action, const AActor* Enemy) const
{
	Debug::Print(
		FString::Printf(TEXT("[Wave] %s %s · 存活 %d"),
			Enemy && Enemy->IsValidLowLevelFast() ? *Enemy->GetName() : TEXT("敌人"), *Action, AliveCount),
		TEXT("TD.Wave.Alive"), 3.f, FColor::Cyan);
}

/**********************************************************************/
/*                            Spawn Flow                              */
/**********************************************************************/

FActiveWave* UTDWaveSubsystem::FindActiveWave(int32 WaveIndex)
{
	for (FActiveWave& Wave : ActiveWaves)
	{
		if (Wave.WaveIndex == WaveIndex)
		{
			return &Wave;
		}
	}

	return nullptr;
}

void UTDWaveSubsystem::StartNextGroup(int32 WaveIndex)
{
	FActiveWave* ActiveWave = FindActiveWave(WaveIndex);
	if (!ActiveWave)
	{
		return;
	}

	const FTDWaveDef* WaveDef = TDWaveDefs::FindByIndex(WaveIndex);
	if (!WaveDef || !WaveDef->SpawnGroups.IsValidIndex(ActiveWave->GroupIndex))
	{
		// 这一波出完了：从队列里摘掉；别的波还在出就先不动（叠波）
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(ActiveWave->SpawnTimer);
		}
		ActiveWaves.RemoveAll([WaveIndex](const FActiveWave& Wave) { return Wave.WaveIndex == WaveIndex; });
		TryFinishWave();
		return;
	}

	const FTDSpawnGroup& Group = WaveDef->SpawnGroups[ActiveWave->GroupIndex];
	ActiveWave->RemainingInGroup = FMath::Max(Group.Count, 1);

	// 开波等待和组间延迟共用这一个字段：第一组就是「开波后等多久」
	SetSpawnTimer(ActiveWave->SpawnTimer, FMath::Max(Group.DelayBeforeGroup, 0.01f), WaveIndex);
}

void UTDWaveSubsystem::SpawnOneEnemy(int32 WaveIndex)
{
	FActiveWave* ActiveWave = FindActiveWave(WaveIndex);
	const FTDWaveDef* WaveDef = TDWaveDefs::FindByIndex(WaveIndex);
	const FTDSpawnGroup* Group =
		(ActiveWave && WaveDef && WaveDef->SpawnGroups.IsValidIndex(ActiveWave->GroupIndex))
			? &WaveDef->SpawnGroups[ActiveWave->GroupIndex]
			: nullptr;

	// 出到一半波次被改表 / 状态被换掉：直接收尾，别留一个空转的定时器
	if (!ActiveWave || !Group || State != ETDWaveState::Spawning)
	{
		return;
	}

	if (SpawnEnemyOnServer(Group->EnemyTag))
	{
		--ActiveWave->RemainingInGroup;
	}
	else
	{
		// 生成失败（没配类 / 本局已结束）就放弃这一组，不能让整波卡死
		ActiveWave->RemainingInGroup = 0;
	}

	if (ActiveWave->RemainingInGroup > 0)
	{
		SetSpawnTimer(ActiveWave->SpawnTimer, FMath::Max(Group->SpawnInterval, 0.01f), WaveIndex);
		return;
	}

	++ActiveWave->GroupIndex;
	StartNextGroup(WaveIndex);
}

void UTDWaveSubsystem::TryFinishWave()
{
	// 不在开波流程里（调试刷的怪离场 / 已判胜）：不归清场管
	if (ActiveWaves.Num() > 0 || State == ETDWaveState::Idle || State == ETDWaveState::Victory)
	{
		return;
	}

	if (AliveCount > 0)
	{
		if (State != ETDWaveState::Clearing)
		{
			SetWaveState(ETDWaveState::Clearing);
			Debug::Print(
				FString::Printf(TEXT("[Wave] 第 %d 波出完了，等清场（剩 %d）"), CurrentWaveIndex, AliveCount),
				TEXT("TD.Wave.State"), 3.f, FColor::Yellow);
		}
		return;
	}

	FinishCurrentWave();
}

void UTDWaveSubsystem::FinishCurrentWave()
{
	const int32 ClearedWaveIndex = CurrentWaveIndex;
	Debug::Print(
		FString::Printf(TEXT("[Wave] 第 %d 波清完"), ClearedWaveIndex),
		TEXT("TD.Wave.State"), 4.f, FColor::Green);

	// 没有下一波：转 Victory，判胜 / 结算由 GameMode 看镜像状态收口
	if (!TDWaveDefs::FindNext(CurrentWaveIndex))
	{
		ClearAllTimers();
		SetWaveState(ETDWaveState::Victory);
		return;
	}

	// 还有下一波：转空闲 + 排波间等待
	SetWaveState(ETDWaveState::Idle);
	SetWaveTimer(GetDefault<UTDGameSettings>()->BetweenWavesDelay);

	// 场上存活清零、进波间等待这一刻顿一下帧（最后一波清完直接结算，不顿）
	if (ATDGameMode* TDGameMode = GetWorld()->GetAuthGameMode<ATDGameMode>())
	{
		TDGameMode->PlayClearHitStopOnServer();
	}
}

void UTDWaveSubsystem::ClearAllTimers()
{
	if (const UWorld* World = GetWorld())
	{
		FTimerManager& Timers = World->GetTimerManager();
		Timers.ClearTimer(WaveTimer);
		for (FActiveWave& Wave : ActiveWaves)
		{
			Timers.ClearTimer(Wave.SpawnTimer);
		}
	}

	ActiveWaves.Reset();
}

void UTDWaveSubsystem::SetSpawnTimer(FTimerHandle& InOutTimer, float Delay, int32 WaveIndex)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			InOutTimer, FTimerDelegate::CreateWeakLambda(this, [this, WaveIndex]() { SpawnOneEnemy(WaveIndex); }), Delay, false);
	}
}

void UTDWaveSubsystem::SetWaveTimer(float Delay)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			WaveTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { StartNextWave(false); }), Delay, false);
	}
}

bool UTDWaveSubsystem::IsServerSide() const
{
	const UWorld* World = GetWorld();
	return World && World->GetNetMode() != NM_Client;
}
