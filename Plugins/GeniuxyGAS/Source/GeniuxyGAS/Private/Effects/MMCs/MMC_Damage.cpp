// Fill out your copyright notice in the Description page of Project Settings.


#include "Effects/MMCs/MMC_Damage.h"

#include "AttributeSets/GeAttributeSetBase.h"

UMMC_Damage::UMMC_Damage()
{
	DamageCaptureDef.AttributeToCapture = UGeAttributeSetBase::GetAttackDamageAttribute();
	DamageCaptureDef.AttributeSource = EGameplayEffectAttributeCaptureSource::Source;

	ArmorCaptureDef.AttributeToCapture = UGeAttributeSetBase::GetArmorAttribute();
	ArmorCaptureDef.AttributeSource = EGameplayEffectAttributeCaptureSource::Target;

	RelevantAttributesToCapture.Add(DamageCaptureDef);
	RelevantAttributesToCapture.Add(ArmorCaptureDef);
}

float UMMC_Damage::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
	FAggregatorEvaluateParameters EvalParams;
	EvalParams.SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	EvalParams.TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	float AttackDamage = 0.f;
	GetCapturedAttributeMagnitude(DamageCaptureDef, Spec, EvalParams, AttackDamage);

	float Armor = 0.f;
	GetCapturedAttributeMagnitude(ArmorCaptureDef, Spec, EvalParams, Armor);

	const float DamageMultiplier = 1.f - (0.06f * Armor) / (1.f + 0.06f * FMath::Abs(Armor));
	const float Damage = AttackDamage * DamageMultiplier;

	// GE 的 Modifier 是 Health += 数值，所以伤害按负数返回
	return -Damage;
}
