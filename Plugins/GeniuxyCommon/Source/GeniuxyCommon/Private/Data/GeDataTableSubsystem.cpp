#include "Data/GeDataTableSubsystem.h"

#include "Data/GeDataTableSettings.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "Utils/GeDebugHelper.h"

UGeDataTableSubsystem* UGeDataTableSubsystem::Get()
{
	return GEngine ? GEngine->GetEngineSubsystem<UGeDataTableSubsystem>() : nullptr;
}

/**********************************************************************/
/*                            Load & Audit                            */
/**********************************************************************/

void UGeDataTableSubsystem::InitializeTables()
{
	LoadedTables.Reset();

	// 1) 各插件在模块 StartupModule 里登记的默认表。Common 不认识任何玩法的行结构：
	//    去掉哪个玩法插件，这里就少一条，也就不会报「表找不到」
	for (const TPair<FName, GeDataTable::FRegistration>& Pair : GeDataTable::GetRegistrations())
	{
		LoadTable(Pair.Value.TableId, Pair.Value.TablePath, Pair.Value.KeyProperty);
	}

	// 2) Project Settings 里的项覆盖同 ID 的默认值（换表路径不用改代码）
	if (const UGeDataTableSettings* Settings = GetDefault<UGeDataTableSettings>())
	{
		for (const FGeDataTableDef& Def : Settings->Tables)
		{
			LoadTable(Def.TableId, Def.Table.ToSoftObjectPath(), Def.KeyProperty);
		}
	}
}

void UGeDataTableSubsystem::LoadTable(FName TableId, const FSoftObjectPath& TablePath, FName KeyProperty)
{
	if (TableId.IsNone())
	{
		Debug::Print(TEXT("[DataTable] 有一条登记没填 TableId，跳过"), TEXT("Ge.DataTable.NoId"), 10.f, FColor::Orange);
		return;
	}

	FGeDataTableRuntime& Entry = LoadedTables.Add(TableId, FGeDataTableRuntime());
	Entry.KeyProperty = KeyProperty;
	Entry.Table = TablePath.IsValid() ? Cast<UDataTable>(TablePath.TryLoad()) : nullptr;

	if (!Entry.Table)
	{
		Debug::Print(
			FString::Printf(
				TEXT("[DataTable] 表「%s」没配资产或加载失败（%s）"),
				*TableId.ToString(),
				TablePath.IsValid() ? *TablePath.ToString() : TEXT("路径为空")),
			TEXT("Ge.DataTable.MissingTable"), 10.f, FColor::Orange);
		return;
	}

	AuditTable(TableId, Entry);
}

void UGeDataTableSubsystem::AuditTable(FName TableId, const FGeDataTableRuntime& Entry) const
{
	const UScriptStruct* RowStruct = Entry.Table ? Entry.Table->GetRowStruct() : nullptr;
	if (!RowStruct)
	{
		Debug::Print(
			FString::Printf(TEXT("[DataTable] 表「%s」没有行结构"), *TableId.ToString()),
			TEXT("Ge.DataTable.NoRowStruct"), 10.f, FColor::Red);
		return;
	}

	// 没配键列的表照样能用（只能按行名取），只是没有「行名对不齐也能查到」的兜底
	if (Entry.KeyProperty.IsNone())
	{
		return;
	}

	if (!RowStruct->FindPropertyByName(Entry.KeyProperty))
	{
		Debug::Print(
			FString::Printf(
				TEXT("[DataTable] 表「%s」的键列「%s」在行结构 %s 里找不到：行名检查和扫键列兜底都不生效"),
				*TableId.ToString(),
				*Entry.KeyProperty.ToString(),
				*RowStruct->GetName()),
			TEXT("Ge.DataTable.BadKey"), 10.f, FColor::Red);
		return;
	}

	int32 EmptyKeyRows = 0;
	int32 MismatchedRows = 0;
	for (const TPair<FName, uint8*>& RowPair : Entry.Table->GetRowMap())
	{
		const FName KeyName = GeDataTable::GetRowKeyName(RowStruct, RowPair.Value, Entry.KeyProperty);
		if (KeyName.IsNone())
		{
			++EmptyKeyRows;
			continue;
		}

		if (KeyName != RowPair.Key)
		{
			++MismatchedRows;
		}
	}

	if (EmptyKeyRows > 0)
	{
		Debug::Print(
			FString::Printf(TEXT("[DataTable] 表「%s」有 %d 行没填键列，这些行永远匹配不到"), *TableId.ToString(), EmptyKeyRows),
			TEXT("Ge.DataTable.EmptyKey"), 10.f, FColor::Orange);
	}

	if (MismatchedRows > 0)
	{
		Debug::Print(
			FString::Printf(
				TEXT("[DataTable] 表「%s」有 %d 行行名 ≠ 键名，会退回扫表；控制台跑 Ge.NormalizeDataTableRows %s 可一键改名"),
				*TableId.ToString(),
				MismatchedRows,
				*TableId.ToString()),
			TEXT("Ge.DataTable.RowNameMismatch"), 10.f, FColor::Yellow);
	}
}

