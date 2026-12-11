// Fill out your copyright notice in the Description page of Project Settings.


#include "Effects/Cost/GE_Cost_Base.h"

#include "Tags/DataTags.h"

UGE_Cost_Base::UGE_Cost_Base()
{
	// 瞬时：扣一次就完，没有持续时间
	DurationPolicy = EGameplayEffectDurationType::Instant;
}

void UGE_Cost_Base::AddCostModifier(const FGameplayAttribute& Attribute)
{
	if (!Attribute.IsValid())
	{
		return;
	}

	FSetByCallerFloat SetByCallerCost;
	SetByCallerCost.DataTag = DataTags::Ge_Data_SetByCaller_Cost;

	FGameplayModifierInfo Modifier;
	Modifier.Attribute = Attribute;
	Modifier.ModifierOp = EGameplayModOp::Additive;
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCallerCost);

	Modifiers.Add(Modifier);
}
