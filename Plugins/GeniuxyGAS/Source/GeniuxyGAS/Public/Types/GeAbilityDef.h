// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "ScalableFloat.h"
#include "GeAbilityDef.generated.h"

class UGameplayAbility;

// 前置声明必须放在命名空间外面：写在 namespace 里会新建一个同名的「不完整类型」
struct FGeAbilityDef;

/** 数据表注册 ID：Project Settings → Ge Data Tables 里那一条的 TableId */
namespace GeAbilityDefs
{
	inline const TCHAR* const TableId = TEXT("AbilityDefs");

	/** 按能力身份 tag 查一行；表没加载会先惰性加载一次。没配 / 没这行返回 nullptr */
	GENIUXYGAS_API const FGeAbilityDef* Find(const FGameplayTag& AbilityTag);

	/** 按能力类反查它那一行（GA 自己查配置用）：扫 `AbilityClass` 列，没配返回 nullptr */
	GENIUXYGAS_API const FGeAbilityDef* FindByClass(const UClass* AbilityClass);
}

/**
 * 一个能力的一行**数值配置**：只有冷却 / 消耗 / 冷却标签 + 身份，不描述行为。
 *
 * 触发事件、子弹类、命中 GE 这些都写在能力类上（`EditDefaultsOnly`）：改就像改代码一样
 * 继承重写或做蓝图子类 —— 行为留在类里，表里不会出现「资产引用 + 行为开关」这种半配置。
 *
 * **匹配键是 `AbilityTag`**（和塔表用 `TowerTag` 一个套路）：GA 按 `AbilityClass` 反查自己那一行，
 * 行名也请填 tag 名（`Ge.Ability.Shoot.Splash`）—— 查表先走行名 O(1)，对不上退回扫键列，只是慢。
 * 匹配键是 tag 而不是类，所以蓝图子类可以共用同一行，改类名也不会把表搞断。
 *
 * 表由 GeniuxyGAS 模块启动时登记（ID = `AbilityDefs`；Project Settings 里同 ID 的项可覆盖）；
 * 行名没对齐时控制台跑 `Ge.NormalizeDataTableRows AbilityDefs` 一键改名。
 */
USTRUCT()
struct FGeAbilityDef : public FTableRowBase
{
	GENERATED_BODY()

	/** 匹配键：能力身份（塔表 / 卡牌按它引用能力），行名建议与它一致 */
	UPROPERTY(EditAnywhere, meta = (Categories = "Ge.Ability"))
	FGameplayTag AbilityTag;

	/** 这个 tag 由哪个 GA 类实现：按 tag 授予能力时靠它（`FindByClass` 反查也用它） */
	UPROPERTY(EditAnywhere)
	TSubclassOf<UGameplayAbility> AbilityClass;

	/**
	 * 触发这个能力的事件（唯一真源）：能力在 PostInitProperties / PostLoad 时按类查这一列，
	 * 写进自己的 `AbilityTriggers`；CDO 建得比表加载早时，ASC 授予后会用同一列补一次映射。
	 */
	UPROPERTY(EditAnywhere, meta = (Categories = "Ge.Event"))
	FGameplayTag TriggerEventTag;

	/** 冷却期间挂在施法者身上的标签：一个能力一个，留空用兜底的 `Ge.Cooldown`。配了会覆盖 GE 资产上的授予标签 */
	UPROPERTY(EditAnywhere, meta = (Categories = "Ge.Cooldown"))
	FGameplayTagContainer CooldownTags;

	/** 基础冷却（秒），按能力等级缩放；留空 = 走属主的 AttackInterval（塔的攻速就在基础属性表里） */
	UPROPERTY(EditAnywhere)
	FScalableFloat CooldownTime;

	/** 基础消耗（正数），按能力等级缩放；0 = 不消耗。扣哪个属性由 CostGE 的修饰器决定 */
	UPROPERTY(EditAnywhere)
	FScalableFloat CostValue;
};
