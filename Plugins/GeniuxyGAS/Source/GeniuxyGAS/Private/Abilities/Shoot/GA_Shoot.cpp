// Fill out your copyright notice in the Description page of Project Settings.


#include "Abilities/Shoot/GA_Shoot.h"

#include "Actors/GeProjectileBase.h"
#include "Effects/Cooldown/GE_Cooldown_Base.h"
#include "Effects/Damage/GE_Damage.h"
#include "Engine/World.h"
#include "Interfaces/GeProjectileSource.h"
#include "Tags/AbilityTags.h"
#include "Tags/EventTags.h"
#include "Types/GeAbilityDef.h"
#include "Utils/GeDebugHelper.h"

UGA_Shoot::UGA_Shoot()
{
	// 只在服务器跑。塔这种没有 PlayerController 的宿主，ActorInfo 不算「本地控制」，
	// 而引擎默认的 LocalPredicted 要求 IsLocallyControlled()，结果事件触发会被静默拒掉（0 个触发）
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

	// 能力身份 = GA 配置表的行键（表里只有冷却 / 消耗这类数值）
	AbilityDefTag = AbilityTags::Ge_Ability_Shoot;

	// 事件触发由基类按这个属性接线（PostInitProperties / PostLoad），子类改属性即可覆盖
	TriggerEventTag = EventTags::Ge_Event_Shoot;

	// 父类只认 Common 的通用子弹：具体玩法（例如塔）在自己的子类里换成自己的子弹类
	ProjectileClass = AGeProjectileBase::StaticClass();

	ProjectileHitEffect = UGE_Damage::StaticClass();
	// 冷却 GE 所有能力共用：标签和时长这次激活时由 GA 配置表塞进去（见 UGeGameplayAbilityBase::ApplyCooldown）
	CooldownGameplayEffectClass = UGE_Cooldown_Base::StaticClass();
}

void UGA_Shoot::OnActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	// 事件里的 Target 是 const（引擎不让接收方改目标），投射物只读它，这里脱一次 const
	AActor* Target = TriggerEventData ? const_cast<AActor*>(TriggerEventData->Target.Get()) : nullptr;
	if (!IsValid(Target))
	{
		K2_EndAbility();
		return;
	}

	// 投射物只在服务器生成：客户端本地生成的东西别人看不见，伤害也不算数
	// 设了 NetExecutionPolicy = ServerOnly 之后它恒为真
	if (!HasAuthorityOrPredictionKey(ActorInfo, &ActivationInfo))
	{
		K2_EndAbility();
		return;
	}

	// 冷却 / 消耗在这里落地：ApplyCooldown 的时长读属主属性集的 AttackInterval
	if (!K2_CommitAbility())
	{
		K2_EndAbility();
		return;
	}

	AActor* Shooter = GetAvatarActorFromActorInfo();
	if (!Shooter)
	{
		K2_EndAbility();
		return;
	}

	// 子弹类只认这个类上的配置：没填就打不出东西。
	// TD 的子弹是 TD 那层的类，GAS 这边不认识，所以 TD 要么在 TD 侧写 C++ 子类，要么用蓝图子类填
	if (!ProjectileClass)
	{
		Debug::Print(
			FString::Printf(TEXT("[GA_Shoot] %s 没配 ProjectileClass，这一发打不出去"), *GetNameSafe(GetClass())),
			TEXT("GA.NoProjectileClass"),
			6.f,
			FColor::Orange);
		K2_EndAbility();
		return;
	}

	const TSubclassOf<AGeProjectileBase> EffectiveProjectileClass = ProjectileClass;

	// spec 必须由**射手自己的 ASC** 造，UMMC_Damage 才抓得到它的 AttackDamage
	FGameplayEffectSpecHandle HitEffect = MakeOutgoingGameplayEffectSpec(ProjectileHitEffect, GetAbilityLevel());
	if (!HitEffect.IsValid())
	{
		K2_EndAbility();
		return;
	}

	FVector SpawnLocation = Shooter->GetActorLocation();
	if (const IGeProjectileSource* Muzzle = Cast<IGeProjectileSource>(Shooter))
	{
		SpawnLocation = Muzzle->GetProjectileSpawnLocation();
	}

	FGeProjectileParams ProjectileParams;
	ProjectileParams.Causer = Shooter;
	ProjectileParams.Target = Target;
	ProjectileParams.HitEffect = HitEffect;
	ProjectileParams.Speed = ShootProjectileSpeed;
	ProjectileParams.Direction = (Target->GetActorLocation() - SpawnLocation).GetSafeNormal();
	if (ProjectileParams.Direction.IsNearlyZero())
	{
		ProjectileParams.Direction = Shooter->GetActorForwardVector();
	}

	const FTransform SpawnTransform(FRotator::ZeroRotator, SpawnLocation);
	AGeProjectileBase* Projectile = GetWorld()->SpawnActorDeferred<AGeProjectileBase>(
		EffectiveProjectileClass, SpawnTransform, Shooter, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

	if (Projectile)
	{
		// 出膛参数都在 FinishSpawning 之前塞：第一次复制就带着方向，客户端不会从原点起飞
		Projectile->InitProjectile(ProjectileParams);
		Projectile->FinishSpawning(SpawnTransform);
	}

	K2_EndAbility();
}
