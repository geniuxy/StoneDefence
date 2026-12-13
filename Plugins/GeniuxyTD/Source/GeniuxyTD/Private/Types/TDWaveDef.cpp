#include "Types/TDWaveDef.h"

#include "Data/GeDataTableSubsystem.h"

namespace TDWaveDefs
{
	const FTDWaveDef* FindByIndex(int32 WaveIndex)
	{
		UGeDataTableSubsystem* DataTables = UGeDataTableSubsystem::Get();
		if (!DataTables)
		{
			return nullptr;
		}

		DataTables->EnsureTablesLoaded();

		const UDataTable* Table = DataTables->GetTable(FName(TableId));
		if (!Table || Table->GetRowStruct() != FTDWaveDef::StaticStruct())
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
}
