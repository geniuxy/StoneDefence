// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Shoot/GA_Shoot.h"
#include "GA_Shoot_Slow.generated.h"

/**
 * 减速射击（塔用）：换开火事件、换普通弹、命中 GE 换成「伤害 + 减速」(`UGE_DamageSlow`)。
 *
 * 减速不是子弹的事：GE 组件的 Apply Additional Effects 命中时顺手挂 `UGE_Slow`，子弹仍是普通弹。
 */
UCLASS()
class GENIUXYTD_API UGA_Shoot_Slow : public UGA_Shoot
{
	GENERATED_BODY()

public:
	UGA_Shoot_Slow();
};
