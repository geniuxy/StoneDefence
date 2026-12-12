#include "Types/GeAbilityDef.h"

#include "Abilities/GameplayAbility.h"
#include "Data/GeDataTableSubsystem.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"

namespace GeAbilityDefs
{
	static const UDataTable* ResolveAbilityTable()
	{
		// 能力可能在 GameState BeginPlay（那里才加载表）之前就被授予，所以这里保证表已加载
		UGeDataTableSubsystem* DataTables = UGeDataTableSubsystem::Get();
		if (!DataTables)
		{
			return nullptr;
		}

		DataTables->EnsureTablesLoaded();
		return DataTables->GetTable(FName(TableId));
	}

	const FGeAbilityDef* Find(const FGameplayTag& AbilityTag)
	{
		if (!AbilityTag.IsValid())
		{
			return nullptr;
		}

		UGeDataTableSubsystem* DataTables = UGeDataTableSubsystem::Get();
		if (!DataTables)
		{
			return nullptr;
		}

		DataTables->EnsureTablesLoaded();
		return DataTables->FindRow<FGeAbilityDef>(FName(TableId), AbilityTag.GetTagName());
	}

	const FGeAbilityDef* FindByClass(const UClass* AbilityClass)
	{
		const UDataTable* AbilityTable = AbilityClass ? ResolveAbilityTable() : nullptr;
		if (!AbilityTable)
		{
			return nullptr;
		}

		// 能力表很小（每种能力一行），扫一遍比维护第二份 tag→类 映射省事
		for (const TPair<FName, uint8*>& DataPair : AbilityTable->GetRowMap())
		{
			const FGeAbilityDef* Row = reinterpret_cast<const FGeAbilityDef*>(DataPair.Value);
			if (Row && Row->AbilityClass.Get() == AbilityClass)
			{
				return Row;
			}
		}

		return nullptr;
	}
}
