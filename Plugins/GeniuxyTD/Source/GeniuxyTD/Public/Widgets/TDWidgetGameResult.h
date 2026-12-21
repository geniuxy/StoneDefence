#pragma once

#include "CoreMinimal.h"
#include "Widgets/TDCommonUserWidgetBase.h"
#include "TDWidgetGameResult.generated.h"

class UGeCommonButtonImage;
class ATDGameStateBase;
class UTextBlock;

/**
 * 胜负结算面板：本局结束（胜 / 负）时弹出，显示到达波次 / 剩余基地血 / 剩余金币和「再来一局」。
 * 布局在 WBP 子类里（`BP_Widget_GameResult`），这里只认 BindWidget 绑上来的同名控件并刷新数值。
 */
UCLASS()
class GENIUXYTD_API UTDWidgetGameResult : public UTDCommonUserWidgetBase
{
	GENERATED_BODY()

	/**********************************************************************/
	/*                             Lifecycle                              */
	/**********************************************************************/
public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/**********************************************************************/
	/*                            Data Binding                            */
	/**********************************************************************/
private:
	/** 共享数据源的 GameState 换了：挂 / 摘结果委托并刷新面板 */
	virtual void OnGameStateSourceChanged(ATDGameStateBase* OldState, ATDGameStateBase* NewState) override;

	void HandleGameResultChanged();

	/** 结算面板的「再来一局」按钮 */
	void HandleRestartClicked();

	/**********************************************************************/
	/*                              Refresh                               */
	/**********************************************************************/
private:
	/** 按结果显隐并刷新文字：进行中整块收起，结束才弹出来 */
	void RefreshPanel();

	/**********************************************************************/
	/*                           Bound Widgets                            */
	/**********************************************************************/
private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> StatsText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UGeCommonButtonImage> RestartButton;
};
