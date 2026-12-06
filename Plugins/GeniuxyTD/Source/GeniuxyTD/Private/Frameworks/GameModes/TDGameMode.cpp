#include "Frameworks/GameModes/TDGameMode.h"

#include "Camera/TDCameraPawn.h"
#include "Controllers/TDPlayerControllerBase.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"

ATDGameMode::ATDGameMode()
{
	PlayerControllerClass = ATDPlayerControllerBase::StaticClass();
	PlayerStateClass = ATDPlayerStateBase::StaticClass();
	DefaultPawnClass = ATDCameraPawn::StaticClass();
}
