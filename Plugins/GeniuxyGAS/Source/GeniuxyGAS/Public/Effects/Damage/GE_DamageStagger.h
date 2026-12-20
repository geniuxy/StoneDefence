// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Effects/Damage/GE_Damage.h"
#include "GE_DamageStagger.generated.h"

/**
 * 伤害 + 僵直 + 受击闪红：伤害部分完全继承 UGE_Damage，僵直靠 GE 组件 `OnApplicationGameplayEffects`
 * 在应用时再挂一个 `UGE_Stagger`（和 UGE_DamageSlow 一个写法），闪红靠 `GameplayCues` 里的
 * `Ge_Cue_HitFlash`（Instant GE 应用完 GAS 自动播 Executed cue）。
 *
 * 这样「这发子弹会不会把敌人打僵直 / 闪红」就是命中 GE 的事：GA 换不换这个 hit effect 决定，子弹不用写代码。
 */
UCLASS()
class GENIUXYGAS_API UGE_DamageStagger : public UGE_Damage
{
	GENERATED_BODY()

public:
	UGE_DamageStagger();
};
