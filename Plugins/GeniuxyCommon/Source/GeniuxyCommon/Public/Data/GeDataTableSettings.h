// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GeDataTableSettings.generated.h"

class UDataTable;

/** 一张数据表的覆盖项：代码按 `TableId` 取，不按资产名（资产改名不该影响代码） */
USTRUCT()
struct FGeDataTableDef
{
	GENERATED_BODY()

	/** 代码里用的 ID，必须和 `GeDataTable::RegisterTable` 登记的一致才会生效 */
	UPROPERTY(EditAnywhere)
	FName TableId;

	/** 表资产（软引用：编辑器启动时不会把表全拉进内存，Initialize 时才加载） */
	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<UDataTable> Table;

	/**
	 * 键列：行名应该等于这一列的值（`UClass` / `TSubclassOf` → 类名，`FGameplayTag` → tag 名，
	 * `FName` / `FString` → 本身，见 `GeDataTable::GetRowKeyName`）。
	 * 留空 = 这张表不参与行名检查，行名没对齐时也就没有扫键列那条兜底。
	 */
	UPROPERTY(EditAnywhere)
	FName KeyProperty;
};

/**
 * 数据表的**覆盖层**（Project Settings → Game → Ge Data Tables）。
 *
 * 默认表不在这里：各插件在自己的模块 `StartupModule` 里用 `GeDataTable::RegisterTable` 登记，
 * GeniuxyCommon 因此不认识任何玩法的行结构 —— 去掉某个玩法插件时这里自然是空的，也不会有人报「表找不到」。
 * 这里只放「需要换表路径 / 临时指到另一张表」的项：同 `TableId` 的项会盖掉代码登记的那条。
 *
 * 新建一张表 = 写行结构 + 在**拥有它的模块**里登记一行（`RegisterTable`），不用为它建 Subsystem / 控制台命令。
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Ge Data Tables"))
class GENIUXYCOMMON_API UGeDataTableSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** 覆盖项清单；为空就用各模块登记的默认值 */
	UPROPERTY(Config, EditAnywhere, Category = "Data Tables")
	TArray<FGeDataTableDef> Tables;
};
