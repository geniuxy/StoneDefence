#pragma once

#include "CoreMinimal.h"
#include "Widgets/Cores/GeCommonUserWidgetBase.h"
#include "TDWidgetDebugPanel.generated.h"

class UBorder;
class UCommonTextBlock;
class UScrollBox;

/**
 * 调试用总表（F1 开关）：把各数据表 + UTDGameSettings 的当前数值拼成一段多行文本显示。
 * 布局在 WBP 子类里（`BP_Widget_DebugPanel`），这里只认 BindWidget 绑上来的文本块；打开时重读一遍表。
 */
UCLASS()
class GENIUXYTD_API UTDWidgetDebugPanel : public UGeCommonUserWidgetBase
{
	GENERATED_BODY()

	/**********************************************************************/
	/*                             Lifecycle                              */
	/**********************************************************************/
public:
	virtual void NativeConstruct() override;

	/**********************************************************************/
	/*                               Focus                                */
	/**********************************************************************/
public:
	/** 抢到键盘焦点（打开面板时控制器调它；点面板里的内容也会调） */
	void TakeFocus();

	/**********************************************************************/
	/*                               Input                                */
	/**********************************************************************/
private:
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** 面板上的滚轮一律吃掉：滚动框滚到头也别冒泡到视口去缩放相机 */
	virtual FReply NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/**********************************************************************/
	/*                              Summary                               */
	/**********************************************************************/
public:
	/** 重读所有表 + 全局配置刷新文本；表是静态数据，F1 打开时调一次就够 */
	void RefreshSummary();

private:
	/** 拼「总表」正文：全局配置 + 塔 / 升级 / 敌人 / 波次 / 卡牌 / 能力 */
	FString BuildSummaryText() const;

	/**********************************************************************/
	/*                           Bound Widgets                            */
	/**********************************************************************/
private:
	/** 面板外框 / 滚动框：WBP 里同名，NativeConstruct 里要把它们改回可命中 */
	UPROPERTY(meta = (BindWidget))
	UBorder* PanelBorder;

	UPROPERTY(meta = (BindWidget))
	UScrollBox* PanelScroll;

	/** WBP 里的同名文本块（多行），必须有 */
	UPROPERTY(meta = (BindWidget))
	UCommonTextBlock* StatsText;
};
