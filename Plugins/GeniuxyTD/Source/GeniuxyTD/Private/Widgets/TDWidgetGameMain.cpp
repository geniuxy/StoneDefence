#include "Widgets/TDWidgetGameMain.h"

#include "Blueprint/WidgetTree.h"
#include "Card/TDCardDeckComponent.h"
#include "CommonTextBlock.h"
#include "Controllers/TDPlayerControllerBase.h"
#include "Engine/World.h"
#include "Frameworks/GameStates/TDGameStateBase.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "Types/TDWaveDef.h"
#include "Widgets/TDWidgetCardEntry.h"
#include "Widgets/TDWidgetCardList.h"

/**********************************************************************/
/*                             Lifecycle                              */
/**********************************************************************/

void UTDWidgetGameMain::NativeOnInitialized()
{
	Super::NativeOnInitialized();
}

void UTDWidgetGameMain::NativePreConstruct()
{
	Super::NativePreConstruct();

	CardList->SetScrollbarVisibility(ESlateVisibility::Collapsed);
}

void UTDWidgetGameMain::NativeConstruct()
{
	Super::NativeConstruct();

	TryBindSources();
}

void UTDWidgetGameMain::NativeDestruct()
{
	UnbindSources();
	Super::NativeDestruct();
}

void UTDWidgetGameMain::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 只有还没绑齐时才逐帧补查：单机在 NativeConstruct 就齐了，联机客户端的 PlayerState / GameState 可能晚到
	if (!bSourcesReady)
	{
		TryBindSources();
	}
}

/**********************************************************************/
/*                            Data Binding                            */
/**********************************************************************/

void UTDWidgetGameMain::TryBindSources()
{
	ATDPlayerStateBase* PlayerState = GetTDPlayerState();
	if (PlayerState != BoundPlayerState.Get())
	{
		if (BoundPlayerState.IsValid())
		{
			BoundPlayerState->OnGoldChanged.RemoveAll(this);
		}

		BoundPlayerState = PlayerState;
		if (PlayerState)
		{
			PlayerState->OnGoldChanged.AddUObject(this, &ThisClass::HandleGoldChanged);
			RefreshGold();
			// 卡牌快照里的可买状态是 RefreshFromDeck 当时算的：PlayerState 晚到 / 初始金币没广播过来时得重算一次
			RefreshCardItems();
		}
	}

	ATDGameStateBase* GameState = GetTDGameState();
	if (GameState != BoundGameState.Get())
	{
		if (BoundGameState.IsValid())
		{
			BoundGameState->OnBaseHealthChanged.RemoveAll(this);
			BoundGameState->OnWaveMirrorChanged.RemoveAll(this);
		}

		BoundGameState = GameState;
		if (GameState)
		{
			GameState->OnBaseHealthChanged.AddUObject(this, &ThisClass::HandleBaseHealthChanged);
			GameState->OnWaveMirrorChanged.AddUObject(this, &ThisClass::HandleWaveMirrorChanged);
			RefreshBaseHealth();
			RefreshWave();
		}
	}

	UTDCardDeckComponent* CardDeck = GetCardDeck();
	if (CardDeck != BoundCardDeck.Get())
	{
		if (BoundCardDeck.IsValid())
		{
			BoundCardDeck->OnDeckChanged.RemoveAll(this);
		}

		BoundCardDeck = CardDeck;
		if (CardDeck)
		{
			CardDeck->OnDeckChanged.AddUObject(this, &ThisClass::HandleDeckChanged);
		}

		// 手牌跟着卡组走：换了就重建整栏，顺带按当前金币刷一遍能不能用
		RebuildCardItems();
	}

	bSourcesReady = BoundPlayerState.IsValid() && BoundGameState.IsValid() && BoundCardDeck.IsValid();
}

void UTDWidgetGameMain::UnbindSources()
{
	if (BoundPlayerState.IsValid())
	{
		BoundPlayerState->OnGoldChanged.RemoveAll(this);
	}

	if (BoundGameState.IsValid())
	{
		BoundGameState->OnBaseHealthChanged.RemoveAll(this);
		BoundGameState->OnWaveMirrorChanged.RemoveAll(this);
	}

	if (BoundCardDeck.IsValid())
	{
		BoundCardDeck->OnDeckChanged.RemoveAll(this);
	}

	BoundPlayerState.Reset();
	BoundGameState.Reset();
	BoundCardDeck.Reset();
	bSourcesReady = false;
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
	BaseHealthText->SetText(GameState
		? FText::FromString(FString::Printf(TEXT("基地 %d / %d"), GameState->GetBaseHealth(), GameState->GetMaxBaseHealth()))
		: FText::FromString(TEXT("基地 -- / --")));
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
/*                               Lookup                               */
/**********************************************************************/

ATDPlayerControllerBase* UTDWidgetGameMain::GetTDController() const
{
	return Cast<ATDPlayerControllerBase>(GetOwningPlayer());
}

ATDPlayerStateBase* UTDWidgetGameMain::GetTDPlayerState() const
{
	const ATDPlayerControllerBase* Controller = GetTDController();
	return Controller ? Controller->GetPlayerState<ATDPlayerStateBase>() : nullptr;
}

ATDGameStateBase* UTDWidgetGameMain::GetTDGameState() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetGameState<ATDGameStateBase>() : nullptr;
}

UTDCardDeckComponent* UTDWidgetGameMain::GetCardDeck() const
{
	const ATDPlayerControllerBase* Controller = GetTDController();
	return Controller ? Controller->GetCardDeck() : nullptr;
}
