// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/EngineSubsystem.h"
#include "Utils/GeDataTableHelper.h"
#include "GeDataTableSubsystem.generated.h"

class UDataTable;

/** 加载后的登记项：硬引用防 GC + 键列 */
USTRUCT()
struct FGeDataTableRuntime
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> Table = nullptr;

	FName KeyProperty;
};

/**
 * 数据表的统一入口：`Ge Data Tables` 里登记的表在 `Initialize` 时一次性加载，代码按
 * `FindRow<行结构>(TableId, 键名)` 取行。
 *
 * 为什么是 UEngineSubsystem：表是纯静态数据，没有 World 依赖，CDO / 编辑器里也能查，跨关卡不用重建。
 * 表由 **GameState BeginPlay 显式初始化**（`Initialize`，两端都调），不懒加载 —— 什么时候加载一眼能看出来。
 * 行数据不复制：返回表里的行指针，表再大也只占 asset 那一份内存。
 */
UCLASS()
class GENIUXYCOMMON_API UGeDataTableSubsystem : public UEngineSubsystem
{
	GENERATED_BODY()

public:
	/** 全局入口；GEngine 还没起来（极少见）时返回 nullptr */
	static UGeDataTableSubsystem* Get();

	/**********************************************************************/
	/*                            Load & Audit                            */
	/**********************************************************************/
public:
	/** 加载登记表并审计（GameState BeginPlay 里调一次，服务器和客户端都要） */
	void InitializeTables();

	/** 没加载过就加载一次：给「比 GameState BeginPlay 更早」的调用方用（例如能力授予） */
	void EnsureTablesLoaded();

	/** 是否已经加载过（加载过就不再重复加载） */
	FORCEINLINE bool IsInitialized() const { return bInitialized; }

	/** 已加载的 ID 列表（编辑器命令 / 调试用） */
	void GetLoadedTableIds(TArray<FName>& OutIds) const;

	/**********************************************************************/
	/*                               Query                                */
	/**********************************************************************/
public:
	/** 加载后的表；没登记 / 加载失败返回 nullptr */
	const UDataTable* GetTable(FName TableId) const;

	/** 登记项里配的键列；没登记返回 NAME_None */
	FName GetKeyProperty(FName TableId) const;

	/**
	 * 按「键的名字」取行：类名 / tag 名 / FName 字符串。
	 *
	 * 先走 **行名 = 键名** 的约定吃 O(1)；行名没对齐时退回扫键列，所以约定没遵守只影响性能。
	 * 表没登记、行不存在、行结构对不上都返回 nullptr。
	 */
	template <typename RowType>
	const RowType* FindRow(FName TableId, FName RowKey) const
	{
		const UDataTable* Table = GetTable(TableId);
		const UScriptStruct* RowStruct = Table ? Table->GetRowStruct() : nullptr;
		if (!RowStruct || !RowStruct->IsChildOf(RowType::StaticStruct()) || RowKey.IsNone())
		{
			return nullptr;
		}

		// 快路径：行名就是键名，RowMap 一次查找
		if (const RowType* NamedRow = Table->FindRow<RowType>(RowKey, TEXT("GeDataTable"), false))
		{
			return NamedRow;
		}

		// 慢路径：行名没对齐时扫键列，保证「约定没遵守」只影响性能、不影响正确性
		const FName KeyProperty = GetKeyProperty(TableId);
		if (KeyProperty.IsNone())
		{
			return nullptr;
		}

		for (const TPair<FName, uint8*>& RowPair : Table->GetRowMap())
		{
			if (GeDataTable::GetRowKeyName(RowStruct, RowPair.Value, KeyProperty) == RowKey)
			{
				return reinterpret_cast<const RowType*>(RowPair.Value);
			}
		}

		return nullptr;
	}

private:
	/** 加载一张表 + 审计；代码登记的和 Settings 覆盖的都走这一条 */
	void LoadTable(FName TableId, const FSoftObjectPath& TablePath, FName KeyProperty);

	/** 单张表的审计：表结构 / 键列存在性 / 空键行 / 行名没对齐 */
	void AuditTable(FName TableId, const FGeDataTableRuntime& Entry) const;

	/** ID → 加载后的表与键列 */
	UPROPERTY(Transient)
	TMap<FName, FGeDataTableRuntime> LoadedTables;

	bool bInitialized = false;
};
