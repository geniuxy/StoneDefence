// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Data/PA_AbilitySystemGenerics.h"
#include "PA_AbilitySystemGenerics_TD_Enemy.generated.h"

/**
 * 敌人的 PA：C++ 里定死，不需要蓝图资产，也不用去蓝图里配。
 * 只给一张基础属性表（`DT_EnemyBaseStats`，行结构 `FBaseStats`，`ActorClass` 填敌人类）
 * 和出生满血的 `UGE_FullStats`（塞在 InitialGameplayEffects 里）；能力一项都不配 —— 敌人不吃玩家那套输入能力。
 */
UCLASS()
class GENIUXYTD_API UPA_AbilitySystemGenerics_TD_Enemy : public UPA_AbilitySystemGenerics
{
	GENERATED_BODY()

public:
	UPA_AbilitySystemGenerics_TD_Enemy();
};
