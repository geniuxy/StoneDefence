// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Core/GeGameplayAbilityBase.h"
#include "GA_Swim_Ascend.generated.h"

/**
 * 游泳上浮（Ascend），和 GA_Swim_Dive 对称：按住期间每 AscendInputInterval 秒加一次向上移动输入，
 * 松手结束，激活期间挂 Ge.Stats.Swim.Ascend 作为状态信号。
 *
 * 不走 ACharacter::Jump()：游泳时的 Jump 是引擎的「出水跳」，会把 MOVE_Swimming 打断成
 * MOVE_Falling，人被弹到岸上而不是浮到水面。
 *
 * 数据侧要配两处：
 * 1. PA_AbilitySystemGenerics → GameplayAbilityInputActions：InputID = Space，IA = IA_Swim_Ascend；
 * 2. 能力表（CommonAbilities）：AbilityClass = GA_Swim_Ascend，InputID = Space。
 */
UCLASS()
class GENIUXYGAS_API UGA_Swim_Ascend : public UGeGameplayAbilityBase
{
	GENERATED_BODY()

public:
	UGA_Swim_Ascend();

	virtual void OnActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData
	) override;

	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled
	) override;

private:
	/** 定时器回调：往角色加一次向上移动输入 */
	UFUNCTION()
	void ApplyAscendInput();

	UFUNCTION()
	void HandleInputRelease(float TimeWaited);

	/** 上浮输入强度（0~1） */
	UPROPERTY(EditDefaultsOnly, Category = "Swim", meta = (ClampMin = "0.0", UIMax = "1.0"))
	float AscendInputScale = 1.f;

	/** 施加间隔（秒）：太大会一顿一顿，太小没意义 */
	UPROPERTY(EditDefaultsOnly, Category = "Swim", meta = (ClampMin = "0.01", UIMax = "0.1"))
	float AscendInputInterval = 0.02f;

	FTimerHandle AscendInputTimerHandle;
};
