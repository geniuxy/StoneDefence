#include "Wave/TDWaveSubsystem.h"

#include "Characters/Enemies/TDEnemyBase.h"
#include "Engine/World.h"
#include "Frameworks/GameModes/TDGameMode.h"
#include "Frameworks/GameStates/TDGameStateBase.h"
#include "GameFramework/Actor.h"
#include "Path/TDPathSpline.h"
#include "TimerManager.h"
#include "Types/TDEnemyDef.h"
#include "Types/TDWaveDef.h"
#include "Utils/GeDebugHelper.h"
#include "Wave/TDWaveSettings.h"

void UTDWaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 自动开第一波：只排一次定时器，出兵逻辑和手动开波完全一样
	const UTDWaveSettings* Settings = GetDefault<UTDWaveSettings>();
	if (Settings->bAutoStartFirstWave && IsServerSide())
	{
		SetWaveTimer(Settings->FirstWaveDelay);
	}
}

void UTDWaveSubsystem::Deinitialize()
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnTimer);
		World->GetTimerManager().ClearTimer(WaveTimer);
	}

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

bool UTDWaveSubsystem::StartNextWave()
{
	if (!IsServerSide())
	{
		return false;
	}

	if (IsWaveInProgress())
	{
		Debug::Print(
			FString::Printf(TEXT("[Wave] 第 %d 波还没打完，开不了下一波"), CurrentWaveIndex),
			TEXT("TD.Wave.State"), 3.f, FColor::Yellow);
		return false;
	}

	// 「下一波」按波号找而不是 +1：表里跳号也不会卡死（FindNext 返回比当前大的最小波号）
	const FTDWaveDef* NextWave = TDWaveDefs::FindNext(CurrentWaveIndex);
	if (!NextWave)
	{
		if (CurrentWaveIndex > 0)
		{
			// 最后一波之后没有更多行：这是正常结局，不是错误
			FinishAllWaves();
		}
		else
		{
			Debug::Print(TEXT("[Wave] DT_Wave 里没有波次行（或表没登记）"), TEXT("TD.Wave.State"), 6.f, FColor::Red);
		}
		return false;
	}

	StartWave(NextWave->WaveIndex);
	return true;
}

