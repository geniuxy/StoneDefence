#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateColor.h"
#include "Widgets/TDCommonUserWidgetBase.h"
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
 * 布局在 WBP 子类里（`BP_Widget_GameMain`），这里只绑数据源刷数值；数值全绑委托，不轮询。
 * 共享数据源（控制器 / PlayerState / GameState）的绑定在基类，卡牌组件只有 HUD 用，这里自己跟控制器绑。
 */
UCLASS()
class GENIUXYTD_API UTDWidgetGameMain : public UTDCommonUserWidgetBase
{
	GENERATED_BODY()

	/**********************************************************************/
	/*                             Lifecycle                              */
	/**********************************************************************/
public:
	virtual void NativeConstruct() override;
	virtual void NativePreConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/**********************************************************************/
	/*                            Data Binding                            */
	/**********************************************************************/
private:
	virtual void OnControllerSourceChanged(
		ATDPlayerControllerBase* OldController, ATDPlayerControllerBase* NewController
	) override;

	virtual void OnPlayerStateSourceChanged(ATDPlayerStateBase* OldState, ATDPlayerStateBase* NewState) override;

	virtual void OnGameStateSourceChanged(ATDGameStateBase* OldState, ATDGameStateBase* NewState) override;

	void HandleGoldChanged(int32 NewGold);

	void HandleBaseHealthChanged(int32 NewBaseHealth);

	/** 基地掉血：开闪红 + 抖动（重开一局回满血不会走这里） */
	void HandleBaseDamaged(int32 Damage);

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
	/*                         Base Hit Feedback                          */
	/**********************************************************************/
private:
	/** 每帧衰减闪红：颜色红→原色、水平抖动，结束后还原文字并去掉 '-X' */
	void UpdateBaseHealthFlash(float DeltaSeconds);

	/**********************************************************************/
	/*                          Speed Indicator                           */
	/**********************************************************************/
private:
	/** 每帧比对引擎的暂停 / 倍速状态（WorldSettings 的复制值），变了才重刷文字 */
	void UpdateSpeedText();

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

	/** 速度状态（暂停 / 倍速）：WBP 里同名控件，必须有 */
	UPROPERTY(meta = (BindWidget))
	UCommonTextBlock* SpeedText;

	/** 卡牌栏列表：条目是 UTDWidgetCardEntry（WBP 里把 EntryWidgetClass 指到它的 WBP 子类） */
	UPROPERTY(meta = (BindWidget))
	UTDWidgetCardList* CardList;

	/**********************************************************************/
	/*                           Bound Sources                            */
	/**********************************************************************/
private:
	/** 本机控制器上的卡牌组件：只有 HUD 关心，不放进公共基类 */
	TWeakObjectPtr<UTDCardDeckComponent> BoundCardDeck;

	/**********************************************************************/
	/*                           Runtime State                            */
	/**********************************************************************/
private:
	/** 基地受击闪红：剩余时间 / 本次伤害 / 原始颜色与偏移（结束后还原） */
	float BaseHealthFlashTime = 0.f;
	float BaseHealthFlashDuration = 0.25f;
	int32 BaseHealthFlashDamage = 0;
	FSlateColor BaseHealthTextDefaultColor;
	FVector2D BaseHealthTextDefaultTranslation = FVector2D::ZeroVector;

	/** 速度文字上次显示的状态：和引擎当前值一致就不再 SetText（CachedSpeed 初值 -1 = 还没显示过，第一次必刷） */
	bool bCachedPaused = false;
	float CachedSpeed = -1.f;
};
