// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Data/PA_AbilitySystemGenerics.h"
#include "PA_AbilitySystemGenerics_Tower.generated.h"

/**
 * 塔的 PA：C++ 里定死，不需要蓝图资产。
 * 只给一张基础属性表（`DT_TowerBaseStats`，行结构 `FBaseStats`，`ActorClass` 填塔类），
 * 塔的 `AttackDamage` 就是从这里来的（MMC 从 Source 抓它算伤害）。
 * 塔不需要能力，也不需要出生满血（走 ASC 内置的 `UGE_FullStats` 兜着）。
 */
UCLASS()
class GENIUXYTD_API UPA_AbilitySystemGenerics_Tower : public UPA_AbilitySystemGenerics
{
	GENERATED_BODY()

public:
	UPA_AbilitySystemGenerics_Tower();
};