int32 UTDWaveSubsystem::GetTotalWaveCount() const
{
	return TDWaveDefs::GetWaveCount();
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

	// 基地打空了就别再出兵：多出来的敌人既没有意义，也会一直占着存活数
	if (const ATDGameMode* GameMode = World->GetAuthGameMode<ATDGameMode>())
	{
		if (GameMode->IsGameOver())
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

void UTDWaveSubsystem::StartWave(int32 WaveIndex)
{
	const FTDWaveDef* WaveDef = TDWaveDefs::FindByIndex(WaveIndex);
	if (!WaveDef)
	{
		return;
	}

	CurrentWaveIndex = WaveIndex;
	GroupIndex = 0;
	RemainingInGroup = 0;
	State = ETDWaveState::Spawning;

	// 手动开波（数字键 6 / 以后的提前开波）必须作废「自动开下一波」的定时器，否则连着开两波
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(WaveTimer);
	}

	const int32 TotalGroups = WaveDef->SpawnGroups.Num();
	Debug::Print(
		FString::Printf(TEXT("[Wave] 第 %d / %d 波开始 · %d 组"), WaveIndex, GetTotalWaveCount(), TotalGroups),
		TEXT("TD.Wave.State"), 4.f, FColor::Cyan);

	OnWaveChanged.Broadcast(State);
	SyncWaveInfoToGameState();
	StartNextGroup();
}

void UTDWaveSubsystem::StartNextGroup()
{
	const FTDWaveDef* WaveDef = TDWaveDefs::FindByIndex(CurrentWaveIndex);
	if (!WaveDef || !WaveDef->SpawnGroups.IsValidIndex(GroupIndex))
	{
		HandleAllGroupsSpawned();
		return;
	}

	const FTDSpawnGroup& Group = WaveDef->SpawnGroups[GroupIndex];
	RemainingInGroup = FMath::Max(Group.Count, 1);

	// 开波等待和组间延迟共用这一个字段：第一组就是「开波后等多久」
	SetSpawnTimer(FMath::Max(Group.DelayBeforeGroup, 0.01f));
}

void UTDWaveSubsystem::SpawnOneEnemy()
{
	const FTDWaveDef* WaveDef = TDWaveDefs::FindByIndex(CurrentWaveIndex);
	const FTDSpawnGroup* Group =
		(WaveDef && WaveDef->SpawnGroups.IsValidIndex(GroupIndex)) ? &WaveDef->SpawnGroups[GroupIndex] : nullptr;

	// 出到一半波次被改表 / 状态被换掉：直接收尾，别留一个空转的定时器
	if (!Group || State != ETDWaveState::Spawning)
	{
		return;
	}

	if (SpawnEnemyOnServer(Group->EnemyTag))
	{
		--RemainingInGroup;
	}
	else
	{
		// 生成失败（没配类 / 本局已结束）就放弃这一组，不能让整波卡死
		RemainingInGroup = 0;
	}

	if (RemainingInGroup > 0)
	{
		SetSpawnTimer(FMath::Max(Group->SpawnInterval, 0.01f));
		return;
	}

	++GroupIndex;
	StartNextGroup();
}

void UTDWaveSubsystem::HandleAllGroupsSpawned()
{
	State = ETDWaveState::Clearing;
	Debug::Print(
		FString::Printf(TEXT("[Wave] 第 %d 波出完了，等清场（剩 %d）"), CurrentWaveIndex, AliveCount),
		TEXT("TD.Wave.State"), 3.f, FColor::Yellow);

	TryFinishWave();
}

void UTDWaveSubsystem::TryFinishWave()
{
	if (State != ETDWaveState::Clearing || AliveCount > 0)
	{
		return;
	}

	FinishCurrentWave();
}

void UTDWaveSubsystem::FinishCurrentWave()
{
	const int32 ClearedWaveIndex = CurrentWaveIndex;
	State = ETDWaveState::Idle;

	Debug::Print(
		FString::Printf(TEXT("[Wave] 第 %d 波清完"), ClearedWaveIndex),
		TEXT("TD.Wave.State"), 4.f, FColor::Green);

	OnWaveChanged.Broadcast(State);
	SyncWaveInfoToGameState();

	// 还有下一波就排个波间等待；没有说明这是最后一波
	if (!TDWaveDefs::FindNext(CurrentWaveIndex))
	{
		FinishAllWaves();
		return;
	}

	SetWaveTimer(GetDefault<UTDWaveSettings>()->BetweenWavesDelay);
}

void UTDWaveSubsystem::FinishAllWaves()
{
	if (State == ETDWaveState::Victory)
	{
		return;
	}

	State = ETDWaveState::Victory;

	// 赢了就别再有任何排着的波
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnTimer);
		World->GetTimerManager().ClearTimer(WaveTimer);
	}

	Debug::Print(TEXT("[Wave] 全部波次清完，赢了"), TEXT("TD.Wave.State"), 8.f, FColor::Green);
	OnWaveChanged.Broadcast(State);
	SyncWaveInfoToGameState();
}

void UTDWaveSubsystem::SetSpawnTimer(float Delay)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			SpawnTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { SpawnOneEnemy(); }), Delay, false);
	}
}

void UTDWaveSubsystem::SetWaveTimer(float Delay)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			WaveTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { StartNextWave(); }), Delay, false);
	}
}

bool UTDWaveSubsystem::IsServerSide() const
{
	const UWorld* World = GetWorld();
	return World && World->GetNetMode() != NM_Client;
}

void UTDWaveSubsystem::SyncWaveInfoToGameState() const
{
	// 因为 HUD 运行在客户端，而 UTDWaveSubsystem 的状态只在服务器上更新、不会复制
	// GameState 客户端也有：服务器写镜像、复制下去，HUD 绑 OnWaveMirrorChanged 即可
	if (ATDGameStateBase* TDGameState = GetWorld() ? GetWorld()->GetGameState<ATDGameStateBase>() : nullptr)
	{
		TDGameState->SyncWaveInfoOnServer(CurrentWaveIndex, State);
	}
}
