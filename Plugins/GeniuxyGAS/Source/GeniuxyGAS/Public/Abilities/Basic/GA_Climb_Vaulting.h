// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Core/GeGameplayAbilityBase.h"
#include "Tags/MontageTags.h"
#include "GA_Climb_Vaulting.generated.h"

/**
 * 
 */
UCLASS()
class GENIUXYGAS_API UGA_Climb_Vaulting : public UGeGameplayAbilityBase
{
	GENERATED_BODY()

public:
	UGA_Climb_Vaulting();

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
	void ApplyMotionWarpingTarget();

	FVector VaultingStartPosition;
	FVector VaultingLandPosition;

	/**********************************************************************/
	/*                          Motion Warping                            */
	/**********************************************************************/
private:
	/** 名字必须和蒙太奇里 AnimNotifyState_MotionWarping 的 WarpTargetName 一字不差，对不上时窗口静默失效 */
	UPROPERTY(EditDefaultsOnly, Category = "Vaulting|MotionWarping")
	FName VaultStartWarpTargetName = TEXT("VaultStartPosition");

	UPROPERTY(EditDefaultsOnly, Category = "Vaulting|MotionWarping")
	FName VaultLandWarpTargetName = TEXT("VaultLandPosition");

	/**********************************************************************/
	/*                              Montage                               */
	/**********************************************************************/
private:
	UFUNCTION()
	void HandleMontageEnded();

	UPROPERTY(EditDefaultsOnly, Category = "Vaulting|Montage", meta = (Categories = "Ge.Montage"))
	FGameplayTag VaultingMontageTag = MontageTags::Ge_Montage_Climb_Vaulting;

	UPROPERTY()
	UAnimMontage* VaultingMontage = nullptr;
};
