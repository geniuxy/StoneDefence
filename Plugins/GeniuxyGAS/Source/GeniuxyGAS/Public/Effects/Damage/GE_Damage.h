// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Effects/Modifier/Core/GE_AttributeModifier.h"
#include "GE_Damage.generated.h"

/**
 * 通用伤害 GE：瞬时、对 Health 做加法，扣多少由 UMMC_Damage 算
 * （来源的 AttackDamage × 目标的护甲减伤），所以同一个 GE 类被所有伤害源共用。
 *
 * 这个类只描述「怎么算」，**谁打、打谁**走 `GeDamage::Apply`（`Utils/GeDamageHelper.h`）。
 * 走 GE 而不是直接 SetBaseAttribute：才能吃到 PreAttributeChange / PostGameplayEffectExecute 的夹取，
 * 以后加增伤 buff、伤害飘字也都能挂在这条链上。
 */
UCLASS()
class GENIUXYGAS_API UGE_Damage : public UGE_AttributeModifier
{
	GENERATED_BODY()

public:
	UGE_Damage();
};
