#include "GeniuxyCommonEditor.h"

#include "AssetRegistry/AssetData.h"
#include "ContentBrowserModule.h"
#include "Data/GeDataTableSettings.h"
#include "Engine/DataTable.h"
#include "Framework/Commands/UIAction.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/MultiBox/MultiBoxExtender.h"
#include "Framework/Notifications/NotificationManager.h"
#include "IContentBrowserSingleton.h"
#include "Misc/MessageDialog.h"
#include "Modules/ModuleManager.h"
#include "Textures/SlateIcon.h"
#include "Utils/GeDataTableHelper.h"
#include "Widgets/Notifications/SNotificationList.h"

#define LOCTEXT_NAMESPACE "GeniuxyCommonEditor"

IMPLEMENT_MODULE(FGeniuxyCommonEditorModule, GeniuxyCommonEditor)

namespace
{
	/**
	 * 一张 DataTable 的键列从哪来：Settings 的覆盖项优先，其次是各插件模块登记的默认值。
	 * 按资产路径比，因为编辑器里手上只有资产，没有 TableId。
	 */
	FName ResolveKeyProperty(const UDataTable* Table)
	{
		if (!Table)
		{
			return NAME_None;
		}

		const FSoftObjectPath TablePath(Table);

		if (const UGeDataTableSettings* Settings = GetDefault<UGeDataTableSettings>())
		{
			for (const FGeDataTableDef& Def : Settings->Tables)
			{
				if (Def.Table.ToSoftObjectPath() == TablePath && !Def.KeyProperty.IsNone())
				{
					return Def.KeyProperty;
				}
			}
		}

		for (const TPair<FName, GeDataTable::FRegistration>& Pair : GeDataTable::GetRegistrations())
		{
			if (Pair.Value.TablePath == TablePath)
			{
				return Pair.Value.KeyProperty;
			}
		}

		return NAME_None;
	}
}

/**********************************************************************/
/*                          Module Lifetime                           */
/**********************************************************************/

void FGeniuxyCommonEditorModule::StartupModule()
{
	FContentBrowserModule& ContentBrowser = FModuleManager::LoadModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser"));
	TArray<FContentBrowserMenuExtender_SelectedAssets>& Extenders = ContentBrowser.GetAllAssetViewContextMenuExtenders();
	Extenders.Add(FContentBrowserMenuExtender_SelectedAssets::CreateRaw(
		this, &FGeniuxyCommonEditorModule::ExtendAssetContextMenu));
	AssetViewContextMenuHandle = Extenders.Last().GetHandle();
}

void FGeniuxyCommonEditorModule::ShutdownModule()
{
	if (!FModuleManager::Get().IsModuleLoaded(TEXT("ContentBrowser")))
	{
		return;
	}

	FContentBrowserModule& ContentBrowser = FModuleManager::GetModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser"));
	TArray<FContentBrowserMenuExtender_SelectedAssets>& Extenders = ContentBrowser.GetAllAssetViewContextMenuExtenders();
	Extenders.RemoveAll([this](const FContentBrowserMenuExtender_SelectedAssets& Extender)
	{
		return Extender.GetHandle() == AssetViewContextMenuHandle;
	});
}

/**********************************************************************/
/*                            Asset Menu                              */
/**********************************************************************/

TSharedRef<FExtender> FGeniuxyCommonEditorModule::ExtendAssetContextMenu(const TArray<FAssetData>& SelectedAssets)
{
	TSharedRef<FExtender> Extender = MakeShared<FExtender>();

	// 只认数据表：选中的是一堆蓝图/材质时不往菜单里塞东西
	bool bHasDataTable = false;
	for (const FAssetData& Asset : SelectedAssets)
	{
		const UClass* AssetClass = Asset.GetClass();
		if (AssetClass && AssetClass->IsChildOf(UDataTable::StaticClass()))
		{
			bHasDataTable = true;
			break;
		}
	}

	if (!bHasDataTable)
	{
		return Extender;
	}

	Extender->AddMenuExtension(
		TEXT("GetAssetActions"),
		EExtensionHook::After,
		nullptr,
		FMenuExtensionDelegate::CreateRaw(this, &FGeniuxyCommonEditorModule::AddDataTableMenuEntries));

	return Extender;
}

void FGeniuxyCommonEditorModule::AddDataTableMenuEntries(FMenuBuilder& MenuBuilder)
{
	MenuBuilder.AddMenuEntry(
		LOCTEXT("NormalizeRowNames", "Ge：行名对齐键列"),
		LOCTEXT(
			"NormalizeRowNamesToolTip",
			"把选中数据表的行名改成键列的值（类名 / tag 名）。改的是资产本身，执行后要保存"),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateStatic(&FGeniuxyCommonEditorModule::NormalizeSelectedTables)));
}

void FGeniuxyCommonEditorModule::NormalizeSelectedTables()
{
	FContentBrowserModule& ContentBrowser = FModuleManager::LoadModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser"));
	TArray<FAssetData> SelectedAssets;
	ContentBrowser.Get().GetSelectedAssets(SelectedAssets);

	int32 RenamedRows = 0;
	int32 SkippedRows = 0;
	int32 TouchedTables = 0;
	TArray<FString> UnregisteredTables;

	for (const FAssetData& Asset : SelectedAssets)
	{
		UDataTable* Table = Cast<UDataTable>(Asset.GetAsset());
		if (!Table)
		{
			continue;
		}

		const FName KeyProperty = ResolveKeyProperty(Table);
		if (KeyProperty.IsNone())
		{
			UnregisteredTables.Add(Table->GetName());
			continue;
		}

		const GeDataTable::FNormalizeResult Result = GeDataTable::NormalizeRowNames(Table, KeyProperty);
		if (Result.Renamed > 0)
		{
			++TouchedTables;
		}

		RenamedRows += Result.Renamed;
		SkippedRows += Result.Skipped;
	}

	// 没登记键列的表要让用户知道怎么补，光一条通知说不清，用弹窗
	if (!UnregisteredTables.IsEmpty())
	{
		const FString TableList = FString::Join(UnregisteredTables, TEXT("、"));
		FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(FString::Printf(
			TEXT("这些数据表没有登记键列，跳过：%s\n\n")
			TEXT("登记方式：在拥有它的模块 StartupModule 里 GeDataTable::RegisterTable(TableId, 路径, 键列)，")
			TEXT("或在 Project Settings → Game → Ge Data Tables 加一条同 ID 的覆盖项。"),
			*TableList)));
		return;
	}

	FString Message;
	if (RenamedRows > 0)
	{
		Message = SkippedRows > 0
			? FString::Printf(
				TEXT("行名整理：%d 张表改了 %d 行，%d 行目标名被占用跳过。记得保存（Ctrl+S）"),
				TouchedTables,
				RenamedRows,
				SkippedRows)
			: FString::Printf(TEXT("行名整理：%d 张表改了 %d 行。记得保存（Ctrl+S）"), TouchedTables, RenamedRows);
	}
	else
	{
		Message = TEXT("行名已经和键列一致，不用改");
	}

	FNotificationInfo Info(FText::FromString(Message));
	Info.ExpireDuration = 8.f;
	Info.bUseSuccessFailIcons = true;

	TSharedPtr<SNotificationItem> Notification = FSlateNotificationManager::Get().AddNotification(Info);
	if (Notification.IsValid())
	{
		Notification->SetCompletionState(RenamedRows > 0 ? SNotificationItem::CS_Success : SNotificationItem::CS_None);
	}
}

#undef LOCTEXT_NAMESPACE
