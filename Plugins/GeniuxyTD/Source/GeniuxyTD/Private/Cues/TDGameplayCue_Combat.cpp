#include "Cues/TDGameplayCue_Combat.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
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

	if (!Effect)
	{
		return Super::OnExecute_Implementation(MyTarget, Parameters);
	}

	// Location 的默认值是 0，当作「没给」，退回目标身上
	const FVector BaseLocation = Parameters.Location.IsNearlyZero()
		? (IsValid(MyTarget) ? MyTarget->GetActorLocation() : FVector::ZeroVector)
		: FVector(Parameters.Location);
	const FVector Location = BaseLocation + LocationOffset;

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

	// 测试阶段：播粒子同时保留基类的调试球，范围和命中点一眼看清（正式上线前删掉这一句即可）
	Super::OnExecute_Implementation(MyTarget, Parameters);
	return true;
}

UTDGameplayCue_Shoot::UTDGameplayCue_Shoot()
{
	// 炮口：Minion 通用枪口焰，朝出膛方向
	Color = FColor(255, 180, 0);
	Radius = 18.f;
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
	Color = FColor::White;
	Radius = 50.f;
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
	Color = FColor(255, 120, 40);
	Radius = 250.f;
	Duration = 0.4f;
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
	Color = FColor(255, 120, 40);
	Radius = 250.f;
	Duration = 0.4f;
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
	Color = FColor::Silver;
	Radius = 40.f;
	LocationOffset = FVector(0.f, 0.f, 60.f);

	static ConstructorHelpers::FObjectFinder<UParticleSystem> EffectFinder(
		TEXT("/Game/ParagonMinions/FX/Particles/SharedGameplay/States/Death/FX/P_Death_Default.P_Death_Default"));
	if (EffectFinder.Succeeded())
	{
		Effect = EffectFinder.Object;
	}
}
