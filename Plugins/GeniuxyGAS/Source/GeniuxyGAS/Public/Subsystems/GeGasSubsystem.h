// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/EngineSubsystem.h"
#include "Types/GeAbilityDef.h"
#include "GeGasSubsystem.generated.h"

class UDataTable;

/**
 * GAS 层的全局只读数据：目前只有一张 GA 配置表（`DT_AbilityDefs`，行结构 `FGeAbilityDef`）。
 *
 * 为什么是 UEngineSubsystem：没有 World 依赖，能力在 CDO / 编辑器里也能查；全是静态数据，跨关卡不用重建。
 *
 * 表由 **GameState BeginPlay 显式初始化**（`InitializeAbilityData`，两端都调），不在这里懒加载 ——
 * 什么时候加载一眼能看出来，也不用为了「表还没建好」搞重试计时器。
 * 行数据**不复制**：`FindAbilityDef` 直接返回表里的行指针，表再大也只占 asset 那一份内存。
 */
UCLASS()
class GENIUXYGAS_API UGeGasSubsystem : public UEngineSubsystem
{
	GENERATED_BODY()

public:
	/** 全局入口；GEngine 还没起来（极少见）时返回 nullptr */
	static UGeGasSubsystem* Get();

	/**********************************************************************/
	/*                          Gameplay Ability                          */
	/**********************************************************************/
public:
	/** 加载 GA 配置表（GameState BeginPlay 里调一次，服务器和客户端都要），并顺手做一次行名审计 */
	void InitializeAbilityData();

	/**
	 * 按能力类取配置行；返回的是表里的行指针（不复制），没初始化 / 没这行返回 nullptr。
	 *
	 * 走 **行名 = 能力类名** 的约定吃 O(1)（`RowMap` 一次查找）；行名没对齐时退回扫表，
	 * 所以写错行名只是慢，不会查不到。审计和控制台 `Ge.NormalizeAbilityDefRows` 负责把行名对齐。
	 */
	const FGeAbilityDef* FindAbilityDef(const UClass* AbilityClass) const;

	/** 已载入的配置表；没配 / 加载失败返回 nullptr */
	const UDataTable* GetAbilityDefTable() const { return AbilityDefTable; }

private:
	UPROPERTY(Transient)
	TObjectPtr<UDataTable> AbilityDefTable;
};
