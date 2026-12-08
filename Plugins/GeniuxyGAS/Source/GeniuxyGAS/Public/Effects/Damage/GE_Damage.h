// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Effects/Modifier/Core/GE_AttributeModifier.h"
#include "GE_Damage.generated.h"

/**
 * 通用伤害 GE：瞬时、对 Health 做加法，数值由调用方按 DataTags::Ge_Data_Damage 传（传**负数**）。
 *
 * 为什么用 SetByCaller 而不是 FScalableFloat：伤害是「谁打就带谁的数」，
 * 塔的等级、投射物威力都要现算，没法在 GE 上写死；SetByCaller 让同一个 GE 类被所有伤害源共用。
 * 为什么不直接 SetBaseAttribute：走 GE 才能吃到 PreAttributeChange / PostGameplayEffectExecute 的夹取，
 * 以后加护甲、增伤 buff、伤害飘字也都能挂在这条链上。
 */
UCLASS()
class GENIUXYGAS_API UGE_Damage : public UGE_AttributeModifier
{
	GENERATED_BODY()

public:
	UGE_Damage();
};
