#include "Cues/TDGameplayCue_Combat.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** 调试：粒子全局再乘一档（控制台改 TD.CueVfxScale 立刻生效，不用重启就能调特效大小） */
	float GCueVfxScale = 1.f;
	FAutoConsoleVariableRef CVarCueVfxScale(
		TEXT("TD.CueVfxScale"), GCueVfxScale, TEXT("战斗特效粒子的全局缩放倍率（1 = 原样）"), ECVF_Cheat);
}

bool UTDGameplayCue_ParticleBase::OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const
{
	const UWorld* World = IsValid(MyTarget) ? MyTarget->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}

	// Location 的默认值是 0，当作「没给」，退回目标身上；粒子和声音共用这个落点
	const FVector BaseLocation = Parameters.Location.IsNearlyZero()
		? (IsValid(MyTarget) ? MyTarget->GetActorLocation() : FVector::ZeroVector)
		: FVector(Parameters.Location);
	const FVector Location = BaseLocation + LocationOffset;

	if (SoundId != ETDSound::None)
	{
		TDSound::PlayAtLocation(World, SoundId, Location, SoundVolume, SoundPitch);
	}

	if (!Effect)
	{
		return Super::OnExecute_Implementation(MyTarget, Parameters);
	}

	FRotator Rotation = FRotator::ZeroRotator;
	if (bFaceNormal && !Parameters.Normal.IsNearlyZero())
	{
		Rotation = Parameters.Normal.Rotation();
		if (bFaceOppositeNormal)
		{
			// 面向 Normal 反方向（水平翻 180°）：给喷射方向与本地 +X 相反的资产用
			Rotation.Yaw += 180.f;
		}
	}

	float Scale = EffectScale * GCueVfxScale;
	if (bScaleFromMagnitude && Parameters.RawMagnitude > 0.f && MagnitudeScaleRadius > KINDA_SMALL_NUMBER)
	{
		Scale *= Parameters.RawMagnitude / MagnitudeScaleRadius;
	}

	// 粒子自己播完自动销毁，不用挂 Actor
	UGameplayStatics::SpawnEmitterAtLocation(World, Effect, Location, Rotation, FVector(Scale), true);

	// 调试球：默认不画，控制台 Ge.CueDebugDraw 1 时由基类画（看范围和命中点）
	Super::OnExecute_Implementation(MyTarget, Parameters);
	return true;
}

UTDGameplayCue_Shoot::UTDGameplayCue_Shoot()
{
	// 炮口：Minion 通用枪口焰，朝出膛方向
	SoundId = ETDSound::Shoot;
	SoundVolume = 0.8f;
	bFaceNormal = true;

	static ConstructorHelpers::FObjectFinder<UParticleSystem> EffectFinder(
		TEXT("/Game/ParagonMinions/FX/Particles/Minions/Shared/P_MinionMuzzle.P_MinionMuzzle"));
	if (EffectFinder.Succeeded())
	{
		Effect = EffectFinder.Object;
	}
}

UTDGameplayCue_Impact::UTDGameplayCue_Impact()
{
	// 命中：Minion 通用受击火花
	SoundId = ETDSound::Hit;
	SoundVolume = 0.9f;
	EffectScale = 1.5f;
	bFaceNormal = true;

	static ConstructorHelpers::FObjectFinder<UParticleSystem> EffectFinder(
		TEXT("/Game/ParagonMinions/FX/Particles/Minions/Shared/P_Minion_Melee_Impact.P_Minion_Melee_Impact"));
	if (EffectFinder.Succeeded())
	{
		Effect = EffectFinder.Object;
	}
}

UTDGameplayCue_Splash::UTDGameplayCue_Splash()
{
	// 溅射：Dragon 火球落地爆裂（按 RawMagnitude 等比缩放：250cm = 1 倍）
	// 复用命中音，压一点音高当"大一点的一下"
	SoundId = ETDSound::Hit;
	SoundPitch = 0.85f;
	EffectScale = 2.f;
	bScaleFromMagnitude = true;
	bRadiusFromMagnitude = true;

	static ConstructorHelpers::FObjectFinder<UParticleSystem> EffectFinder(
		TEXT("/Game/ParagonMinions/FX/Particles/Minions/Dragon/FX/P_Dragon_Fireball_WorldImpact.P_Dragon_Fireball_WorldImpact"));
	if (EffectFinder.Succeeded())
	{
		Effect = EffectFinder.Object;
	}
}

UTDGameplayCue_Explode::UTDGameplayCue_Explode()
{
	// 自爆：橙色爆裂（GPU Sprite，吃组件缩放）；半径按 RawMagnitude 缩放（传 250 = 1 倍）；朝 cue 的 Normal（敌人身后）喷
	// 注：P_Death_Dir_Blast 的喷射方向和本地 +X 相反，所以调用方传的是 -GetActorForwardVector()
	SoundId = ETDSound::Death;
	SoundVolume = 1.1f;
	SoundPitch = 0.8f;
	EffectScale = 1.f;
	bScaleFromMagnitude = true;
	bRadiusFromMagnitude = true;
	bFaceNormal = true;
	bFaceOppositeNormal = true;

	static ConstructorHelpers::FObjectFinder<UParticleSystem> EffectFinder(
		TEXT("/Game/ParagonMinions/FX/Particles/SharedGameplay/States/Death/FX/P_Death_Dir_Blast.P_Death_Dir_Blast"));
	if (EffectFinder.Succeeded())
	{
		Effect = EffectFinder.Object;
	}
}

UTDGameplayCue_Death::UTDGameplayCue_Death()
{
	// 死亡：通用死亡烟团，放到胸口高度
	SoundId = ETDSound::Death;
	SoundVolume = 0.9f;
	LocationOffset = FVector(0.f, 0.f, 60.f);

	static ConstructorHelpers::FObjectFinder<UParticleSystem> EffectFinder(
		TEXT("/Game/ParagonMinions/FX/Particles/SharedGameplay/States/Death/FX/P_Death_Default.P_Death_Default"));
	if (EffectFinder.Succeeded())
	{
		Effect = EffectFinder.Object;
	}
}
