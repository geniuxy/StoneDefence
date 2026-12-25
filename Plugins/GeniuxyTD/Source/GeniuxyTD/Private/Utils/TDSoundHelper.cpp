#include "Utils/TDSoundHelper.h"

#include "DeveloperSettings/TDGameSettings.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Utils/GeDebugHelper.h"

namespace
{
	USoundBase* ResolveSound(ETDSound Sound)
	{
		const UTDGameSettings* Settings = GetDefault<UTDGameSettings>();
		switch (Sound)
		{
		case ETDSound::Place: return Settings->PlaceSound;
		case ETDSound::Shoot: return Settings->ShootSound;
		case ETDSound::Hit: return Settings->HitSound;
		case ETDSound::Death: return Settings->DeathSound;
		case ETDSound::WaveStart: return Settings->WaveStartSound;
		default: return nullptr;
		}
	}

	void PlayInternal(
		const UObject* WorldContext, ETDSound Sound, const FVector* Location,
		float VolumeMultiplier, float PitchMultiplier)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		if (!World || World->GetNetMode() == NM_DedicatedServer)
		{
			return;
		}

		USoundBase* SoundAsset = ResolveSound(Sound);
		if (!SoundAsset)
		{
			// 缺配置只报一次，不然每次开火都刷屏
			static TSet<ETDSound> WarnedMissing;
			if (!WarnedMissing.Contains(Sound))
			{
				WarnedMissing.Add(Sound);
				Debug::Print(TEXT("[Sound] TD Game 设置里没配音效资产（或资产丢了）"), TEXT("TD.Sound.Missing"), 6.f, FColor::Orange);
			}
			return;
		}

		const float FinalPitch = PitchMultiplier * FMath::FRandRange(0.96f, 1.04f);
		if (Location)
		{
			UGameplayStatics::PlaySoundAtLocation(WorldContext, SoundAsset, *Location, VolumeMultiplier, FinalPitch);
		}
		else
		{
			UGameplayStatics::PlaySound2D(WorldContext, SoundAsset, VolumeMultiplier, FinalPitch);
		}
	}
}

void TDSound::Play2D(
	const UObject* WorldContext, ETDSound Sound, float VolumeMultiplier, float PitchMultiplier)
{
	PlayInternal(WorldContext, Sound, nullptr, VolumeMultiplier, PitchMultiplier);
}

void TDSound::PlayAtLocation(
	const UObject* WorldContext, ETDSound Sound, const FVector& Location,
	float VolumeMultiplier, float PitchMultiplier)
{
	PlayInternal(WorldContext, Sound, &Location, VolumeMultiplier, PitchMultiplier);
}
