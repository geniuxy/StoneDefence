#pragma once

#include "CoreMinimal.h"
#include "Widgets/Cores/GeCommonUserWidgetBase.h"
#include "TDCommonUserWidgetBase.generated.h"

class ATDGameStateBase;
class ATDPlayerControllerBase;
class ATDPlayerStateBase;
class UTDCardDeckComponent;

/**
 * TD 控件的公共根：统一取 TD 的控制器 / PlayerState / GameState / 卡牌组件，
 * 并负责给 `BoundController` / `BoundPlayerState` / `BoundGameState` / `BoundCardDeck` 四个弱引用赋值（晚到补查、换实例重指、解绑清空）。
 * 挂哪个委托、绑不绑由子类重写 `On*SourceChanged` 决定（各控件关心的委托不一样）。
 */
UCLASS()
class GENIUXYTD_API UTDCommonUserWidgetBase : public UGeCommonUserWidgetBase
{
	GENERATED_BODY()

	/**********************************************************************/
	/*                             Lifecycle                              */
	/**********************************************************************/
public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/**********************************************************************/
	/*                            Data Binding                            */
	/**********************************************************************/
private:
	/** 给三个共享数据源指针赋值（实例变了才改），每改一个就回调子类 */
	void TryBindSharedSources();

	/** 清空三个共享数据源指针（NativeDestruct 调），并回调子类摘委托 */
	void UnbindSharedSources();

protected:
	/**
	 * 共享数据源实例换了（第一次绑上 / 换了一个 / 解绑时 New 为 nullptr）：
	 * 子类在这里自己挂 / 摘委托并刷新；默认什么都不做（比如调试面板不关心这些源）。
	 */
	virtual void OnControllerSourceChanged(ATDPlayerControllerBase* OldController, ATDPlayerControllerBase* NewController) {}
	virtual void OnPlayerStateSourceChanged(ATDPlayerStateBase* OldState, ATDPlayerStateBase* NewState) {}
	virtual void OnGameStateSourceChanged(ATDGameStateBase* OldState, ATDGameStateBase* NewState) {}
	virtual void OnCardDeckSourceChanged(UTDCardDeckComponent* OldDeck, UTDCardDeckComponent* NewDeck) {}

	/**********************************************************************/
	/*                               Lookup                               */
	/**********************************************************************/
protected:
	/** GetOwningPlayer() 转成 TD 的控制器；不是 TD 控制器 / 没有本地玩家返回 nullptr */
	ATDPlayerControllerBase* GetTDController() const;

	ATDPlayerStateBase* GetTDPlayerState() const;

	ATDGameStateBase* GetTDGameState() const;

	/** 本机控制器上的卡牌组件（手牌 / 冷却） */
	UTDCardDeckComponent* GetCardDeck() const;

	/**********************************************************************/
	/*                           Bound Sources                            */
	/**********************************************************************/
protected:
	/** 绑上了的共享数据源（子类读数值 / 调接口用；只经基类的绑定流程改） */
	TWeakObjectPtr<ATDPlayerControllerBase> BoundController;

	TWeakObjectPtr<ATDPlayerStateBase> BoundPlayerState;

	TWeakObjectPtr<ATDGameStateBase> BoundGameState;

	TWeakObjectPtr<UTDCardDeckComponent> BoundCardDeck;

private:
	/** 三个共享数据源都绑上了：之后不再逐帧补查（一局内不换实例，重开一局只重置数值） */
	bool bSharedSourcesReady = false;
};