void UGeDataTableSubsystem::GetLoadedTableIds(TArray<FName>& OutIds) const
{
	LoadedTables.GetKeys(OutIds);
}

/**********************************************************************/
/*                               Query                                */
/**********************************************************************/

const UDataTable* UGeDataTableSubsystem::GetTable(FName TableId) const
{
	const FGeDataTableRuntime* Entry = LoadedTables.Find(TableId);
	return Entry ? Entry->Table.Get() : nullptr;
}

FName UGeDataTableSubsystem::GetKeyProperty(FName TableId) const
{
	const FGeDataTableRuntime* Entry = LoadedTables.Find(TableId);
	return Entry ? Entry->KeyProperty : NAME_None;
}

#if WITH_EDITOR
namespace
{
	/** 把登记表的行名统一成键列名：带参数只改一张表，不带就全改 */
	void NormalizeDataTableRows(const TArray<FString>& Args, FOutputDevice& /*Out*/)
	{
		UGeDataTableSubsystem* DataTables = UGeDataTableSubsystem::Get();
		if (!DataTables)
		{
			return;
		}

		TArray<FName> TableIds;
		if (Args.Num() > 0)
		{
			TableIds.Add(FName(*Args[0]));
		}
		else
		{
			DataTables->GetLoadedTableIds(TableIds);
		}

		if (TableIds.IsEmpty())
		{
			Debug::Print(TEXT("[DataTable] 没有已加载的表，先跑一次游戏让 Initialize 把表读进来"),
				TEXT("Ge.DataTable.NormalizeNoTable"), 8.f, FColor::Orange);
			return;
		}

		int32 TotalRenamed = 0;
		for (const FName TableId : TableIds)
		{
			UDataTable* Table = const_cast<UDataTable*>(DataTables->GetTable(TableId));
			const FName KeyProperty = DataTables->GetKeyProperty(TableId);
			if (!Table || KeyProperty.IsNone())
			{
				Debug::Print(
					FString::Printf(TEXT("[DataTable] 表「%s」没加载或没配键列，跳过"), *TableId.ToString()),
					TEXT("Ge.DataTable.NormalizeSkip"), 8.f, FColor::Orange);
				continue;
			}

			const GeDataTable::FNormalizeResult Result = GeDataTable::NormalizeRowNames(Table, KeyProperty);
			TotalRenamed += Result.Renamed;

			if (Result.Skipped > 0)
			{
				Debug::Print(
					FString::Printf(
						TEXT("[DataTable] 表「%s」有 %d 行的目标行名被别的行占着（多半是键重复），这些行没改"),
						*TableId.ToString(),
						Result.Skipped),
					TEXT("Ge.DataTable.NormalizeSkipped"), 8.f, FColor::Orange);
			}

			if (Result.Renamed > 0)
			{
				Debug::Print(
					FString::Printf(
						TEXT("[DataTable] 表「%s」改了 %d 行行名，记得手动保存 %s；表编辑窗口要重开才刷新"),
						*TableId.ToString(),
						Result.Renamed,
						*Table->GetName()),
					TEXT("Ge.DataTable.Normalize"), 8.f, FColor::Green);
			}
		}

		if (TotalRenamed == 0)
		{
			Debug::Print(TEXT("[DataTable] 行名都已对齐，不用改"), TEXT("Ge.DataTable.Normalize"), 6.f, FColor::Green);
		}
	}

	FAutoConsoleCommandWithArgsAndOutputDevice NormalizeDataTableRowsCommand(
		TEXT("Ge.NormalizeDataTableRows"),
		TEXT("把登记表的行名统一成键列名（可带一个 TableId，默认全部）；改完需手动保存资产"),
		FConsoleCommandWithArgsAndOutputDeviceDelegate::CreateStatic(&NormalizeDataTableRows));
}
#endif
