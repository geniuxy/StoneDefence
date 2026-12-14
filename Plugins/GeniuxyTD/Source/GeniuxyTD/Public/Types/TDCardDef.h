// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "TDCardDef.generated.h"

class UTexture2D;

// 前置声明必须放在命名空间外面：写在 namespace 里会新建一个同名的「不完整类型」
struct FTDCardDef;

/** 数据表注册 ID：Project Settings → Ge Data Tables 里那一条的 TableId */
namespace TDCardDefs
{
	inline const TCHAR* const TableId = TEXT("CardDefs");

	/** 按卡牌 tag 查一行；表没加载会先加载一次。没配 / 没这行返回 nullptr */
	GENIUXYTD_API const FTDCardDef* Find(const FGameplayTag& CardTag);
}

/**
 * 卡牌表（`DT_Card`）的一行：这张卡造哪种塔、冷却多久、HUD 显示什么。
 * 费用不在这里：造价归 `DT_TowerBaseStats` 的 `BaseGold`（`ATDTowerBase::GetCost` 读），卡表再写一份就是两个真源。
 */
USTRUCT()
struct FTDCardDef : public FTableRowBase
{
	GENERATED_BODY()

	/** 匹配键：卡牌身份 tag（`TD.Card.*`），行名建议也写成它 */
	UPROPERTY(EditAnywhere, meta = (Categories = "TD.Card"))
	FGameplayTag CardTag;

	/** 这张卡造哪种塔：填 `DT_Actor_Tower` 的 `TowerTag`，塔类也由那张表按它查 */
	UPROPERTY(EditAnywhere, meta = (Categories = "TD.Tower"))
	FGameplayTag TowerTag;

	/** 用后冷却（秒）；0 = 无冷却 */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float CooldownSeconds = 0.f;

	/** HUD 显示名 */
	UPROPERTY(EditAnywhere)
	FText DisplayName;

	/** HUD 图标：留空先用文字占位 */
	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<UTexture2D> Icon;
};
