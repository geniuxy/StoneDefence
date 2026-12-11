// Copyright Epic Games, Inc. All Rights Reserved.


#include "Data/PA_AbilitySystemGenerics_TD_Tower.h"

#include "Abilities/Shoot/GA_Shoot.h"
#include "Effects/Modifier/Core/GE_FullStats.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"

UPA_AbilitySystemGenerics_TD_Tower::UPA_AbilitySystemGenerics_TD_Tower()
{
	// 塔专用表：行结构 FBaseStats，ActorClass 填塔类（精确匹配 GetOwner()->GetClass()）
	static ConstructorHelpers::FObjectFinder<UDataTable> StatTable(
		TEXT("/Game/_Blueprints/Data/GAS/Tower/DT_TowerBaseStats"));
	if (StatTable.Succeeded())
	{
		BaseStatDataTable = StatTable.Object;
	}

	InitialGameplayEffects.Add(UGE_FullStats::StaticClass());

	// 攻击是一个 GA：由 Ge.Event.Shoot 触发，冷却时长读本表的 BaseAttackInterval。
	// 塔自己只负责「索敌 + 发事件」，能不能真打出去由 GAS 判
	PassiveAbilities.Add(UGA_Shoot::StaticClass());
}
