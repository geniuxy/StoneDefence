#include "DeveloperSettings/TDGameSettings.h"

#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

UTDGameSettings::UTDGameSettings()
{
	// 五个占位音效硬引用到 CDO：打包会跟着进包；换音效同名覆盖资产，或改这里的路径
	static ConstructorHelpers::FObjectFinder<USoundBase> PlaceFinder(
		TEXT("/Game/_Blueprints/Audio/TD/SW_TD_Place.SW_TD_Place"));
	if (PlaceFinder.Succeeded())
	{
		PlaceSound = PlaceFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> ShootFinder(
		TEXT("/Game/_Blueprints/Audio/TD/SW_TD_Shoot.SW_TD_Shoot"));
	if (ShootFinder.Succeeded())
	{
		ShootSound = ShootFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> HitFinder(
		TEXT("/Game/_Blueprints/Audio/TD/SW_TD_Hit.SW_TD_Hit"));
	if (HitFinder.Succeeded())
	{
		HitSound = HitFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> DeathFinder(
		TEXT("/Game/_Blueprints/Audio/TD/SW_TD_Death.SW_TD_Death"));
	if (DeathFinder.Succeeded())
	{
		DeathSound = DeathFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> WaveStartFinder(
		TEXT("/Game/_Blueprints/Audio/TD/SW_TD_WaveStart.SW_TD_WaveStart"));
	if (WaveStartFinder.Succeeded())
	{
		WaveStartSound = WaveStartFinder.Object;
	}
}
