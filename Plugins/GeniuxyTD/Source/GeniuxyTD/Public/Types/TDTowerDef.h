// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "Tags/EventTags.h"
#include "TDTowerDef.generated.h"

/** 索敌策略：射程内挑哪个打 */
UENUM()
enum class ETDTargetingStrategy : uint8
{
	/** 最近的那个：谁贴脸打谁 */
	Nearest UMETA(DisplayName = "最近"),
	/** 沿路径最靠前的（离基地最近）：先把领头的清掉 */
	FrontMost UMETA(DisplayName = "最前"),
};

/** 数据表注册 ID：Project Settings → Ge Data Tables 里那一条的 TableId */
namespace TDTowerDefs
{
	inline const TCHAR* const TableId = TEXT("TowerDefs");
}

/**
 * 塔定义表（`DT_Actor_Tower`）的一行：一种塔的「打法」都放这儿，塔类 / 蓝图只留装配 + 一个 `TowerTag`。
 *
 * 匹配键是 `TowerTag`，**行名建议也写成同一个 tag 名**（`TD.Tower.Mage.Single`），查起来是 O(1)；
 * 行名没对齐只是退回扫键列，不影响正确性。表由 GeniuxyTD 模块启动时登记（ID = `TowerDefs`；
 * Project Settings 里同 ID 的项可覆盖）。数值不在这里：攻击力 / 射程 / 攻速 / 造价仍归 `DT_TowerBaseStats`（属性集那套），
 * 这里只放「塔类里不该写死的东西」。
 */
USTRUCT()
struct FTDTowerDef : public FTableRowBase
{
	GENERATED_BODY()

	/** 匹配键：塔类上配的 `TowerTag`，也是这张表的身份 */
	UPROPERTY(EditAnywhere, meta = (Categories = "TD.Tower"))
	FGameplayTag TowerTag;

	/** 开火事件：要和 PA 授予的 GA 的 TriggerTag 一致（默认 `Ge.Event.Shoot`，即 `GA_Shoot`） */
	UPROPERTY(EditAnywhere, meta = (Categories = "Ge.Event"))
	FGameplayTag AttackEventTag = EventTags::Ge_Event_Shoot;

	/** 索敌策略：塔防里先清领头的比先打贴脸的划算，默认「最前」 */
	UPROPERTY(EditAnywhere)
	ETDTargetingStrategy TargetingStrategy = ETDTargetingStrategy::FrontMost;

	/** 没有目标时的索敌间隔（秒）：每帧全量扫 Actor 太浪费 */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0.01"))
	float TargetScanInterval = 0.2f;

	/** 出膛点插槽名：只有投射物塔用；留空 / 插槽不存在就用武器网格位置 */
	UPROPERTY(EditAnywhere)
	FName MuzzleSocket = TEXT("Muzzle");
};
