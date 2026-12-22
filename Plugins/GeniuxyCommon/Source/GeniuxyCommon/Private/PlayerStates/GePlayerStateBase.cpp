#include "PlayerStates/GePlayerStateBase.h"

#include "Engine/World.h"

void AGePlayerStateBase::TickActor(float DeltaSeconds, ELevelTick TickType, FActorTickFunction& ThisTickFunction)
{
	// UWorld::Tick 先锁存 bIsPaused 再 TickDispatch 收包，暂停状态复制的这一帧世界还在 Tick：按当前值补拦（暂停帧里 bTickEvenWhenPaused 的 Tick 不受影响）
	if (TickType != LEVELTICK_PauseTick && GetWorld() && GetWorld()->IsPaused())
	{
		return;
	}

	Super::TickActor(DeltaSeconds, TickType, ThisTickFunction);
}
