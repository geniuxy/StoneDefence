#include "Types/TDTowerDef.h"

#include "Data/GeDataTableSubsystem.h"

namespace TDTowerDefs
{
	const FTDTowerDef* TDTowerDefs::Find(const FGameplayTag& TowerTag)
	{
		if (!TowerTag.IsValid())
		{
			return nullptr;
		}

		// 塔在 BeginPlay 里套表，可能比 GameState 的加载更早，所以这里保证表已加载
		UGeDataTableSubsystem* DataTables = UGeDataTableSubsystem::Get();
		if (!DataTables)
		{
			return nullptr;
		}

		DataTables->EnsureTablesLoaded();
		return DataTables->FindRow<FTDTowerDef>(FName(TableId), TowerTag.GetTagName());
	}
}
