// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "ScalableFloat.h"
#include "GeAbilityDef.generated.h"

class AGeProjectileBase;
class UGameplayAbility;

/** 数据表注册 ID：Project Settings → Ge Data Tables 里那一条的 TableId */
namespace GeAbilityDefs
{
	inline const TCHAR* const TableId = TEXT("AbilityDefs");
}

/**
 * GA 的一行配置：能力的冷却 / 消耗这类「数值与标签」全在这张表里，一个 CooldownGE 类服务所有能力。
 *
 * 匹配键是能力类（`GetClass()` 精确匹配，蓝图子类要填蓝图类 —— 和 `FBaseStats::ActorClass` 同一条规矩）。
 * **行名请填能力类名**（`GA_Shoot` 那行就叫 `GA_Shoot`）：查表先按行名走 O(1)，对不上会退回扫键列，只是慢。
 * 表由 GeniuxyGAS 模块启动时登记（ID = `AbilityDefs`；Project Settings 里同 ID 的项可覆盖）；行名没对齐时
 * 控制台跑 `Ge.NormalizeDataTableRows AbilityDefs` 一键改名。
 */
USTRUCT()
struct FGeAbilityDef : public FTableRowBase
{
	GENERATED_BODY()

	/** 匹配键：真正被激活的那个能力类 */
	UPROPERTY(EditAnywhere)
	TSubclassOf<UGameplayAbility> AbilityClass;

	/** 冷却期间挂在施法者身上的标签：一个能力一个，留空用兜底的 `Ge.Cooldown`。配了会覆盖 GE 资产上的授予标签 */
	UPROPERTY(EditAnywhere, meta = (Categories = "Ge.Cooldown"))
	FGameplayTagContainer CooldownTags;

	/** 基础冷却（秒），按能力等级缩放；留空 = 走属主的 AttackInterval（塔的攻速就在基础属性表里） */
	UPROPERTY(EditAnywhere)
	FScalableFloat CooldownTime;

	/** 基础消耗（正数），按能力等级缩放；0 = 不消耗。扣哪个属性由 CostGE 的修饰器决定 */
	UPROPERTY(EditAnywhere)
	FScalableFloat CostValue;

	/** 这个能力发射的子弹类；留空用 GA 上的默认值（塔填 TD 的 ATDProjectileBase） */
	UPROPERTY(EditAnywhere)
	TSubclassOf<AGeProjectileBase> ProjectileClass;
};
