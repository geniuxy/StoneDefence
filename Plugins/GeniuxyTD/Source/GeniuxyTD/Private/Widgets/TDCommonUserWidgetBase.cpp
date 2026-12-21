#include "Widgets/TDCommonUserWidgetBase.h"

#include "Card/TDCardDeckComponent.h"
#include "Controllers/TDPlayerControllerBase.h"
#include "Engine/World.h"
#include "Frameworks/GameStates/TDGameStateBase.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"

/**********************************************************************/
/*                             Lifecycle                              */
/**********************************************************************/

void UTDCommonUserWidgetBase::NativeConstruct()
{
	Super::NativeConstruct();

	TryBindSharedSources();
}

void UTDCommonUserWidgetBase::NativeDestruct()
{
	UnbindSharedSources();

	Super::NativeDestruct();
}

void UTDCommonUserWidgetBase::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 只有还没绑齐时才逐帧补查：单机在 NativeConstruct 就齐了，联机客户端的 PlayerState / GameState 可能晚到
	if (!bSharedSourcesReady)
	{
		TryBindSharedSources();
	}
}

/**********************************************************************/
/*                            Data Binding                            */
/**********************************************************************/

void UTDCommonUserWidgetBase::TryBindSharedSources()
{
	ATDPlayerControllerBase* Controller = GetTDController();
	if (Controller != BoundController.Get())
	{
		ATDPlayerControllerBase* OldController = BoundController.Get();
		BoundController = Controller;
		OnControllerSourceChanged(OldController, Controller);
	}

	ATDPlayerStateBase* PlayerState = GetTDPlayerState();
	if (PlayerState != BoundPlayerState.Get())
	{
		ATDPlayerStateBase* OldPlayerState = BoundPlayerState.Get();
		BoundPlayerState = PlayerState;
		OnPlayerStateSourceChanged(OldPlayerState, PlayerState);
	}

	ATDGameStateBase* GameState = GetTDGameState();
	if (GameState != BoundGameState.Get())
	{
		ATDGameStateBase* OldGameState = BoundGameState.Get();
		BoundGameState = GameState;
		OnGameStateSourceChanged(OldGameState, GameState);
	}

	UTDCardDeckComponent* CardDeck = GetCardDeck();
	if (CardDeck != BoundCardDeck.Get())
	{
		UTDCardDeckComponent* OldCardDeck = BoundCardDeck.Get();
		BoundCardDeck = CardDeck;
		OnCardDeckSourceChanged(OldCardDeck, CardDeck);
	}

	bSharedSourcesReady = BoundController.IsValid() && BoundPlayerState.IsValid() && BoundGameState.IsValid() && BoundCardDeck.IsValid();
}

void UTDCommonUserWidgetBase::UnbindSharedSources()
{
	if (ATDPlayerControllerBase* OldController = BoundController.Get())
	{
		BoundController.Reset();
		OnControllerSourceChanged(OldController, nullptr);
	}

	if (ATDPlayerStateBase* OldPlayerState = BoundPlayerState.Get())
	{
		BoundPlayerState.Reset();
		OnPlayerStateSourceChanged(OldPlayerState, nullptr);
	}

	if (ATDGameStateBase* OldGameState = BoundGameState.Get())
	{
		BoundGameState.Reset();
		OnGameStateSourceChanged(OldGameState, nullptr);
	}

	if (UTDCardDeckComponent* OldCardDeck = BoundCardDeck.Get())
	{
		BoundCardDeck.Reset();
		OnCardDeckSourceChanged(OldCardDeck, nullptr);
	}

	bSharedSourcesReady = false;
}

/**********************************************************************/
/*                               Lookup                               */
/**********************************************************************/

ATDPlayerControllerBase* UTDCommonUserWidgetBase::GetTDController() const
{
	return Cast<ATDPlayerControllerBase>(GetOwningPlayer());
}

ATDPlayerStateBase* UTDCommonUserWidgetBase::GetTDPlayerState() const
{
	const ATDPlayerControllerBase* Controller = GetTDController();
	return Controller ? Controller->GetPlayerState<ATDPlayerStateBase>() : nullptr;
}

ATDGameStateBase* UTDCommonUserWidgetBase::GetTDGameState() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetGameState<ATDGameStateBase>() : nullptr;
}

UTDCardDeckComponent* UTDCommonUserWidgetBase::GetCardDeck() const
{
	const ATDPlayerControllerBase* Controller = GetTDController();
	return Controller ? Controller->GetCardDeck() : nullptr;
}
