// Copyright Epic Games, Inc. All Rights Reserved.


#include "Effects/Damage/GE_Damage.h"

#include "AttributeSets/GeAttributeSetBase.h"
#include "Effects/MMCs/MMC_Damage.h"

UGE_Damage::UGE_Damage()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	// 扣多少不写死：交给 MMC 按来源攻击力 + 目标护甲算
	FCustomCalculationBasedFloat CustomCalculation;
	CustomCalculation.CalculationClassMagnitude = UMMC_Damage::StaticClass();

	FGameplayModifierInfo Modifier;
	Modifier.Attribute = UGeAttributeSetBase::GetHealthAttribute();
	Modifier.ModifierOp = EGameplayModOp::Additive;
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(CustomCalculation);

	Modifiers.Add(Modifier);
}
