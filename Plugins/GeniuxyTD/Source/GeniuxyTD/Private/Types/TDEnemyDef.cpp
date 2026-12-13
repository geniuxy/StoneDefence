#include "Types/TDEnemyDef.h"

#include "Data/GeDataTableSubsystem.h"

namespace TDEnemyDefs
{
	const FTDEnemyDef* Find(const FGameplayTag& EnemyTag)
	{
		if (!EnemyTag.IsValid())
		{
			return nullptr;
		}

		// 出兵可能比 GameState 的加载更早（调试刷怪），所以这里保证表已加载
		UGeDataTableSubsystem* DataTables = UGeDataTableSubsystem::Get();
		if (!DataTables)
		{
			return nullptr;
		}

		DataTables->EnsureTablesLoaded();
		return DataTables->FindRow<FTDEnemyDef>(FName(TableId), EnemyTag.GetTagName());
	}
}
