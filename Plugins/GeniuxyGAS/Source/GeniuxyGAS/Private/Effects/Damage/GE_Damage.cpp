// Fill out your copyright notice in the Description page of Project Settings.


#include "Effects/Damage/GE_Damage.h"

#include "AttributeSets/GeAttributeSetBase.h"
#include "Effects/MMCs/MMC_Damage.h"

UGE_Damage::UGE_Damage()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FCustomCalculationBasedFloat CustomCalculation;
	CustomCalculation.CalculationClassMagnitude = UMMC_Damage::StaticClass();

	FGameplayModifierInfo Modifier;
	Modifier.Attribute = UGeAttributeSetBase::GetHealthAttribute();
	Modifier.ModifierOp = EGameplayModOp::Additive;
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(CustomCalculation);

	Modifiers.Add(Modifier);
}
