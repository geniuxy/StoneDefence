#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TDWidgetBlueprintBuilder.generated.h"

#if WITH_EDITOR
class UUserWidget;
class UWidgetBlueprint;

/**
 * 编辑器工具：用代码搭 WBP 的控件树（编辑器 Python 调）。
 * UE 5.4 的 Python 拿不到 UWidgetTree，WBP 的树只能从 C++ 建；游戏逻辑不依赖它。
 */
UCLASS()
class GENIUXYTD_API UTDWidgetBlueprintBuilder : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** 给塔面板按钮 WBP（父类 UGeCommonButtonBase）搭根节点：一根文本块 CommonButtonTextBlock 当按钮文字 */
	UFUNCTION(BlueprintCallable, Category = "TD|Editor")
	static bool BuildTowerActionButtonTree(UWidgetBlueprint* WidgetBlueprint);

	/** 给塔详情面板 WBP（父类 UTDWidgetTowerDetail）搭控件树：3 个文本 + 升级 / 出售两个按钮 */
	UFUNCTION(BlueprintCallable, Category = "TD|Editor")
	static bool BuildTowerDetailTree(UWidgetBlueprint* WidgetBlueprint, TSubclassOf<UUserWidget> ButtonWidgetClass);
};
#endif
