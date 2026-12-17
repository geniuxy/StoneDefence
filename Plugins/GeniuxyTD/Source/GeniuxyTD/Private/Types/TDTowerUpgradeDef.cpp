#include "Types/TDTowerUpgradeDef.h"

#include "Data/GeDataTableSubsystem.h"

namespace
{
	/** 链最长几级：防表里配成环时死循环，超过就当没有下一级 */
	constexpr int32 MaxChainSteps = 32;

	const UDataTable* GetUpgradeTable()
	{
		UGeDataTableSubsystem* DataTables = UGeDataTableSubsystem::Get();
		if (!DataTables)
		{
			return nullptr;
		}

		DataTables->EnsureTablesLoaded();
		const UDataTable* Table = DataTables->GetTable(FName(TDTowerUpgradeDefs::TableId));
		const UScriptStruct* RowStruct = Table ? Table->GetRowStruct() : nullptr;
		if (!Table || !RowStruct || !RowStruct->IsChildOf(FTDTowerUpgradeDef::StaticStruct()))
		{
			return nullptr;
		}

		return Table;
	}

	template <typename PredicateT>
	const FTDTowerUpgradeDef* ScanRow(const UDataTable* Table, PredicateT&& RowFilter)
	{
		for (const TPair<FName, uint8*>& RowPair : Table->GetRowMap())
		{
			const FTDTowerUpgradeDef* Row = reinterpret_cast<const FTDTowerUpgradeDef*>(RowPair.Value);
			if (Row && RowFilter(*Row))
			{
				return Row;
			}
		}

		return nullptr;
	}

	/** 沿升级链从 FromTag 往后走的结果：走了几步、累计升级费 */
	struct FChainWalk
	{
		int32 Steps = 0;
		int32 TotalCost = 0;
	};

	/** 从 FromTag 往后走；StopTag 有效时走到它就停，否则一直走到链尾 */
	FChainWalk WalkChain(const FGameplayTag& FromTag, const FGameplayTag& StopTag)
	{
		FChainWalk Result;
		FGameplayTag Cursor = FromTag;
		while (Result.Steps < MaxChainSteps && Cursor.IsValid() && Cursor != StopTag)
		{
			const FTDTowerUpgradeDef* Row = TDTowerUpgradeDefs::Find(Cursor);
			if (!Row || !Row->ToTag.IsValid())
			{
				break;
			}

			Result.TotalCost += FMath::Max(0, Row->UpgradeCost);
			Cursor = Row->ToTag;
			++Result.Steps;
		}

		return Result;
	}
}

namespace TDTowerUpgradeDefs
{
	const FTDTowerUpgradeDef* Find(const FGameplayTag& FromTag)
	{
		if (!FromTag.IsValid())
		{
			return nullptr;
		}

		UGeDataTableSubsystem* DataTables = UGeDataTableSubsystem::Get();
		if (!DataTables)
		{
			return nullptr;
		}

		// 键列是 FromTag，行名对齐时 O(1)；没对齐 FindRow 自己退回扫列
		DataTables->EnsureTablesLoaded();
		return DataTables->FindRow<FTDTowerUpgradeDef>(FName(TableId), FromTag.GetTagName());
	}

	FGameplayTag FindRootTag(const FGameplayTag& Tag)
	{
		if (!Tag.IsValid())
		{
			return Tag;
		}

		const UDataTable* Table = GetUpgradeTable();
		if (!Table)
		{
			return Tag;
		}

		// 表很小，倒着找前驱一路走到 1 级；没有前驱的那级就是 1 级
		FGameplayTag Cursor = Tag;
		for (int32 Step = 0; Step < MaxChainSteps; ++Step)
		{
			const FTDTowerUpgradeDef* PrevRow = ScanRow(Table, [&Cursor](const FTDTowerUpgradeDef& Row)
			{
				return Row.ToTag == Cursor;
			});
			if (!PrevRow || !PrevRow->FromTag.IsValid())
			{
				break;
			}

			Cursor = PrevRow->FromTag;
		}

		return Cursor;
	}

	int32 GetLevelNumber(const FGameplayTag& Tag)
	{
		if (!Tag.IsValid())
		{
			return 1;
		}

		// 从 1 级 tag 走到 Tag 的步数 + 1；Tag 不在链上（表里没配）走到链尾停，也按 1 级算不出错
		return WalkChain(FindRootTag(Tag), Tag).Steps + 1;
	}

	int32 GetMaxLevel(const FGameplayTag& Tag)
	{
		if (!Tag.IsValid())
		{
			return 1;
		}

		return WalkChain(FindRootTag(Tag), FGameplayTag()).Steps + 1;
	}

	int32 SumUpgradeCost(const FGameplayTag& FromTag, const FGameplayTag& ToTag)
	{
		if (!FromTag.IsValid() || !ToTag.IsValid() || FromTag == ToTag)
		{
			return 0;
		}

		return WalkChain(FromTag, ToTag).TotalCost;
	}
}
