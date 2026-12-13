// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "TDEnemyDef.generated.h"

class ATDEnemyBase;

// 前置声明必须放在命名空间外面：写在 namespace 里会新建一个同名的「不完整类型」
struct FTDEnemyDef;

/** 数据表注册 ID：Project Settings → Ge Data Tables 里那一条的 TableId */
namespace TDEnemyDefs
{
	inline const TCHAR* const TableId = TEXT("EnemyDefs");

	/** 按身份 tag 查一行（波次出兵 / 调试刷怪用）；表没加载会先加载一次。没配 / 没这行返回 nullptr */
	GENIUXYTD_API const FTDEnemyDef* Find(const FGameplayTag& EnemyTag);
}

/**
 * 敌人定义表（`DT_Actor_Enemy`）的一行：这一型敌人「叫什么、用哪个类生成」。
 *
 * 数值不在这里：血量 / 移速 / 赏金 / 到终点扣几点基地血都在 `DT_EnemyBaseStats` 或类上，按 `EnemyTag` 认行。
 * 行为也不在这里（飞行走直线之类）：表里只放「换类 / 换资产就能改」的东西，不放行为开关。
 */
USTRUCT()
struct FTDEnemyDef : public FTableRowBase
{
	GENERATED_BODY()

	/** 匹配键：身份 tag（`TD.Enemy.Minion` / `.Fast` / `.Flying`），行名建议也写成它 */
	UPROPERTY(EditAnywhere, meta = (Categories = "TD.Enemy"))
	FGameplayTag EnemyTag;

	/** 出兵用的敌人类：分型靠它，快速 / 飞行做成 `ATDEnemyBase` 的子类（`CharacterTag` 改成对应 tag） */
	UPROPERTY(EditAnywhere)
	TSubclassOf<ATDEnemyBase> EnemyClass;

	/** 打屏和 HUD 用的名字：调试日志里不想只看类名 */
	UPROPERTY(EditAnywhere)
	FText DisplayName;
};
