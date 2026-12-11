// Fill out your copyright notice in the Description page of Project Settings.


#include "DeveloperSettings/GeGasDeveloperSettings.h"

#include "Engine/DataTable.h"

UGeGasDeveloperSettings::UGeGasDeveloperSettings()
{
	// 工程约定的表路径：写在这里是为了开箱能用，Project Settings 里改 ini 会覆盖它
	AbilityDefTable = TSoftObjectPtr<UDataTable>(
		FSoftObjectPath(TEXT("/Game/_Blueprints/Data/GAS/DT_AbilityDefs.DT_AbilityDefs")));
}

UDataTable* UGeGasDeveloperSettings::GetAbilityDefTable() const
{
	if (!CachedAbilityDefTable.IsValid() && !AbilityDefTable.IsNull())
	{
		CachedAbilityDefTable = AbilityDefTable.LoadSynchronous();
	}

	return CachedAbilityDefTable.Get();
}
