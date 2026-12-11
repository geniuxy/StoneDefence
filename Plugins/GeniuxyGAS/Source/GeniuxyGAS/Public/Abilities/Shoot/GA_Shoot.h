// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Core/GeGameplayAbilityBase.h"
#include "GA_Shoot.generated.h"

class AGeProjectileBase;
class UGameplayEffect;

/**
 * 射击：从射手的出膛点打出一发追踪投射物，命中时把这里造好的 GE spec 打到目标身上。
 *
 * 由 GameplayEvent 触发（`Ge.Event.Shoot`，Target 填目标）：塔每帧想开火就发一次事件，
 * 能不能真打出去由冷却决定（GE_Cooldown_Shoot 的时长来自属主的 AttackInterval）。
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

private:
	/** 命中时打的 GE：默认通用伤害（UGE_Damage），要减速 / 溅射就换成别的 GE */
	UPROPERTY(EditDefaultsOnly, Category="Shoot")
	TSubclassOf<UGameplayEffect> ProjectileHitEffect;

	UPROPERTY(EditDefaultsOnly, Category="Shoot")
	TSubclassOf<AGeProjectileBase> ProjectileClass;

	UPROPERTY(EditDefaultsOnly, Category="Shoot", meta=(ClampMin="1"))
	float ShootProjectileSpeed = 2000.f;
};
