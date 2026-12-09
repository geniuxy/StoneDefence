// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Effects/Modifier/Core/GE_AttributeModifier.h"
#include "GE_FullStats.generated.h"

/**
 * 出生/复活时的「属性拉满」：把当前值和上限对齐 ——
 * Health = MaxHealth、Energy = MaxEnergy（Energy 就是通常说的 Mana）。
 *
 * 瞬时 GE，两条 Override，数值用 AttributeBasedFloat 直接取目标的 Max*，
 * 所以改数值不用动这里，改基础属性表就行。
 *
 * 为什么需要它：`InitializeBaseAttributes()` 只写上限（Max*），当前值还停在 0；
 * 0 血时伤害会被 PreAttributeChange 夹回 0、值不变，属性变化委托不触发，
 * 死亡 tag / 死亡事件都不会来 —— 所以出生必须有人把当前值填满。
 *
 * 用法：塞进 PA 的 `InitialGameplayEffects`（塔/敌人的 PA 在构造函数里加一次），
 * 走 `ServerSideInit()` → `InitializeBaseGameplayEffects()`，出生就满血；
 * 复活/治疗这类「随时拉满」也可以直接调 `UGeAbilitySystemComponent::ApplyFullStatsEffect()`（它写死用本类）。
 */
UCLASS()
class GENIUXYGAS_API UGE_FullStats : public UGE_AttributeModifier
{
	GENERATED_BODY()

public:
	UGE_FullStats();
};
