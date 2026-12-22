#include "Widgets/TDWidgetGameMain.h"

#include "Card/TDCardDeckComponent.h"
#include "CommonTextBlock.h"
#include "Frameworks/GameStates/TDGameStateBase.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "GameFramework/WorldSettings.h"
#include "Types/TDWaveDef.h"
#include "Utils/GeWorldHelper.h"
#include "Widgets/TDWidgetCardEntry.h"
#include "Widgets/TDWidgetCardList.h"

/**********************************************************************/
/*                             Lifecycle                              */
/**********************************************************************/

void UTDWidgetGameMain::NativeConstruct()
{
	Super::NativeConstruct();

	// 记下基地血文本的原始样式：受击闪红结束后要还原回 WBP 里配的颜色 / 偏移
	if (BaseHealthText)
	{
		BaseHealthTextDefaultColor = BaseHealthText->GetColorAndOpacity();
		BaseHealthTextDefaultTranslation = BaseHealthText->GetRenderTransform().Translation;
	}

	UpdateSpeedText();
}

void UTDWidgetGameMain::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 条数固定不滚动，滚动条纯占位；WBP 模板里存的是 Visible，构造默认盖不住，所以这里压掉
	if (CardList)
	{
		CardList->SetScrollbarVisibility(ESlateVisibility::Collapsed);
	}
}

void UTDWidgetGameMain::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UpdateBaseHealthFlash(InDeltaTime);
	UpdateSpeedText();
}

/**********************************************************************/
/*                            Data Binding                            */
/**********************************************************************/

void UTDWidgetGameMain::OnPlayerStateSourceChanged(ATDPlayerStateBase* OldState, ATDPlayerStateBase* NewState)
{
	if (OldState)
	{
		OldState->OnGoldChanged.RemoveAll(this);
	}

	if (!NewState)
	{
		return;
	}

	NewState->OnGoldChanged.AddUObject(this, &ThisClass::HandleGoldChanged);
	RefreshGold();
	// 卡牌快照里的可买状态是 RefreshFromDeck 当时算的：PlayerState 晚到 / 初始金币没广播过来时得重算一次
	RefreshCardItems();
}

void UTDWidgetGameMain::OnGameStateSourceChanged(ATDGameStateBase* OldState, ATDGameStateBase* NewState)
{
	if (OldState)
	{
		OldState->OnBaseHealthChanged.RemoveAll(this);
		OldState->OnBaseDamaged.RemoveAll(this);
		OldState->OnWaveMirrorChanged.RemoveAll(this);
	}

	if (!NewState)
	{
		return;
	}

	NewState->OnBaseHealthChanged.AddUObject(this, &ThisClass::HandleBaseHealthChanged);
	NewState->OnBaseDamaged.AddUObject(this, &ThisClass::HandleBaseDamaged);
	NewState->OnWaveMirrorChanged.AddUObject(this, &ThisClass::HandleWaveMirrorChanged);
	RefreshBaseHealth();
	RefreshWave();
}

void UTDWidgetGameMain::OnCardDeckSourceChanged(UTDCardDeckComponent* OldDeck, UTDCardDeckComponent* NewDeck)
{
	if (OldDeck)
	{
		OldDeck->OnDeckChanged.RemoveAll(this);
	}

	if (!NewDeck)
	{
		return;
	}

	NewDeck->OnDeckChanged.AddUObject(this, &ThisClass::HandleDeckChanged);
	// 手牌跟着卡组走：换了就重建整栏，顺带按当前金币刷一遍能不能用
	RebuildCardItems();
}

void UTDWidgetGameMain::HandleGoldChanged(int32 NewGold)
{
	RefreshGold();
	RefreshCardItems();
}

void UTDWidgetGameMain::HandleBaseHealthChanged(int32 NewBaseHealth)
{
	RefreshBaseHealth();
}

void UTDWidgetGameMain::HandleBaseDamaged(int32 Damage)
{
	if (Damage <= 0)
	{
		return;
	}

	BaseHealthFlashTime = BaseHealthFlashDuration;
	BaseHealthFlashDamage = Damage;
	RefreshBaseHealth();
}

void UTDWidgetGameMain::HandleWaveMirrorChanged()
{
	RefreshWave();
}

void UTDWidgetGameMain::HandleDeckChanged()
{
	RefreshCardItems();
}

/**********************************************************************/
/*                              Refresh                               */
/**********************************************************************/

void UTDWidgetGameMain::RefreshGold()
{
	if (!GoldText)
	{
		return;
	}

	const ATDPlayerStateBase* PlayerState = BoundPlayerState.Get();
	GoldText->SetText(PlayerState
		? FText::FromString(FString::Printf(TEXT("金币 %d"), PlayerState->GetGold()))
		: FText::FromString(TEXT("金币 --")));
}

void UTDWidgetGameMain::RefreshBaseHealth()
{
	if (!BaseHealthText)
	{
		return;
	}

	const ATDGameStateBase* GameState = BoundGameState.Get();
	if (!GameState)
	{
		BaseHealthText->SetText(FText::FromString(TEXT("基地 -- / --")));
		return;
	}

	FString HealthText = FString::Printf(TEXT("基地 %d / %d"), GameState->GetBaseHealth(), GameState->GetMaxBaseHealth());
	if (BaseHealthFlashTime > 0.f && BaseHealthFlashDamage > 0)
	{
		HealthText += FString::Printf(TEXT("  -%d"), BaseHealthFlashDamage);
	}
	BaseHealthText->SetText(FText::FromString(HealthText));
}

