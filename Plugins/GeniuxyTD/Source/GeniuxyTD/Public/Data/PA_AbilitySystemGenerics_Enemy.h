// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Data/PA_AbilitySystemGenerics.h"
#include "PA_AbilitySystemGenerics_Enemy.generated.h"

/**
 * 敌人的 PA：C++ 里定死，不需要蓝图资产，也不用去蓝图里配。
 * 只给一张基础属性表（`DT_EnemyBaseStats`，行结构 `FBaseStats`，`ActorClass` 填敌人类）；
 * 能力一项都不配 —— 敌人不吃玩家那套输入能力。
 * 出生满血走 ASC 内置的 `UGE_FullStats`，所以 FullStatsEffect 不用填。
 */
UCLASS()
class GENIUXYTD_API UPA_AbilitySystemGenerics_Enemy : public UPA_AbilitySystemGenerics
{
	GENERATED_BODY()

public:
	UPA_AbilitySystemGenerics_Enemy();
};
