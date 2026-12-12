// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Core/GeGameplayAbilityBase.h"
#include "GA_Shoot.generated.h"

class AGeProjectileBase;
class UGameplayEffect;

/**
 * 射击：从射手的出膛点打出一发追踪投射物，命中时把出膛时造好的 GE spec 打到目标身上。
 *
 * **一个 GA 对应一种子弹**：触发事件、子弹类、命中 GE 都写在这个类上（`EditDefaultsOnly`），
 * 要改就 C++ 继承重写或做蓝图子类；表（`FGeAbilityDef`）里只有冷却 / 消耗这类数值。
 * 所以把这条 GA 换给别的塔时，子弹和触发事件跟着一起走，塔完全不用知道。
 */
UCLASS()
class GENIUXYGAS_API UGA_Shoot : public UGeGameplayAbilityBase
{
	GENERATED_BODY()

public:
	UGA_Shoot();

protected:
	virtual void OnActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData
	) override;

	/**********************************************************************/
	/*                               Tuning                               */
	/**********************************************************************/
protected:
	/**
	 * 出膛的子弹类：**没填就打不出东西**（激活时直接 EndAbility）。
	 * GAS 这层不认识 TD 的子弹类，所以 TD 的打法要么在 TD 侧写 C++ 子类，要么做蓝图子类填这里。
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Shoot")
	TSubclassOf<AGeProjectileBase> ProjectileClass;

	/** 命中时打的 GE：默认通用伤害（UGE_Damage）；派生类可以换，例如减速用 `UGE_DamageSlow` */
	UPROPERTY(EditDefaultsOnly, Category = "Shoot")
	TSubclassOf<UGameplayEffect> ProjectileHitEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Shoot", meta = (ClampMin = "1"))
	float ShootProjectileSpeed = 2000.f;
};
