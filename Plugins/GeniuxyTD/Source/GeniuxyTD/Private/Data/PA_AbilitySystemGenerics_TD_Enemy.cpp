// Copyright Epic Games, Inc. All Rights Reserved.


#include "Data/PA_AbilitySystemGenerics_TD_Enemy.h"

#include "Effects/Modifier/Core/GE_FullStats.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"

UPA_AbilitySystemGenerics_TD_Enemy::UPA_AbilitySystemGenerics_TD_Enemy()
{
	// 敌人专用表：行结构 FBaseStats，ActorClass 填敌人类（精确匹配 GetOwner()->GetClass()）
	static ConstructorHelpers::FObjectFinder<UDataTable> StatTable(
		TEXT("/Game/_Blueprints/Data/GAS/Enemy/DT_EnemyBaseStats"));
	if (StatTable.Succeeded())
	{
		BaseStatDataTable = StatTable.Object;
	}

	InitialGameplayEffects.Add(UGE_FullStats::StaticClass());

	// 能力的三个数组一律留空：敌人不跑 GA
}
