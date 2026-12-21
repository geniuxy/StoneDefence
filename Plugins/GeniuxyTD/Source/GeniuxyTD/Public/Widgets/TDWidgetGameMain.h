#pragma once

#include "CoreMinimal.h"
#include "Widgets/TDCommonUserWidgetBase.h"
#include "TDWidgetGameMain.generated.h"

class ATDGameStateBase;
class ATDPlayerStateBase;
class UCommonTextBlock;
class UTDCardDeckComponent;
class UTDCardEntryData;
class UTDWidgetCardList;

/**
 * TD 的 HUD：金币 / 基地血 / 波次 + 底部卡牌栏，挂在 UMG 上（不用 AHUD，那是废弃路子）。
 * 布局在 WBP 子类里（`BP_Widget_GameMain`），这里只绑数据源刷数值；数值全绑委托，不轮询。
 * 共享数据源的绑定在基类，这里只重写回调刷新。
 */
UCLASS()
class GENIUXYTD_API UTDWidgetGameMain : public UTDCommonUserWidgetBase
{
	GENERATED_BODY()

	/**********************************************************************/
	/*                             Lifecycle                              */
	/**********************************************************************/
public:
	virtual void NativePreConstruct() override;

	/**********************************************************************/
	/*                            Data Binding                            */
	/**********************************************************************/
private:
	virtual void OnPlayerStateSourceChanged(ATDPlayerStateBase* OldState, ATDPlayerStateBase* NewState) override;

	virtual void OnGameStateSourceChanged(ATDGameStateBase* OldState, ATDGameStateBase* NewState) override;

	virtual void OnCardDeckSourceChanged(UTDCardDeckComponent* OldDeck, UTDCardDeckComponent* NewDeck) override;

	void HandleGoldChanged(int32 NewGold);

	void HandleBaseHealthChanged(int32 NewBaseHealth);

	void HandleWaveMirrorChanged();

	void HandleDeckChanged();

	/**********************************************************************/
	/*                              Refresh                               */
	/**********************************************************************/
private:
	void RefreshGold();

	void RefreshBaseHealth();

	void RefreshWave();

	/** 卡组 / 手牌换了：整栏重建（每张卡一个数据对象） */
	void RebuildCardItems();

	/** 金币或冷却变了：重填快照并广播，让每个格子自己重画 */
	void RefreshCardItems();

	/**********************************************************************/
	/*                           Bound Widgets                            */
	/**********************************************************************/
private:
	/** WBP 里的同名控件，必须有（缺了 WBP 编译直接报错） */
	UPROPERTY(meta = (BindWidget))
	UCommonTextBlock* GoldText;

	UPROPERTY(meta = (BindWidget))
	UCommonTextBlock* BaseHealthText;

	UPROPERTY(meta = (BindWidget))
	UCommonTextBlock* WaveText;

	/** 卡牌栏列表：条目是 UTDWidgetCardEntry（WBP 里把 EntryWidgetClass 指到它的 WBP 子类） */
	UPROPERTY(meta = (BindWidget))
	UTDWidgetCardList* CardList;

	/** 卡牌栏每一格的数据对象：由 HUD 持有，格子只拿指针 */
	UPROPERTY()
	TArray<TObjectPtr<UTDCardEntryData>> CardItems;
};
