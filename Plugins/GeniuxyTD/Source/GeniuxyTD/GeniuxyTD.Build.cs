// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class GeniuxyTD : ModuleRules
{
	public GeniuxyTD(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		
		PublicIncludePaths.AddRange(
			new string[] {
				// ... add public include paths required here ...
			}
			);
				
		
		PrivateIncludePaths.AddRange(
			new string[] {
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
				// TDPathDebugWalker 在公共头里实现了 IAbilitySystemInterface、用到 FGameplayTag，
				// 这两个都得 public，不然引用这个头的模块编译不过
				"GameplayTags",
				"GameplayAbilities",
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
		
		
		DynamicallyLoadedModuleNames.AddRange(
			new string[]
			{
				// ... add any modules that your module loads dynamically here ...
			}
			);
	}
}
