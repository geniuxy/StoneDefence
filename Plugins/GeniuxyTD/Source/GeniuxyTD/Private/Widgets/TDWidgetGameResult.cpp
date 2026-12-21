#include "Widgets/TDWidgetGameResult.h"

#include "Components/TextBlock.h"
#include "Controllers/TDPlayerControllerBase.h"
#include "Frameworks/GameStates/TDGameStateBase.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "Types/TDWaveDef.h"
#include "Widgets/Components/Button/GeCommonButtonBase.h"
#include "Widgets/Components/Button/GeCommonButtonImage.h"

/**********************************************************************/
/*                             Lifecycle                              */
/**********************************************************************/

void UTDWidgetGameResult::NativeConstruct()
{
	Super::NativeConstruct();

	if (RestartButton)
	{
		RestartButton->OnClicked().AddUObject(this, &ThisClass::HandleRestartClicked);
	}

	RefreshPanel();
}

void UTDWidgetGameResult::NativeDestruct()
{
	if (RestartButton)
	{
		RestartButton->OnClicked().RemoveAll(this);
	}

	Super::NativeDestruct();
}

/**********************************************************************/
/*                            Data Binding                            */
/**********************************************************************/

void UTDWidgetGameResult::OnGameStateSourceChanged(ATDGameStateBase* OldState, ATDGameStateBase* NewState)
{
	if (OldState)
	{
		OldState->OnGameResultChanged.RemoveAll(this);
	}

	if (!NewState)
	{
		return;
	}

	NewState->OnGameResultChanged.AddUObject(this, &ThisClass::HandleGameResultChanged);
	RefreshPanel();
}

void UTDWidgetGameResult::HandleGameResultChanged()
{
	RefreshPanel();
}

void UTDWidgetGameResult::HandleRestartClicked()
{
	if (ATDPlayerControllerBase* Controller = GetTDController())
	{
		Controller->RequestRestart();
	}
}

/**********************************************************************/
/*                              Refresh                               */
/**********************************************************************/

void UTDWidgetGameResult::RefreshPanel()
{
	const ATDGameStateBase* TDGameState = BoundGameState.Get();
	if (!TDGameState || !TDGameState->IsGameEnded())
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	SetVisibility(ESlateVisibility::Visible);

	const bool bVictory = TDGameState->GetGameResult() == ETDGameResult::Victory;
	if (TitleText)
	{
		TitleText->SetText(FText::FromString(bVictory ? TEXT("胜利") : TEXT("失败")));
		TitleText->SetColorAndOpacity(FSlateColor(bVictory ? FLinearColor(0.45f, 1.f, 0.55f) : FLinearColor(1.f, 0.35f, 0.3f)));
	}

	if (StatsText)
	{
		const ATDPlayerStateBase* PlayerState = GetTDPlayerState();
		const int32 Gold = PlayerState ? PlayerState->GetGold() : 0;
		StatsText->SetText(FText::FromString(FString::Printf(
			TEXT("到达波次   %d / %d\n剩余基地血 %d / %d\n剩余金币   %d"),
			TDGameState->GetCurrentWaveIndex(), TDWaveDefs::GetWaveCount(),
			TDGameState->GetBaseHealth(), TDGameState->GetMaxBaseHealth(),
			Gold)));
	}
}
