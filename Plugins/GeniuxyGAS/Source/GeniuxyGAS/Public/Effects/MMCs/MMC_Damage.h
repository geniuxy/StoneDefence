// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayModMagnitudeCalculation.h"
#include "MMC_Damage.generated.h"

/**
 * 伤害公式：来源的 AttackDamage × 目标的护甲减伤。
 * 前提是 spec 由攻击方的 ASC 造（见 `GeDamage::Apply`），否则 Source 捕获读到的是别人。
 */
UCLASS()
class GENIUXYGAS_API UMMC_Damage : public UGameplayModMagnitudeCalculation
{
	GENERATED_BODY()

public:
	UMMC_Damage();

	virtual float CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const override;

private:
	FGameplayEffectAttributeCaptureDefinition DamageCaptureDef;
	FGameplayEffectAttributeCaptureDefinition ArmorCaptureDef;
};