void UTDWidgetGameMain::RefreshSpeed()
{
	if (!SpeedText)
	{
		return;
	}

	// 暂停 / 倍速直接读引擎 WorldSettings 的复制值：和世界真正停住、真正变快是同一份数据
	const UWorld* World = GetWorld();
	const AWorldSettings* WorldSettings = World ? World->GetWorldSettings() : nullptr;
	if (!WorldSettings)
	{
		SpeedText->SetText(FText::FromString(TEXT("速度 --")));
		return;
	}

	const float Speed = WorldSettings->TimeDilation;
	const bool bPaused = GeWorld::IsPaused(this);
	const FLinearColor Color = bPaused
		? FLinearColor(1.f, 0.85f, 0.25f)
		: (Speed > 1.f ? FLinearColor(0.45f, 0.9f, 1.f) : FLinearColor::White);
	const FString Label = bPaused
		? FString::Printf(TEXT("已暂停（%gx）"), Speed)
		: FString::Printf(TEXT("速度 %gx"), Speed);
	SpeedText->SetText(FText::FromString(Label));
	SpeedText->SetColorAndOpacity(FSlateColor(Color));
}

void UTDWidgetGameMain::RefreshWave()
{
	if (!WaveText)
	{
		return;
	}

	const ATDGameStateBase* GameState = BoundGameState.Get();
	if (!GameState)
	{
		WaveText->SetText(FText::FromString(TEXT("波次 -- / --")));
		return;
	}

	const int32 Total = TDWaveDefs::GetWaveCount();
	const FString WaveString = GameState->GetWaveState() == ETDWaveState::Victory
		? FString::Printf(TEXT("全部 %d 波完成"), Total)
		: FString::Printf(TEXT("波次 %d / %d"), GameState->GetCurrentWaveIndex(), Total);
	WaveText->SetText(FText::FromString(WaveString));
}

void UTDWidgetGameMain::RebuildCardItems()
{
	CardItems.Reset();

	if (UTDCardDeckComponent* CardDeck = BoundCardDeck.Get())
	{
		const TArray<FGameplayTag>& Hand = CardDeck->GetHand();
		for (int32 HandIndex = 0; HandIndex < Hand.Num(); ++HandIndex)
		{
			UTDCardEntryData* Item = NewObject<UTDCardEntryData>(this);
			Item->RefreshFromDeck(CardDeck, HandIndex);
			CardItems.Add(Item);
		}
	}

	if (CardList)
	{
		TArray<UObject*> ListItems;
		ListItems.Reserve(CardItems.Num());
		for (const TObjectPtr<UTDCardEntryData>& Item : CardItems)
		{
			ListItems.Add(Item);
		}
		CardList->SetListItems(ListItems);
	}
}

void UTDWidgetGameMain::RefreshCardItems()
{
	UTDCardDeckComponent* CardDeck = BoundCardDeck.Get();
	if (!CardDeck)
	{
		return;
	}

	for (int32 ItemIndex = 0; ItemIndex < CardItems.Num(); ++ItemIndex)
	{
		UTDCardEntryData* Item = CardItems[ItemIndex];
		if (!Item)
		{
			continue;
		}

		Item->RefreshFromDeck(CardDeck, ItemIndex);
		Item->OnDataChanged.Broadcast();
	}
}

/**********************************************************************/
/*                         Base Hit Feedback                          */
/**********************************************************************/

void UTDWidgetGameMain::UpdateBaseHealthFlash(float DeltaSeconds)
{
	if (!BaseHealthText || BaseHealthFlashTime <= 0.f)
	{
		return;
	}

	BaseHealthFlashTime = FMath::Max(0.f, BaseHealthFlashTime - DeltaSeconds);
	if (BaseHealthFlashTime <= 0.f)
	{
		BaseHealthFlashDamage = 0;
		BaseHealthText->SetColorAndOpacity(BaseHealthTextDefaultColor);
		BaseHealthText->SetRenderTranslation(BaseHealthTextDefaultTranslation);
		RefreshBaseHealth();
		return;
	}

	// 原色 → 红色（Alpha 从 1 衰减到 0），再叠一点水平抖动
	const float Alpha = BaseHealthFlashTime / BaseHealthFlashDuration;
	const FLinearColor FlashColor(1.f, 0.22f, 0.18f, 1.f);
	const FLinearColor Blended = FMath::Lerp(BaseHealthTextDefaultColor.GetSpecifiedColor(), FlashColor, Alpha);
	BaseHealthText->SetColorAndOpacity(FSlateColor(Blended));
	const float OffsetX = FMath::Sin(BaseHealthFlashTime * 70.f) * 4.f * Alpha;
	BaseHealthText->SetRenderTranslation(BaseHealthTextDefaultTranslation + FVector2D(OffsetX, 0.f));
}

/**********************************************************************/
/*                          Speed Indicator                           */
/**********************************************************************/

void UTDWidgetGameMain::UpdateSpeedText()
{
	// 引擎这两个状态没有委托可绑，只能在 Slate 每帧比对；值没变就什么都不做
	const UWorld* World = GetWorld();
	const AWorldSettings* WorldSettings = World ? World->GetWorldSettings() : nullptr;
	const bool bPaused = GeWorld::IsPaused(this);
	const float Speed = WorldSettings ? WorldSettings->TimeDilation : 1.f;
	if (bPaused == bCachedPaused && FMath::IsNearlyEqual(Speed, CachedSpeed))
	{
		return;
	}

	bCachedPaused = bPaused;
	CachedSpeed = Speed;
	RefreshSpeed();
}
