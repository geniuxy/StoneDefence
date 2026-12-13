#include "Types/TDWaveDef.h"

#include "Data/GeDataTableSubsystem.h"

namespace
{
	/** 加载过的波次表；没登记 / 加载失败 / 行结构对不上都返回 nullptr */
	const UDataTable* GetWaveTable()
	{
		UGeDataTableSubsystem* DataTables = UGeDataTableSubsystem::Get();
		if (!DataTables)
		{
			return nullptr;
		}

		DataTables->EnsureTablesLoaded();

		const UDataTable* Table = DataTables->GetTable(FName(TDWaveDefs::TableId));
		if (!Table || Table->GetRowStruct() != FTDWaveDef::StaticStruct())
		{
			return nullptr;
		}

		return Table;
	}
}

namespace TDWaveDefs
{
	const FTDWaveDef* FindByIndex(int32 WaveIndex)
	{
		const UDataTable* Table = GetWaveTable();
		if (!Table)
		{
			return nullptr;
		}

		for (const TPair<FName, uint8*>& RowPair : Table->GetRowMap())
		{
			const FTDWaveDef* Row = reinterpret_cast<const FTDWaveDef*>(RowPair.Value);
			if (Row && Row->WaveIndex == WaveIndex)
			{
				return Row;
			}
		}

		return nullptr;
	}

	const FTDWaveDef* FindNext(int32 AfterIndex)
	{
		const UDataTable* Table = GetWaveTable();
		if (!Table)
		{
			return nullptr;
		}

		const FTDWaveDef* Best = nullptr;
		for (const TPair<FName, uint8*>& RowPair : Table->GetRowMap())
		{
			const FTDWaveDef* Row = reinterpret_cast<const FTDWaveDef*>(RowPair.Value);
			if (!Row || Row->WaveIndex <= AfterIndex)
			{
				continue;
			}

			if (!Best || Row->WaveIndex < Best->WaveIndex)
			{
				Best = Row;
			}
		}

		return Best;
	}

	int32 GetWaveCount()
	{
		const UDataTable* Table = GetWaveTable();
		return Table ? Table->GetRowMap().Num() : 0;
	}
}
