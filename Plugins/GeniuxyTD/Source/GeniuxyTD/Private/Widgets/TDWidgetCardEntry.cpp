#include "Widgets/TDWidgetCardEntry.h"

#include "Card/TDCardDeckComponent.h"
#include "CommonLazyImage.h"
#include "CommonTextBlock.h"
#include "Components/ProgressBar.h"
#include "Engine/Texture2D.h"
#include "Types/TDCardDef.h"

/**********************************************************************/
/*                          Card Entry Data                           */
/**********************************************************************/

void UTDCardEntryData::RefreshFromDeck(UTDCardDeckComponent* InDeck, int32 InHandIndex)
{
	CardDeck = InDeck;
	HandIndex = InHandIndex;
	if (!InDeck)
	{
		CardTag = FGameplayTag();
		DisplayName = FText::GetEmpty();
		Cost = 0;
		CooldownTotal = 0.f;
		bUsable = false;
		UnusableReason = TEXT("没有卡组");
		return;
	}

	const TArray<FGameplayTag>& Hand = InDeck->GetHand();
	CardTag = Hand.IsValidIndex(InHandIndex) ? Hand[InHandIndex] : FGameplayTag();
	Cost = InDeck->GetCost(CardTag);

	const FTDCardDef* CardDef = TDCardDefs::Find(CardTag);
	DisplayName = (CardDef && !CardDef->DisplayName.IsEmpty()) ? CardDef->DisplayName : FText::FromString(CardTag.ToString());
	CooldownTotal = CardDef ? FMath::Max(0.f, CardDef->CooldownSeconds) : 0.f;

	bUsable = InDeck->CanUseCard(InHandIndex, &UnusableReason);
	if (bUsable)
	{
		UnusableReason.Reset();
	}
}

float UTDCardEntryData::GetCooldownRemaining() const
{
	return CardDeck.IsValid() ? CardDeck->GetCooldownRemaining(CardTag) : 0.f;
}

UTDCardDeckComponent* UTDCardEntryData::GetCardDeck() const
{
	return CardDeck.Get();
}

/**********************************************************************/
/*                             Lifecycle                              */
/**********************************************************************/

void UTDWidgetCardEntry::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!CardData)
	{
		return;
	}

	// 只在冷却中逐帧动遮罩；冷却结束由卡组广播 → HUD 刷快照 → OnDataChanged 走全量刷新
	const float Remaining = CardData->GetCooldownRemaining();
	if (Remaining > 0.f)
	{
		RefreshCooldown(Remaining);
	}
}

void UTDWidgetCardEntry::NativeOnClicked()
{
	Super::NativeOnClicked();

	if (CardData && CardData->GetCardDeck())
	{
		CardData->GetCardDeck()->RequestUseCard(CardData->GetHandIndex());
	}
}

void UTDWidgetCardEntry::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	Super::NativeOnListItemObjectSet(ListItemObject);

	CardData = Cast<UTDCardEntryData>(ListItemObject);
	RefreshDisplay();
}

void UTDWidgetCardEntry::OnDataChanged()
{
	RefreshDisplay();
}

/**********************************************************************/
/*                              Refresh                               */
/**********************************************************************/

void UTDWidgetCardEntry::RefreshDisplay()
{
	if (!CardData || !CardNameText || !CostText)
	{
		return;
	}

	CardNameText->SetText(CardData->GetDisplayName());
	CostText->SetText(FText::FromString(FString::Printf(TEXT("金币 %d"), CardData->GetCost())));
	RefreshIcon();

	// 与按钮交互无关的状态只在这儿改：置灰走 RenderOpacity，能不能点走 SetIsEnabled
	const bool bUsable = CardData->IsUsable();
	SetIsEnabled(bUsable);
	SetRenderOpacity(bUsable ? 1.f : 0.5f);

	RefreshCooldown(CardData->GetCooldownRemaining());
}

void UTDWidgetCardEntry::RefreshIcon()
{
	if (!CardIconImage)
	{
		return;
	}

	UTexture2D* IconTexture = nullptr;
	if (const FTDCardDef* CardDef = TDCardDefs::Find(CardData->GetCardTag()))
	{
		IconTexture = CardDef->Icon.LoadSynchronous();
	}

	// 卡表没填 Icon 就收起控件，别留一块空白把名字挤下去
	CardIconImage->SetVisibility(IconTexture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (IconTexture)
	{
		CardIconImage->SetBrushFromTexture(IconTexture);
	}
}

void UTDWidgetCardEntry::RefreshCooldown(float Remaining)
{
	if (!CardData || !CooldownMask || !StatusText)
	{
		return;
	}

	const float Total = CardData->GetCooldownTotal();
	const bool bCooling = Remaining > 0.f && Total > 0.f;

	CooldownMask->SetVisibility(bCooling ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (bCooling)
	{
		CooldownMask->SetPercent(FMath::Clamp(Remaining / Total, 0.f, 1.f));
		StatusText->SetText(FText::FromString(FString::Printf(TEXT("冷却中 %.1fs"), Remaining)));
		return;
	}

	// 没在冷却：不可用就把 CanUseCard 给的原因摆出来（金币不够等），能用就留空
	StatusText->SetText(FText::GetEmpty());
	SetToolTipText(FText::FromString(CardData->GetUnusableReason()));
}
