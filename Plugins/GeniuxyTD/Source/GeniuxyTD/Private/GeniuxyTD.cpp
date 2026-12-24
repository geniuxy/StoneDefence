// Copyright Epic Games, Inc. All Rights Reserved.

#include "GeniuxyTD.h"

#include "Cues/TDGameplayCue_BaseHit.h"
#include "Cues/TDGameplayCue_Combat.h"
#include "Cues/TDGameplayCue_EnemyHit.h"
#include "Tags/CueTags.h"
#include "Tags/TDTags.h"
#include "Types/TDCardDef.h"
#include "Types/TDEnemyDef.h"
#include "Types/TDTowerDef.h"
#include "Types/TDTowerUpgradeDef.h"
#include "Types/TDWaveDef.h"
#include "Utils/GeDataTableHelper.h"
#include "Utils/GeGameplayCueHelper.h"

#define LOCTEXT_NAMESPACE "FGeniuxyTDModule"

void FGeniuxyTDModule::StartupModule()
{
	// 自己这张表自己登记：GeniuxyCommon 不认识 FTDTowerDef，也不该知道塔的表路径。
	// 去掉 TD 插件时这一句跟着消失，Common / GAS 不会少东西、也不会报「表找不到」
	GeDataTable::RegisterTable(
		FName(TDTowerDefs::TableId),
		TEXT("/Game/_Blueprints/Data/ActorDefs/DT_Actor_Tower.DT_Actor_Tower"),
		TEXT("TowerTag"));

	// 敌人 / 波次两张表同样由 TD 自己登记；波次表的顺序认 WaveIndex 列，所以没有键列（NAME_None）
	GeDataTable::RegisterTable(
		FName(TDEnemyDefs::TableId),
		TEXT("/Game/_Blueprints/Data/ActorDefs/DT_Actor_Enemy.DT_Actor_Enemy"),
		TEXT("EnemyTag"));

	GeDataTable::RegisterTable(
		FName(TDWaveDefs::TableId),
		TEXT("/Game/_Blueprints/Data/Wave/DT_Wave.DT_Wave"),
		NAME_None);

	// 卡表也由 TD 自己登记；键列是卡牌 tag，行名也写成 tag 名（TD.Card.*）
	GeDataTable::RegisterTable(
		FName(TDCardDefs::TableId),
		TEXT("/Game/_Blueprints/Data/Card/DT_Card.DT_Card"),
		TEXT("CardTag"));

	// 塔升级关系表：每行一条「当前级身份 tag → 下一级身份 tag」，键列 FromTag、行名建议也写成它
	GeDataTable::RegisterTable(
		FName(TDTowerUpgradeDefs::TableId),
		TEXT("/Game/_Blueprints/Data/ActorDefs/DT_TowerUpgrade.DT_TowerUpgrade"),
		TEXT("FromTag"));

	// 敌人受击闪红：原生 Notify 不在 GameplayCueNotifyPaths 里，得登记进 runtime cue set；
	// cue tag 用 Common 的 Ge_Cue_HitFlash（UGE_Damage 的 GameplayCues 里挂了它）
	GeGameplayCue::RegisterNativeNotify(CueTags::Ge_Cue_HitFlash, UTDGameplayCue_EnemyHit::StaticClass());

	// 基地受击的本地镜头震屏：基地血没有 ASC，控制器用 ExecuteLocal 直接发到本地相机
	GeGameplayCue::RegisterNativeNotify(TDTags::TD_Cue_BaseHit, UTDGameplayCue_BaseHit::StaticClass());

	// 战斗特效：炮口 / 命中 / 溅射 / 死亡（原生 Notify 直接引用 ParagonMinions 现成粒子）
	GeGameplayCue::RegisterNativeNotify(TDTags::TD_Cue_Shoot, UTDGameplayCue_Shoot::StaticClass());
	GeGameplayCue::RegisterNativeNotify(TDTags::TD_Cue_Impact, UTDGameplayCue_Impact::StaticClass());
	GeGameplayCue::RegisterNativeNotify(TDTags::TD_Cue_Splash, UTDGameplayCue_Splash::StaticClass());
	GeGameplayCue::RegisterNativeNotify(TDTags::TD_Cue_Death, UTDGameplayCue_Death::StaticClass());
	GeGameplayCue::RegisterNativeNotify(TDTags::TD_Cue_Explode, UTDGameplayCue_Explode::StaticClass());
}

void FGeniuxyTDModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FGeniuxyTDModule, GeniuxyTD)