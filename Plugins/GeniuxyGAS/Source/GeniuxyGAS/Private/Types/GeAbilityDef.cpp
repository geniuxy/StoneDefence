#include "Types/GeAbilityDef.h"

#include "Data/GeDataTableSubsystem.h"
#include "GameplayTagContainer.h"

namespace GeAbilityDefs
{
	const FGeAbilityDef* GeAbilityDefs::Find(const FGameplayTag& AbilityTag)
	{
		if (!AbilityTag.IsValid())
		{
			return nullptr;
		}

		// 能力可能在 GameState BeginPlay（那里才加载表）之前就被授予，所以这里保证表已加载
		UGeDataTableSubsystem* DataTables = UGeDataTableSubsystem::Get();
		if (!DataTables)
		{
			return nullptr;
		}

		DataTables->EnsureTablesLoaded();
		return DataTables->FindRow<FGeAbilityDef>(FName(TableId), AbilityTag.GetTagName());
	}
}
