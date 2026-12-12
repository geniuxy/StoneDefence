// Copyright Epic Games, Inc. All Rights Reserved.

#include "GeniuxyGAS.h"

#include "Cues/GeGameplayCue_Debug.h"
#include "Tags/CueTags.h"
#include "Types/GeAbilityDef.h"
#include "Utils/GeDataTableHelper.h"
#include "Utils/GeGameplayCueHelper.h"

#define LOCTEXT_NAMESPACE "FGeniuxyGASModule"

void FGeniuxyGASModule::StartupModule()
{
	// 自己这张表自己登记：GeniuxyCommon 不认识 FGeAbilityDef，也不该知道 GA 的表路径。
	// 键列是 AbilityTag（能力身份），行名建议也写成 tag 名
	GeDataTable::RegisterTable(
		FName(GeAbilityDefs::TableId),
		TEXT("/Game/_Blueprints/Data/GAS/DT_AbilityDefs.DT_AbilityDefs"),
		TEXT("AbilityTag"));

	// 原生 GameplayCue Notify 要自己登记：cue 默认只扫 GameplayCueNotifyPaths 里的资产
	GeGameplayCue::RegisterNativeNotify(CueTags::Ge_Cue_Debug_Shoot, UGeGameplayCue_DebugShoot::StaticClass());
	GeGameplayCue::RegisterNativeNotify(CueTags::Ge_Cue_Debug_Impact, UGeGameplayCue_DebugImpact::StaticClass());
}

void FGeniuxyGASModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
	
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FGeniuxyGASModule, GeniuxyGAS)