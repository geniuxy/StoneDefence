#include "Wave/TDWaveSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Utils/GeDebugHelper.h"

void UTDWaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 空壳：波次表与出兵计时器等做出兵流程时再加
}

void UTDWaveSubsystem::Deinitialize()
{
	Super::Deinitialize();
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
}

void UTDWaveSubsystem::PrintAliveCount(const FString& Action, const AActor* Enemy) const
{
	Debug::Print(
		FString::Printf(TEXT("[Wave] %s %s · 存活 %d"),
			Enemy && Enemy->IsValidLowLevelFast() ? *Enemy->GetName() : TEXT("敌人"), *Action, AliveCount),
		TEXT("TD.Wave.Alive"), 3.f, FColor::Cyan);
}
