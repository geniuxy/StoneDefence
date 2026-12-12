// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class GeniuxyCommonEditor : ModuleRules
{
	public GeniuxyCommonEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				// 行名整理本身在 GeniuxyCommon（GeDataTableHelper），这里只是编辑器入口
				"GeniuxyCommon",
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"UnrealEd",
				// 资产右键菜单：GetAllAssetViewContextMenuExtenders + FMenuBuilder
				"ContentBrowser",
				"Slate",
				"SlateCore",
			}
		);
	}
}
