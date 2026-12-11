// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GeGasDeveloperSettings.generated.h"

class UDataTable;

/**
 * GAS 层的表路径配置（Project Settings → Game → GE GAS Data）。
 *
 * 为什么用 DeveloperSettings 而不是写死路径：表是**工程的资产**，换表名 / 换工程不该改插件代码；
 * 而且 Path 是 soft reference，编辑器启动时不会把表整个拉进内存。
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "GE GAS Data"))
class GENIUXYGAS_API UGeGasDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UGeGasDeveloperSettings();

	/** GA 配置表（行结构 FGeAbilityDef）；默认指向工程约定的 DT_AbilityDefs */
	UPROPERTY(Config, EditAnywhere, Category = "GAS")
	TSoftObjectPtr<UDataTable> AbilityDefTable;

	/** 取加载后的表；没配或加载失败返回 nullptr */
	UDataTable* GetAbilityDefTable() const;

private:
	UPROPERTY(Transient)
	mutable TWeakObjectPtr<UDataTable> CachedAbilityDefTable;
};
