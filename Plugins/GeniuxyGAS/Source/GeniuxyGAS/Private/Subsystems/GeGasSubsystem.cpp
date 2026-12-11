// Fill out your copyright notice in the Description page of Project Settings.


#include "Subsystems/GeGasSubsystem.h"

#include "Abilities/GameplayAbility.h"
#include "DeveloperSettings/GeGasDeveloperSettings.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "Utils/GeDebugHelper.h"

UGeGasSubsystem* UGeGasSubsystem::Get()
{
	return GEngine ? GEngine->GetEngineSubsystem<UGeGasSubsystem>() : nullptr;
}

void UGeGasSubsystem::InitializeAbilityData()
{
	// 表路径来自 Project Settings（UGeGasDeveloperSettings），这里只负责加载
	const UGeGasDeveloperSettings* Settings = GetDefault<UGeGasDeveloperSettings>();
	AbilityDefTable = Settings ? Settings->GetAbilityDefTable() : nullptr;

	if (!AbilityDefTable)
	{
		Debug::Print(
			TEXT("[GA Data] 没找到 GA 配置表（Project Settings → Game → Ge Data），冷却 / 消耗按无表处理"),
			TEXT("GA.Data.NoTable"), 10.f, FColor::Orange);
		return;
	}

	// 一次性审计（只在初始化跑，不进每帧路径）：点出「按行名查不到、只能扫表」的行
	int32 MismatchedRows = 0;
	int32 EmptyClassRows = 0;
	for (const TPair<FName, uint8*>& RowPair : AbilityDefTable->GetRowMap())
	{
		const FGeAbilityDef* Row = reinterpret_cast<const FGeAbilityDef*>(RowPair.Value);
		if (!Row)
		{
			continue;
		}

		if (!Row->AbilityClass)
		{
			++EmptyClassRows;
			continue;
		}

		if (RowPair.Key != Row->AbilityClass->GetFName())
		{
			++MismatchedRows;
		}
	}

	Debug::Print(
		FString::Printf(TEXT("[GA Data] %s 载入 %d 行能力配置"), *AbilityDefTable->GetName(),
			AbilityDefTable->GetRowMap().Num()),
		TEXT("GA.Data.Loaded"), 6.f, FColor::Cyan);

	if (EmptyClassRows > 0)
	{
		Debug::Print(
			FString::Printf(TEXT("[GA Data] 有 %d 行没填 AbilityClass，这些行永远不会被匹配到"), EmptyClassRows),
			TEXT("GA.Data.EmptyClass"), 10.f, FColor::Orange);
	}

	if (MismatchedRows > 0)
	{
		Debug::Print(
			FString::Printf(
				TEXT("[GA Data] 有 %d 行行名 ≠ 能力类名，这些行会退回扫表；控制台跑 Ge.NormalizeAbilityDefRows 可一键改名"),
				MismatchedRows),
			TEXT("GA.Data.RowNameMismatch"), 10.f, FColor::Yellow);
	}
}

const FGeAbilityDef* UGeGasSubsystem::FindAbilityDef(const UClass* AbilityClass) const
{
	if (!AbilityDefTable || !AbilityClass)
	{
		return nullptr;
	}

	// 快路径：行名就是能力类名，RowMap 一次查找（审计 / 控制台命令负责把行名对齐）
	const FGeAbilityDef* NamedRow =
		AbilityDefTable->FindRow<FGeAbilityDef>(AbilityClass->GetFName(), TEXT("GeGasSubsystem"), false);
	if (NamedRow && NamedRow->AbilityClass.Get() == AbilityClass)
	{
		return NamedRow;
	}

	// 慢路径：行名没对齐时扫一遍，保证「约定没遵守」只影响性能、不影响正确性。
	// 直接遍历 RowMap 返回行指针（和属性表那套一样暴力 cast），不复制行、也不分配临时数组
	for (const TPair<FName, uint8*>& RowPair : AbilityDefTable->GetRowMap())
	{
		const FGeAbilityDef* Row = reinterpret_cast<const FGeAbilityDef*>(RowPair.Value);
		if (Row && Row->AbilityClass.Get() == AbilityClass)
		{
			return Row;
		}
	}

	return nullptr;
}

#if WITH_EDITOR
namespace
{
	/** 把 GA 配置表的行名统一成能力类名：对齐之后 FindAbilityDef 才能走 O(1) 的 RowMap 查找 */
	void NormalizeAbilityDefRowNames()
	{
		UGeGasSubsystem* GasSubsystem = UGeGasSubsystem::Get();
		UDataTable* Table = GasSubsystem ? const_cast<UDataTable*>(GasSubsystem->GetAbilityDefTable()) : nullptr;
		if (!Table)
		{
			Debug::Print(TEXT("[GA Data] 没载入配置表，先跑一次游戏让 InitializeAbilityData 把表读进来"),
				TEXT("GA.Data.NormalizeNoTable"), 6.f, FColor::Orange);
			return;
		}

		// 先收集再改：边遍历 RowMap 边增删行会把迭代踩坏
		TArray<TPair<FName, FName>> Renames;
		for (const TPair<FName, uint8*>& RowPair : Table->GetRowMap())
		{
			const FGeAbilityDef* Row = reinterpret_cast<const FGeAbilityDef*>(RowPair.Value);
			if (!Row || !Row->AbilityClass || RowPair.Key == Row->AbilityClass->GetFName())
			{
				continue;
			}
			Renames.Emplace(RowPair.Key, Row->AbilityClass->GetFName());
		}

		if (Renames.IsEmpty())
		{
			Debug::Print(TEXT("[GA Data] 行名都已对齐，不用改"), TEXT("GA.Data.Normalize"), 6.f, FColor::Green);
			return;
		}

		Table->Modify();
		for (const TPair<FName, FName>& Rename : Renames)
		{
			const FGeAbilityDef* Row = Table->FindRow<FGeAbilityDef>(Rename.Key, TEXT(""), false);
			if (!Row)
			{
				continue;
			}

			// AddRow 会拷贝一份，所以先把行内容存下来再删
			const FGeAbilityDef RowCopy = *Row;
			Table->RemoveRow(Rename.Key);
			Table->AddRow(Rename.Value, RowCopy);
		}
		Table->MarkPackageDirty();

		Debug::Print(
			FString::Printf(TEXT("[GA Data] 改了 %d 行行名，记得手动保存 %s；数据表编辑窗口要重开才会刷新"),
				Renames.Num(), *Table->GetName()),
			TEXT("GA.Data.Normalize"), 8.f, FColor::Green);
	}

	FAutoConsoleCommand NormalizeAbilityDefRowsCommand(
		TEXT("Ge.NormalizeAbilityDefRows"),
		TEXT("把 GA 配置表（Project Settings → Ge Data 里那张）的行名统一成能力类名；改完需手动保存资产"),
		FConsoleCommandDelegate::CreateStatic(&NormalizeAbilityDefRowNames));
}
#endif
