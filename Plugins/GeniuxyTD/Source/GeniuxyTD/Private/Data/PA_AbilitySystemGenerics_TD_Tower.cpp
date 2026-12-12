// Copyright Epic Games, Inc. All Rights Reserved.


#include "Data/PA_AbilitySystemGenerics_TD_Tower.h"

#include "Effects/Modifier/Core/GE_FullStats.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"

UPA_AbilitySystemGenerics_TD_Tower::UPA_AbilitySystemGenerics_TD_Tower()
{
	// 塔专用表：行结构 FBaseStats，行键是塔的身份 tag（三座塔共用一个类，靠 tag 分行）
	static ConstructorHelpers::FObjectFinder<UDataTable> StatTable(
		TEXT("/Game/_Blueprints/Data/GAS/Tower/DT_TowerBaseStats"));
	if (StatTable.Succeeded())
	{
		BaseStatDataTable = StatTable.Object;
	}

	InitialGameplayEffects.Add(UGE_FullStats::StaticClass());
}
