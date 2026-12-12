// Copyright Epic Games, Inc. All Rights Reserved.

#include "GeniuxyTD.h"

#include "Types/TDTowerDef.h"
#include "Utils/GeDataTableHelper.h"

#define LOCTEXT_NAMESPACE "FGeniuxyTDModule"

void FGeniuxyTDModule::StartupModule()
{
	// 自己这张表自己登记：GeniuxyCommon 不认识 FTDTowerDef，也不该知道塔的表路径。
	// 去掉 TD 插件时这一句跟着消失，Common / GAS 不会少东西、也不会报「表找不到」
	GeDataTable::RegisterTable(
		FName(TDTowerDefs::TableId),
		TEXT("/Game/_Blueprints/Data/ActorDefs/DT_Actor_Tower.DT_Actor_Tower"),
		TEXT("TowerTag"));
}

void FGeniuxyTDModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FGeniuxyTDModule, GeniuxyTD)