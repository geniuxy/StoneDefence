// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/Projectile/TDProjectileBase.h"

#include "Tags/TDTags.h"
#include "Utils/GeDebugHelper.h"
#include "Utils/TDTagHelper.h"

ATDProjectileBase::ATDProjectileBase()
{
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

bool ATDProjectileBase::CanHit(const AActor* Other) const
{
	if (!Super::CanHit(Other))
	{
		return false;
	}

	// 只打敌人：塔的子弹不该误伤自己人（塔本身也没挂这个 tag）
	if (!TDTagHelper::HasTag(Other, TDTags::TD_Enemy))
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

bool ATDProjectileBase::ShouldStopOnHit(const AActor* Other) const
{
	// 没目标（直线弹）撞到谁算谁；有目标时打到目标才停，路上的其他敌人继续穿过去
	return !Target.IsValid() || Other == Target.Get();
}

void ATDProjectileBase::UpdateDirection(float DeltaSeconds)
{
	if (!Target.IsValid())
	{
		return;
	}

	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	if (!ToTarget.IsNearlyZero())
	{
		MoveDir = ToTarget.GetSafeNormal();
	}
}

void ATDProjectileBase::HandleHit(AActor* HitActor)
{
	// 伤害/减速都在 spec 里，父类负责把 spec 打到对方 ASC 上
	Super::HandleHit(HitActor);

	Debug::Print(
		FString::Printf(TEXT("[TD.Projectile] %s 命中 %s"), *GetName(), *GetNameSafe(HitActor)),
		TEXT("TD.Projectile.Hit"), 2.f, FColor::Green);
}
