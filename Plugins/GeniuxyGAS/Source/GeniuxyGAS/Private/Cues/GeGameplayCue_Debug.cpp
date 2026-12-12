// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cues/GeGameplayCue_Debug.h"

UGeGameplayCue_DebugShoot::UGeGameplayCue_DebugShoot()
{
	// 出膛：小、短、橙色
	Color = FColor(255, 180, 0);
	Radius = 18.f;
	Duration = 0.12f;
}

UGeGameplayCue_DebugImpact::UGeGameplayCue_DebugImpact()
{
	// 命中：白球；溅射把半径塞进 RawMagnitude，就变成一个大圈
	Color = FColor::White;
	Radius = 22.f;
	bRadiusFromMagnitude = true;
	Duration = 0.2f;
}
