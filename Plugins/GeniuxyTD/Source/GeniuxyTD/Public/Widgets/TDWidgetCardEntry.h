#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Widgets/Components/Button/GeCommonButtonSelection.h"
#include "Widgets/Components/ListEntryDataObjects/GeListEntryDataObjectBase.h"
#include "TDWidgetCardEntry.generated.h"

class UCommonLazyImage;
class UCommonTextBlock;
class UProgressBar;
class UTDCardDeckComponent;
class UTexture2D;

/**********************************************************************/
/*                          Card Entry Data                           */
/**********************************************************************/

/** 一张卡在卡牌栏里的快照：状态变了由 HUD 重填，再广播 OnDataChanged 让格子重画 */
UCLASS()
class GENIUXYTD_API UTDCardEntryData : public UGeListEntryDataObjectBase
{
	GENERATED_BODY()

public:
	/** 从卡组 / 卡表 / 当前金币重填快照；冷却剩余不进快照，倒计时由格子自己问卡组 */
	void RefreshFromDeck(UTDCardDeckComponent* InDeck, int32 InHandIndex);

	int32 GetHandIndex() const { return HandIndex; }

	const FGameplayTag& GetCardTag() const { return CardTag; }

	const FText& GetDisplayName() const { return DisplayName; }

	const TSoftObjectPtr<UTexture2D>& GetIcon() const { return Icon; }

	int32 GetCost() const { return Cost; }

	float GetCooldownTotal() const { return CooldownTotal; }

	bool IsUsable() const { return bUsable; }

	const FString& GetUnusableReason() const { return UnusableReason; }

	float GetCooldownRemaining() const;

	/** 不拖引用链：卡组跟着控制器活，格子只是每帧问一下剩余秒数 */
	UTDCardDeckComponent* GetCardDeck() const;

private:
	UPROPERTY()
	int32 HandIndex = 0;

	UPROPERTY()
	FGameplayTag CardTag;

	UPROPERTY()
	FText DisplayName;

	UPROPERTY()
	TSoftObjectPtr<UTexture2D> Icon;

	UPROPERTY()
	int32 Cost = 0;

	UPROPERTY()
	float CooldownTotal = 0.f;

	UPROPERTY()
	bool bUsable = false;

	UPROPERTY()
	FString UnusableReason;

	TWeakObjectPtr<UTDCardDeckComponent> CardDeck;
};

/**********************************************************************/
/*                             Card Entry                             */
/**********************************************************************/

/**
 * 卡牌栏的一格：点它 = 用这张卡（走 UTDCardDeckComponent::RequestUseCard）。
 * 冷却时压进度条遮罩 + 倒计时，不可用时置灰并显示 CanUseCard 给的原因。
 * 美术 / 布局走 WBP 子类：ListView 的 EntryWidgetClass 必须是蓝图类（纯 C++ 类会被换成一句报错文字）。
 */
UCLASS()
class GENIUXYTD_API UTDWidgetCardEntry : public UGeCommonButtonSelection
{
	GENERATED_BODY()

	/**********************************************************************/
	/*                             Lifecycle                              */
	/**********************************************************************/
protected:
	//~Begin UUserWidget UFunction
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	//~End UUserWidget UFunction

	//~Begin UCommonButtonBase UFunction
	virtual void NativeOnClicked() override;
	//~End UCommonButtonBase UFunction

	//~Begin IUserObjectListEntry UFunction
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	//~End IUserObjectListEntry UFunction

	/** 快照变了（进冷却 / 冷却结束 / 金币变化）由 HUD 广播过来 */
	virtual void OnDataChanged() override;

	/**********************************************************************/
	/*                              Refresh                               */
	/**********************************************************************/
private:
	/** 按快照全量刷一次：名字 / 造价 / 图标 / 可用状态 / 置灰原因 */
	void RefreshDisplay();

	/** 按快照里的 Icon 刷图标；没填图就收起控件 */
	void RefreshIcon();

	/** 冷却中逐帧更新遮罩和倒计时；没在冷却时显示不可用原因 */
	void RefreshCooldown(float Remaining);

	/**********************************************************************/
	/*                           Bound Widgets                            */
	/**********************************************************************/
private:
	/** WBP 里的同名控件，必须有（缺了 WBP 编译直接报错） */
	UPROPERTY(meta = (BindWidget))
	UCommonLazyImage* CardIconImage;

	UPROPERTY(meta = (BindWidget))
	UCommonTextBlock* CardNameText;

	UPROPERTY(meta = (BindWidget))
	UCommonTextBlock* CostText;

	UPROPERTY(meta = (BindWidget))
	UCommonTextBlock* StatusText;

	UPROPERTY(meta = (BindWidget))
	UProgressBar* CooldownMask;

	UPROPERTY()
	TObjectPtr<UTDCardEntryData> CardData;
};
