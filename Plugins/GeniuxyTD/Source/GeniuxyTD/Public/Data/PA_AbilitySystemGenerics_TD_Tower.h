// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Data/PA_AbilitySystemGenerics.h"
#include "PA_AbilitySystemGenerics_TD_Tower.generated.h"

/**
 * 塔的 PA：C++ 里定死，不需要蓝图资产。
 * 只给一张基础属性表（`DT_TowerBaseStats`，行结构 `FBaseStats`，`ActorClass` 填塔类）、
 * 出生满血的 `UGE_FullStats`（塞在 InitialGameplayEffects 里）和射击能力 `GA_Shoot`。
 * 塔的 `AttackDamage` / `Gold`（造价）/ `AttackInterval`（= 开火冷却）都从这张表来。
 */
UCLASS()
class GENIUXYTD_API UPA_AbilitySystemGenerics_TD_Tower : public UPA_AbilitySystemGenerics
{
	GENERATED_BODY()

public:
	UPA_AbilitySystemGenerics_TD_Tower();
};
