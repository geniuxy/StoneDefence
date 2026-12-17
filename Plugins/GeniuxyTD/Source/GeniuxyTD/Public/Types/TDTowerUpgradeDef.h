// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "TDTowerUpgradeDef.generated.h"

struct FTDTowerUpgradeDef;

/** 数据表注册 ID：Project Settings → Ge Data Tables 里那一条的 TableId */
namespace TDTowerUpgradeDefs
{
	inline const TCHAR* const TableId = TEXT("TowerUpgrades");

	/** 从 FromTag 升到下一级的那一行；没有下一级（满级）返回 nullptr */
	GENIUXYTD_API const FTDTowerUpgradeDef* Find(const FGameplayTag& FromTag);

	/** 沿升级链往链头找 1 级 tag（自己就是 1 级时返回自己） */
	GENIUXYTD_API FGameplayTag FindRootTag(const FGameplayTag& Tag);

	/** Tag 在升级链上的等级（1 起）；没配升级表就是 1 */
	GENIUXYTD_API int32 GetLevelNumber(const FGameplayTag& Tag);

	/** 从 Tag 这条链的 1 级数到链尾一共几级（含 1 级） */
	GENIUXYTD_API int32 GetMaxLevel(const FGameplayTag& Tag);

	/** 从 FromTag 升到 ToTag 累计要花的金币（沿链把 UpgradeCost 加起来；同 tag / 断链返回已走过的部分） */
	GENIUXYTD_API int32 SumUpgradeCost(const FGameplayTag& FromTag, const FGameplayTag& ToTag);
}

/**
 * 塔升级关系表（`DT_TowerUpgrade`）的一行 = 一条升级关系。
 *
 * 每个等级的塔在 `DT_Actor_Tower`（外观 / 能力 / 行为）和 `DT_TowerBaseStats`（数值）里各占一行、
 * 用各自的**身份 tag**区分；这张表只描述「谁能升成谁、花多少钱」，不重复任何属性或外观。
 * `FromTag → ToTag` 接成链，多配一行就多一级，加等级不用改代码。
 */
USTRUCT()
struct FTDTowerUpgradeDef : public FTableRowBase
{
	GENERATED_BODY()

	/** 当前级的身份 tag（键列 / 行名建议也写成它）；要升到下一级就查这一行 */
	UPROPERTY(EditAnywhere, meta = (Categories = "TD.Tower"))
	FGameplayTag FromTag;

	/** 升上去那一级的身份 tag：在 DT_Actor_Tower / DT_TowerBaseStats 里各有一行 */
	UPROPERTY(EditAnywhere, meta = (Categories = "TD.Tower"))
	FGameplayTag ToTag;

	/** 这次升级的金币花费 */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	int32 UpgradeCost = 0;
};
