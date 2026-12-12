// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "UObject/SoftObjectPath.h"

class UDataTable;
class UScriptStruct;

/**
 * 数据表的公共设施：登记表 + 键列 → 行名。
 *
 * 「行名 = 键列的值」是工程里所有配置表的约定：登记表时指一个键列，行名就该等于那一列的值。
 * 对齐之后 `FindRow` 一次命中，对不齐就退回扫表，只是慢。
 * 「怎么把键列的值变成名字」也写在这里，查表和整理行名共用一套类型判断。
 */
namespace GeDataTable
{
	/**********************************************************************/
	/*                            Registration                            */
	/**********************************************************************/
	/** 代码登记的一张表：只存名字和路径，静态析构时不会碰引擎对象 */
	struct FRegistration
	{
		FName TableId;
		FSoftObjectPath TablePath;
		FName KeyProperty;
	};

	/**
	 * 登记一张表。**在自己的插件模块 `StartupModule` 里调**：谁有行结构谁登记，
	 * GeniuxyCommon 因此不认识任何玩法的表（去掉某个玩法插件时这里就没人登记，也不会报警告）。
	 * Project Settings 里同 `TableId` 的项会覆盖登记值。
	 */
	GENIUXYCOMMON_API void RegisterTable(FName TableId, const TCHAR* TablePath, FName KeyProperty);

	/** 已登记的默认表（子系统加载时读一遍） */
	GENIUXYCOMMON_API const TMap<FName, FRegistration>& GetRegistrations();

	/**********************************************************************/
	/*                               Row Key                              */
	/**********************************************************************/
	/**
	 * 一行的键列值转成它应该叫什么行名：`UClass` / `TSubclassOf` → 类名；
	 * `FGameplayTag` → tag 名；`FName` / `FString` → 本身。其余类型、没填都返回 `NAME_None`。
	 */
	GENIUXYCOMMON_API FName GetRowKeyName(const UScriptStruct* RowStruct, const uint8* RowData, FName KeyProperty);

#if WITH_EDITOR
	/** 行名整理结果：改了几行、几行因为目标行名被占着没动 */
	struct FNormalizeResult
	{
		int32 Renamed = 0;
		int32 Skipped = 0;
	};

	/**
	 * 把行名统一成键列的名字。改的是资产本身，所以只在编辑器里有。
	 *
	 * - 键列没填 / 算不出名字的行原样留着（交给审计去点，这里不删不猜）；
	 * - 目标行名已被别的行占用的跳过：`AddRow` 内部会先删同名行，不挡就是「改个行名把人家吃掉」；
	 * - 调用方负责保存资产（这里只 `MarkPackageDirty`）。
	 */
	GENIUXYCOMMON_API FNormalizeResult NormalizeRowNames(UDataTable* Table, FName KeyProperty);
#endif
}
