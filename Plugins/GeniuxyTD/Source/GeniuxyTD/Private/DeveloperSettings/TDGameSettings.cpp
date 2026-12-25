#include "DeveloperSettings/TDGameSettings.h"

#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

UTDGameSettings::UTDGameSettings()
{
	// 五个占位音效硬引用到 CDO：打包会跟着进包；换音效同名覆盖资产，或改这里的路径
	auto LoadSound = [](const TCHAR* Path) -> USoundBase*
	{
		ConstructorHelpers::FObjectFinder<USoundBase> Finder(Path);
		return Finder.Succeeded() ? Finder.Object : nullptr;
	};

	PlaceSound = LoadSound(TEXT("/Game/_Blueprints/Audio/TD/SW_TD_Place.SW_TD_Place"));
	ShootSound = LoadSound(TEXT("/Game/_Blueprints/Audio/TD/SW_TD_Shoot.SW_TD_Shoot"));
	HitSound = LoadSound(TEXT("/Game/_Blueprints/Audio/TD/SW_TD_Hit.SW_TD_Hit"));
	DeathSound = LoadSound(TEXT("/Game/_Blueprints/Audio/TD/SW_TD_Death.SW_TD_Death"));
	WaveStartSound = LoadSound(TEXT("/Game/_Blueprints/Audio/TD/SW_TD_WaveStart.SW_TD_WaveStart"));
}
