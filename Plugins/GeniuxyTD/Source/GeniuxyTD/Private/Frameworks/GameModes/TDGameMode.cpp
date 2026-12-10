#include "Frameworks/GameModes/TDGameMode.h"

#include "Camera/TDCameraPawn.h"
#include "Controllers/TDPlayerControllerBase.h"
#include "Frameworks/GameStates/TDGameStateBase.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Utils/GeDebugHelper.h"

ATDGameMode::ATDGameMode()
{
	PlayerControllerClass = ATDPlayerControllerBase::StaticClass();
	PlayerStateClass = ATDPlayerStateBase::StaticClass();
	GameStateClass = ATDGameStateBase::StaticClass();
	DefaultPawnClass = ATDCameraPawn::StaticClass();
}

void ATDGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (ATDGameStateBase* TDGameState = GetGameState<ATDGameStateBase>())
	{
		TDGameState->OnBaseHealthChanged.AddUObject(this, &ThisClass::HandleBaseHealthChanged);
	}
}

/**********************************************************************/
/*                            Base Health                             */
/**********************************************************************/

void ATDGameMode::HandleBaseHealthChanged(int32 NewBaseHealth)
{
	if (bGameOver || NewBaseHealth > 0)
	{
		return;
	}

	// 今天只到「判负 + 停手」，结算面板和重开是 12.21 的活
	bGameOver = true;
	Debug::Print(TEXT("[Game] 基地被摧毁，本局结束"), TEXT("TD.GameOver"), 8.f, FColor::Red);
}
