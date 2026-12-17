// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class GeniuxyTD : ModuleRules
{
	public GeniuxyTD(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.AddRange(
			new string[]
			{
				// ... add public include paths required here ...
			}
		);

		PrivateIncludePaths.AddRange(
			new string[]
			{
				// ... add other private include paths required here ...
			}
		);

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				// 公共头里继承了 AGeActorBase / AGeCharacterBase（它们的头文件引用 Engine），
				// 所以 Engine 和 GeniuxyCommon 都必须是 public，否则调用方编译时找不到
				"Engine",
				"GeniuxyCommon",
				// ATDCharacterBase 的公共头里挂了 UGeAbilitySystemComponent / UGeAttributeSetBase，
				// 这两个类都在 GeniuxyGAS，所以它也得是 public
				"GeniuxyGAS",
				// TDTags / TDTagHelper 的公共头里直接用了 FGameplayTag，属性集与 GE 的类型来自 GameplayAbilities，
				// 两个都得 public，否则引用这些头的模块编译不过
				"GameplayTags",
				"GameplayAbilities",
				// HUD 是 UMG + CommonUI 控件（公共头继承了 GeCommonUserWidgetBase / UCommonListView），
				// 它们出现在公共头里，所以也得是 public
				"UMG",
				"CommonUI",
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Slate",
				"SlateCore",
				// EKeys / FKey / FInputAxisKeyBinding 在 InputCore 里；Engine 不会帮插件 DLL 链接这些符号，
				// TDCameraPawn 用了 BindAxisKey 就必须显式依赖，不然报一堆 unresolved external
				"InputCore",
			}
		);

		// UTDWidgetBlueprintBuilder 用 UWidgetBlueprint / UWidgetTree 搭 WBP 控件树，只在编辑器里编
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(
				new string[]
				{
					"UnrealEd",
					"UMGEditor",
				}
			);
		}

		DynamicallyLoadedModuleNames.AddRange(
			new string[]
			{
				// ... add any modules that your module loads dynamically here ...
			}
			);
	}
}
