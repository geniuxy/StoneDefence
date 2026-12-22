#include "Actors/GeActorBase.h"

#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

AGeActorBase::AGeActorBase()
{
	// 故意留空：这里改 Tick/复制等默认值，会连带改掉所有已存在的 Sd 派生 Actor 的行为
}

void AGeActorBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AGeActorBase, ActorTag);
}

void AGeActorBase::TickActor(float DeltaSeconds, ELevelTick TickType, FActorTickFunction& ThisTickFunction)
{
	// UWorld::Tick 先锁存 bIsPaused 再 TickDispatch 收包，暂停状态复制的这一帧世界还在 Tick：按当前值补拦（暂停帧里 bTickEvenWhenPaused 的 Tick 不受影响）
	if (TickType != LEVELTICK_PauseTick && GetWorld() && GetWorld()->IsPaused())
	{
		return;
	}

	Super::TickActor(DeltaSeconds, TickType, ThisTickFunction);
}

void AGeActorBase::OnRep_ActorTag()
{
	HandleActorTagChanged();
}
