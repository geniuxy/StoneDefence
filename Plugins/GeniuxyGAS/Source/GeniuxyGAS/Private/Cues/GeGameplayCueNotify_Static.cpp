// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cues/GeGameplayCueNotify_Static.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"

bool UGeGameplayCueNotify_Static::OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const
{
#if ENABLE_DRAW_DEBUG
	const UWorld* World = IsValid(MyTarget) ? MyTarget->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}

	// Location 的默认值是 0，当作「没给」，退回目标身上
	const FVector Center = Parameters.Location.IsNearlyZero()
		? (IsValid(MyTarget) ? MyTarget->GetActorLocation() : FVector::ZeroVector)
		: FVector(Parameters.Location);

	// 溅射把半径塞进 RawMagnitude：一个 Notify 同时服务「小命中球」和「大范围圈」
	const float UseRadius = (bRadiusFromMagnitude && Parameters.RawMagnitude > 0.f) ? Parameters.RawMagnitude : Radius;

	DrawDebugSphere(World, Center, UseRadius, 12, Color, false, Duration, 0, 2.f);
	return true;
#else
	return false;
#endif
}
