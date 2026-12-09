// Copyright Epic Games, Inc. All Rights Reserved.


#include "Effects/Modifier/Core/GE_FullStats.h"

#include "AttributeSets/GeAttributeSetBase.h"

namespace
{
	/** 「把 Current 覆盖成同名的 Max」的那条修饰器：Override + AttributeBasedFloat(Target 的 Max) */
	FGameplayModifierInfo MakeOverrideFromMax(const FGameplayAttribute& Current, const FGameplayAttribute& Max)
	{
		FAttributeBasedFloat AttributeBased;
		AttributeBased.BackingAttribute = FGameplayEffectAttributeCaptureDefinition(
			Max, EGameplayEffectAttributeCaptureSource::Target, /*bSnapshot*/ false);
		AttributeBased.AttributeCalculationType = EAttributeBasedFloatCalculationType::AttributeMagnitude;
		AttributeBased.Coefficient = FScalableFloat(1.f);

		FGameplayModifierInfo Modifier;
		Modifier.Attribute = Current;
		Modifier.ModifierOp = EGameplayModOp::Override;
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(AttributeBased);

		return Modifier;
	}
}

UGE_FullStats::UGE_FullStats()
{
	// 基类默认 Infinite（挂上一直生效），这里要的是一次性把值拉到上限
	DurationPolicy = EGameplayEffectDurationType::Instant;

	Modifiers.Add(MakeOverrideFromMax(
		UGeAttributeSetBase::GetHealthAttribute(), UGeAttributeSetBase::GetMaxHealthAttribute()));

	Modifiers.Add(MakeOverrideFromMax(
		UGeAttributeSetBase::GetEnergyAttribute(), UGeAttributeSetBase::GetMaxEnergyAttribute()));
}
