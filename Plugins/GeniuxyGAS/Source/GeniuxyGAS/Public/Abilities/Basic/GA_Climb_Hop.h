// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GeniuxyGASType.h"
#include "Abilities/Core/GeGameplayAbilityBase.h"
#include "GA_Climb_Hop.generated.h"

enum class EInputDirection : uint8;
/**
 * 
 */
UCLASS()
class GENIUXYGAS_API UGA_Climb_Hop : public UGeGameplayAbilityBase
{
	GENERATED_BODY()

public:
	UGA_Climb_Hop();

	virtual bool PrepareActivation() override;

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

	virtual bool PreLoadMontage() override;

private:
	/**
	 * 算方向、判断地面还是飞行、定出世界位移方向。
	 * 返回 false 说明这个角色根本没法闪避。
	 */
	bool BuildHopContext();

	/** 当前方向对应的蒙太奇 Tag */
	FGameplayTag GetHopMontageTag() const;

	void PlayHopMontage();

	void StartFallbackDash();

	UFUNCTION()
	void HandleMontageFinished();

	/** 蒙太奇被打断：别再等位移了，直接收尾 */
	UFUNCTION()
	void HandleMontageCancelled();

	UFUNCTION()
	void HandleDashFinished();

	/** 动画和位移都做完了才结束能力 */
	void TryFinishAbility();

	/**********************************************************************/
	/*                            Montage Config                          */
	/**********************************************************************/
	/** 地面四向闪避蒙太奇：方向 -> MontageMap 里的 Tag */
	UPROPERTY(EditDefaultsOnly, Category = "Hop|Montage", meta = (Categories = "Ge.Montage"))
	TMap<EInputDirection, FGameplayTag> HopMontageTags;

	/** 位移距离（bUseMontageRootMotion 打开时才会被动画的位移取代）；填 0 表示只播动画不位移 */
	UPROPERTY(EditDefaultsOnly, Category = "Hop|Movement", meta = (ClampMin = "0"))
	float HopDistance = 150.f;

	/** 兜底位移的时长 */
	UPROPERTY(EditDefaultsOnly, Category = "Hop|Movement", meta = (ClampMin = "0.01"))
	float HopDuration = 0.35f;

	/**
	 * 位移由谁负责。
	 * - false（默认）：蒙太奇只负责表现（播放时把动画 RootMotion 的位移缩放成 0），
	 *   位移一律按 HopDistance / HopDuration 推。四向距离可控，也不受动画有没有 RootMotion 影响。
	 * - true：交给蒙太奇自带的 RootMotion 位移（动画里得有位移轨，否则角色不会动）。
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Hop|Movement")
	bool bUseMontageRootMotion = false;

	UPROPERTY(EditDefaultsOnly, Category = "Hop|Movement")
	EInputDirection DefaultHopDirection = EInputDirection::Forward;

	/**********************************************************************/
	/*                              Runtime                               */
	/**********************************************************************/
private:
	UPROPERTY()
	UAnimMontage* HopMontage = nullptr;

	EInputDirection HopDirection = EInputDirection::Forward;
	FVector HopWorldDirection = FVector::ForwardVector;

	bool bMontageFinished = true;
	bool bDashFinished = true;
};
