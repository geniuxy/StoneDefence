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
			}
			);
			
		
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Slate",
				"SlateCore",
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
