// Some copyright should be here...

using UnrealBuildTool;

public class GeniuxyCommon : ModuleRules
{
	public GeniuxyCommon(ReadOnlyTargetRules Target) : base(Target)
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
				// 公共头里会出现 UWorld / AActor / ACharacter（Climb/GeClimbProbe.h），
				// 所以 Engine 必须是 public —— 不然就成了「靠调用方自己碰巧有 Engine」
				"Engine",
				"UMG",
				"CommonUI",
				// 公共头 Utils/GeDebugHelper.h 带了 Settings/GeGameSettings.h（Engine/DeveloperSettings.h），
				// 下游模块 include 它就需要 DeveloperSettings 的 include path，所以放 public
				"DeveloperSettings",
				// 公共头 Actors/GeProjectileBase.h 里带着 FGameplayEffectSpecHandle，
				// 引用它的模块必须有 GameplayAbilities 的 include path，所以放 public
				"GameplayAbilities",
				// 公共头 Widgets/Cursors/GeSelectableCursor.h 继承了 SLeafWidget，Slate / SlateCore 也得 public
				"Slate",
				"SlateCore",
				// ... add other public dependencies that you statically link with here ...
			}
		);
			
		
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreUObject",
				"Engine",
				"GameplayTags",
				// ... add private dependencies that you statically link with here ...	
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
