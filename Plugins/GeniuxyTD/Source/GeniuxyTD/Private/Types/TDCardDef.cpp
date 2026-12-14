#include "Types/TDCardDef.h"

#include "Data/GeDataTableSubsystem.h"

namespace TDCardDefs
{
	const FTDCardDef* Find(const FGameplayTag& CardTag)
	{
		if (!CardTag.IsValid())
		{
			return nullptr;
		}

		UGeDataTableSubsystem* DataTables = UGeDataTableSubsystem::Get();
		if (!DataTables)
		{
			return nullptr;
		}

		DataTables->EnsureTablesLoaded();
		return DataTables->FindRow<FTDCardDef>(FName(TableId), CardTag.GetTagName());
	}
}
