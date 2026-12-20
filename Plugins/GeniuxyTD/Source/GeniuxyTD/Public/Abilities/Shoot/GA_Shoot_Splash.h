// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Shoot/GA_Shoot.h"
#include "GA_Shoot_Splash.generated.h"

/**
 * 溅射射击（塔用）：换开火事件、换溅射弹、命中 GE 换成伤害 + 僵直 + 闪红（`UGE_DamageStagger`），
 * 其余继承 `UGA_Shoot`。
 *
 * 一个 GA 一种子弹：把这条 GA 配到别的塔上，子弹和事件跟着走。
 */
UCLASS()
class GENIUXYTD_API UGA_Shoot_Splash : public UGA_Shoot
{
	GENERATED_BODY()

public:
	UGA_Shoot_Splash();
};
