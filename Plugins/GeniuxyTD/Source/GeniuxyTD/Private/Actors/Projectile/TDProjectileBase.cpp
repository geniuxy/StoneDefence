// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/Projectile/TDProjectileBase.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "Comps/GeAbilitySystemComponent.h"
#include "Tags/TDTags.h"
#include "Utils/GeGameplayCueHelper.h"
#include "Utils/GeTagHelper.h"

ATDProjectileBase::ATDProjectileBase()
{
}

void ATDProjectileBase::BeginPlay()
{
	Super::BeginPlay();

	// 炮口闪光：子弹出生点就是炮口，两端各自播一次（表现不走复制，谁算谁画）
	GeGameplayCue::ExecuteLocal(this, TDTags::TD_Cue_Shoot,
		GeGameplayCue::MakeParams(GetCauser(), GetActorLocation(), 0.f, MoveDir));
}

void ATDProjectileBase::InitProjectile(const FGeProjectileParams& Params)
{
	Super::InitProjectile(Params);

	Target = Params.Target;

	// 有目标就把出膛方向对准它，免得「先按射手前方飞一帧再掉头」
	if (Target.IsValid())
	{
		UpdateDirection(0.f);
	}
}

void ATDProjectileBase::HandleHit(AActor* HitActor)
{
	Super::HandleHit(HitActor);

	PlayImpactCue(HitActor);
}

bool ATDProjectileBase::CanHit(const AActor* Other) const
{
	if (!IsDamageableEnemy(Other))
	{
		return false;
	}

	// 锁定了目标、又不开「途中也打」的，就只认那一个目标
	if (Target.IsValid() && Other != Target.Get() && !bHitOthersOnTheWay)
	{
		return false;
	}

	return true;
}

bool ATDProjectileBase::IsDamageableEnemy(const AActor* Other) const
{
	if (!AGeProjectileBase::CanHit(Other))
	{
		return false;
	}

	// 只打敌人：塔的子弹不该误伤自己人（塔本身也没挂这个 tag）
	return GeTagHelper::HasTag(Other, TDTags::TD_Enemy);
}

bool ATDProjectileBase::ShouldStopOnHit(const AActor* Other) const
{
	// 没目标（直线弹）撞到谁算谁；有目标时打到目标才停，路上的其他敌人继续穿过去
	return !Target.IsValid() || Other == Target.Get();
}

void ATDProjectileBase::UpdateDirection(float DeltaSeconds)
{
	// 目标死了（尸体还留着）/ 没了就放弃追踪并清掉锁定，转成直线弹：
	// 尸体打不了（CanHit 挡 Dead），还追着它就会一直绕着尸体掉头，直到 MaxLifeSeconds 才消失
	if (!IsDamageableEnemy(Target.Get()))
	{
		Target = nullptr;
		return;
	}

	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	if (!ToTarget.IsNearlyZero())
	{
		MoveDir = ToTarget.GetSafeNormal();
	}
}

/**********************************************************************/
/*                             Presentation                           */
/**********************************************************************/

float ATDProjectileBase::GetImpactCueMagnitude() const
{
	return 0.f;
}

FGameplayTag ATDProjectileBase::GetImpactCueTag() const
{
	return TDTags::TD_Cue_Impact;
}

void ATDProjectileBase::PlayImpactCue(AActor* HitActor)
{
	const FVector Where = IsValid(HitActor) ? HitActor->GetActorLocation() : GetActorLocation();
	const float Magnitude = GetImpactCueMagnitude();
	const FGameplayTag CueTag = GetImpactCueTag();

	// 命中只在服务器判定，所以要借目标（敌人）的 ASC 广播一次，客户端才看得到这一下
	UGeAbilitySystemComponent* TargetASC = IsValid(HitActor)
		? Cast<UGeAbilitySystemComponent>(UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitActor))
		: nullptr;

	if (TargetASC)
	{
		TargetASC->NetMulticast_PlayLocalCue(CueTag, Where, Magnitude, -MoveDir);
		return;
	}

	// 没有 ASC 的目标（调试假人）就只在本机播，别为了表现给谁多挂一套 ASC
	GeGameplayCue::ExecuteLocal(IsValid(HitActor) ? HitActor : this, CueTag,
		GeGameplayCue::MakeParams(GetCauser(), Where, Magnitude, -MoveDir));
}
