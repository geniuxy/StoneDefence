// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Effects/Damage/GE_Damage.h"
#include "GE_DamageSlow.generated.h"

/**
 * 伤害 + 减速 + 僵直：伤害部分完全继承 UGE_Damage（Instant，数值由 MMC 算），
 * 减速 / 僵直靠 GE 组件 `OnApplicationGameplayEffects` 在应用时再挂 `UGE_Slow` / `UGE_Stagger`。
 *
 * 这样「减速 / 僵直」是数据/GE 的事：子弹、GA、塔都不用为它写代码，换 GE 就换效果。
 */
UCLASS()
class GENIUXYGAS_API UGE_DamageSlow : public UGE_Damage
{
	GENERATED_BODY()

public:
	UGE_DamageSlow();
};
