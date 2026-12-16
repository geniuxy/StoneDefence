#pragma once

#include "CoreMinimal.h"
#include "Widgets/Cores/GeCommonUserWidgetBase.h"
#include "TDWidgetGameMain.generated.h"

class ATDGameStateBase;
class ATDPlayerControllerBase;
class ATDPlayerStateBase;
class UCommonTextBlock;
class UTDCardDeckComponent;
class UTDCardEntryData;
class UTDWidgetCardList;

/**
 * TD 的 HUD：金币 / 基地血 / 波次 + 底部卡牌栏，挂在 UMG 上（不用 AHUD，那是废弃路子）。
 * 没挂 WBP 时自己搭一棵最小可用的树；数值全绑数据源委托，不轮询。
 */
UCLASS()
class GENIUXYTD_API UTDWidgetGameMain : public UGeCommonUserWidgetBase
{
	GENERATED_BODY()

	/**********************************************************************/
	/*                             Lifecycle                              */
	/**********************************************************************/
public:
	virtual void NativeOnInitialized() override;
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/**********************************************************************/
	/*                            Widget Tree                             */
	/**********************************************************************/
private:
	/** 没挂 WBP 时自己搭一棵最小可用的树（Content/ 不进版本库） */
	void BuildWidgetTree();

	/**********************************************************************/
	/*                            Data Binding                            */
	/**********************************************************************/
private:
	/** 联机时数据源可能比 HUD 晚到、重开一局会换实例：对一下指针，变了就重绑 */
	void TryBindSources();

	void UnbindSources();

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
	/*                               Lookup                               */
	/**********************************************************************/
private:
	ATDPlayerControllerBase* GetTDController() const;

	ATDPlayerStateBase* GetTDPlayerState() const;

	ATDGameStateBase* GetTDGameState() const;

	UTDCardDeckComponent* GetCardDeck() const;

	/**********************************************************************/
	/*                           Bound Widgets                            */
	/**********************************************************************/
private:
	/** 挂了 WBP 就用 WBP 里的同名控件，没挂就用自己搭的 */
	UPROPERTY(meta = (BindWidgetOptional))
	UCommonTextBlock* GoldText;

	UPROPERTY(meta = (BindWidgetOptional))
	UCommonTextBlock* BaseHealthText;

	UPROPERTY(meta = (BindWidgetOptional))
	UCommonTextBlock* WaveText;

	/** 卡牌栏列表：条目是 UTDWidgetCardEntry（WBP 里把 EntryWidgetClass 指到它的 WBP 子类） */
	UPROPERTY(meta = (BindWidgetOptional))
	UTDWidgetCardList* CardList;

	/** 卡牌栏每一格的数据对象：由 HUD 持有，格子只拿指针 */
	UPROPERTY()
	TArray<TObjectPtr<UTDCardEntryData>> CardItems;

	/**********************************************************************/
	/*                           Bound Sources                            */
	/**********************************************************************/
private:
	TWeakObjectPtr<ATDPlayerStateBase> BoundPlayerState;

	TWeakObjectPtr<ATDGameStateBase> BoundGameState;

	TWeakObjectPtr<UTDCardDeckComponent> BoundCardDeck;

	/** 三个源都绑上了：之后不再逐帧补查（一局内不换实例，重开一局只重置数值） */
	bool bSourcesReady = false;
};
