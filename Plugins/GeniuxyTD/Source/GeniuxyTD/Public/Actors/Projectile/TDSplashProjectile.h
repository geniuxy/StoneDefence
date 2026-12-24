// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/Projectile/TDProjectileBase.h"
#include "TDSplashProjectile.generated.h"

/**
 * 溅射弹：命中主目标后，把**同一份**伤害 spec 再盖给命中点周围一圈敌人。
 *
 * 复用一份 spec 是安全的：GAS 应用时会为目标各拷一份 spec 并重新抓目标属性
 * （护甲按各自的目标算），不用每个目标各造一份。
 */
UCLASS()
class GENIUXYTD_API ATDSplashProjectile : public ATDProjectileBase
{
	GENERATED_BODY()

public:
	ATDSplashProjectile();

protected:
	/** 主目标照基类打；然后以命中点为球心扫一圈敌人 */
	virtual void HandleHit(AActor* HitActor) override;

	/** 命中表现换成溅射冲击波 */
	virtual FGameplayTag GetImpactCueTag() const override;

	/** 冲击波按溅射半径缩放 */
	virtual float GetImpactCueMagnitude() const override;

	/**********************************************************************/
	/*                               Tuning                               */
	/**********************************************************************/
protected:
	/** 溅射半径（cm）：以命中点为中心的一个球 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Splash", meta = (ClampMin = "0.0"))
	float SplashRadius = 250.f;
};
