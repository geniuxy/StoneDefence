// Fill out your copyright notice in the Description page of Project Settings.


#include "Effects/Damage/GE_Damage.h"

#include "AttributeSets/GeAttributeSetBase.h"
#include "Tags/DataTags.h"

UGE_Damage::UGE_Damage()
{
	// 基类默认是 Infinite（挂上一直生效），伤害是一次性的
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FSetByCallerFloat SetByCaller;
	SetByCaller.DataTag = DataTags::Ge_Data_SetByCaller_Damage;

	FGameplayModifierInfo Modifier;
	Modifier.Attribute = UGeAttributeSetBase::GetHealthAttribute();
	Modifier.ModifierOp = EGameplayModOp::Additive;
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);

	// SetByCaller 走不了基类的 Add*Modifier（那几个只收常数 / FScalableFloat）
	Modifiers.Add(Modifier);
}
