#include "Utils/GeDataTableHelper.h"

#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

namespace
{
	/** 模块启动时登记的表：只存名字和路径，不存 UObject（静态析构期是安全的） */
	TMap<FName, GeDataTable::FRegistration>& GetRegistrationMap()
	{
		static TMap<FName, GeDataTable::FRegistration> Registrations;
		return Registrations;
	}
}

void GeDataTable::RegisterTable(FName TableId, const TCHAR* TablePath, FName KeyProperty)
{
	if (TableId.IsNone() || !TablePath)
	{
		return;
	}

	FRegistration& Registration = GetRegistrationMap().Add(TableId);
	Registration.TableId = TableId;
	Registration.TablePath = FSoftObjectPath(TablePath);
	Registration.KeyProperty = KeyProperty;
}

const TMap<FName, GeDataTable::FRegistration>& GeDataTable::GetRegistrations()
{
	return GetRegistrationMap();
}

FName GeDataTable::GetRowKeyName(const UScriptStruct* RowStruct, const uint8* RowData, FName KeyProperty)
{
	const FProperty* KeyField = (RowStruct && RowData && !KeyProperty.IsNone())
		? RowStruct->FindPropertyByName(KeyProperty)
		: nullptr;
	if (!KeyField)
	{
		return NAME_None;
	}

	if (const FClassProperty* ClassField = CastField<FClassProperty>(KeyField))
	{
		const UClass* Value = Cast<UClass>(ClassField->GetObjectPropertyValue_InContainer(RowData));
		return Value ? Value->GetFName() : NAME_None;
	}

	if (const FStructProperty* StructField = CastField<FStructProperty>(KeyField))
	{
		if (StructField->Struct == FGameplayTag::StaticStruct())
		{
			const FGameplayTag& Value = *StructField->ContainerPtrToValuePtr<FGameplayTag>(RowData);
			return Value.IsValid() ? Value.GetTagName() : NAME_None;
		}

		return NAME_None;
	}

	if (const FNameProperty* NameField = CastField<FNameProperty>(KeyField))
	{
		return NameField->GetPropertyValue_InContainer(RowData);
	}

	if (const FStrProperty* StringField = CastField<FStrProperty>(KeyField))
	{
		return FName(*StringField->GetPropertyValue_InContainer(RowData));
	}

	return NAME_None;
}

#if WITH_EDITOR

GeDataTable::FNormalizeResult GeDataTable::NormalizeRowNames(UDataTable* Table, FName KeyProperty)
{
	FNormalizeResult Result;

	const UScriptStruct* RowStruct = Table ? Table->GetRowStruct() : nullptr;
	if (!RowStruct || KeyProperty.IsNone())
	{
		return Result;
	}

	// 先收集再改：边遍历 RowMap 边增删行会把迭代踩坏
	TArray<TPair<FName, FName>> Renames;
	for (const TPair<FName, uint8*>& RowPair : Table->GetRowMap())
	{
		const FName TargetName = GetRowKeyName(RowStruct, RowPair.Value, KeyProperty);
		if (TargetName.IsNone() || TargetName == RowPair.Key)
		{
			continue;
		}

		Renames.Emplace(RowPair.Key, TargetName);
	}

	if (Renames.IsEmpty())
	{
		return Result;
	}

	// 行内存归表管：AddRow 会拷贝、RemoveRow 会释放，所以按行结构对齐借一块临时内存倒一手
	uint8* RowBuffer = static_cast<uint8*>(
		FMemory::Malloc(RowStruct->GetStructureSize(), RowStruct->GetMinAlignment()));
	RowStruct->InitializeStruct(RowBuffer);

	Table->Modify();
	for (const TPair<FName, FName>& Rename : Renames)
	{
		if (Table->FindRowUnchecked(Rename.Value))
		{
			++Result.Skipped;
			continue;
		}

		const uint8* SourceRow = Table->FindRowUnchecked(Rename.Key);
		if (!SourceRow)
		{
			continue;
		}

		RowStruct->CopyScriptStruct(RowBuffer, SourceRow);
		Table->RemoveRow(Rename.Key);

		// 行结构只能单继承 FTableRowBase，基类就在偏移 0，所以行内存可以直接当 FTableRowBase 传
		Table->AddRow(Rename.Value, *reinterpret_cast<const FTableRowBase*>(RowBuffer));
		++Result.Renamed;
	}

	RowStruct->DestroyStruct(RowBuffer);
	FMemory::Free(RowBuffer);

	if (Result.Renamed > 0)
	{
		Table->MarkPackageDirty();
	}

	return Result;
}

#endif // WITH_EDITOR
