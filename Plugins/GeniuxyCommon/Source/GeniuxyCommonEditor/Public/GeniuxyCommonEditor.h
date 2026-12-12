// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "Modules/ModuleInterface.h"

class FMenuBuilder;
struct FAssetData;

/**
 * GeniuxyCommon 的编辑器工具：给数据表加「行名对齐键列」的右键菜单。
 *
 * 为什么单独一个 Editor 模块：菜单要用 UnrealEd / ContentBrowser，那些模块不能进 Runtime；
 * 独立模块在打包版里根本不编译。为什么不做成 AssetActionUtility 蓝图：那是 Content 资产，
 * 不进版本库，换机器就丢 —— 纯 C++ 的菜单扩展反而更省事。
 */
class FGeniuxyCommonEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	/** 选中的里有 DataTable 才往「资产操作」里加一项 */
	TSharedRef<class FExtender> ExtendAssetContextMenu(const TArray<FAssetData>& SelectedAssets);

	void AddDataTableMenuEntries(FMenuBuilder& MenuBuilder);

	/** 把选中数据表的行名改成键列的值；键列从 GeDataTable 的登记项里查 */
	static void NormalizeSelectedTables();

	FDelegateHandle AssetViewContextMenuHandle;
};
