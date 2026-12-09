// Copyright Epic Games, Inc. All Rights Reserved.


#include "Data/PA_AbilitySystemGenerics_Tower.h"

#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"

UPA_AbilitySystemGenerics_Tower::UPA_AbilitySystemGenerics_Tower()
{
	// 塔专用表：行结构 FBaseStats，ActorClass 填塔类（精确匹配 GetOwner()->GetClass()）
	static ConstructorHelpers::FObjectFinder<UDataTable> StatTable(
		TEXT("/Game/_Blueprints/Data/GAS/Tower/DT_TowerBaseStats"));
	if (StatTable.Succeeded())
	{
		BaseStatDataTable = StatTable.Object;
	}

	// 能力留空：塔的行为全在 ATDTowerBase 里
}
