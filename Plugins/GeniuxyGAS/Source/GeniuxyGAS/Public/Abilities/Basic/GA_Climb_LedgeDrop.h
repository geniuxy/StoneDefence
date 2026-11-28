// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Core/GeGameplayAbilityBase.h"
#include "Tags/MontageTags.h"
#include "GA_Climb_LedgeDrop.generated.h"

/**
 * 
 */
UCLASS()
class GENIUXYGAS_API UGA_Climb_LedgeDrop : public UGeGameplayAbilityBase
{
	GENERATED_BODY()

public:
	UGA_Climb_LedgeDrop();

	virtual bool PrepareActivation() override;

	virtual bool PreLoadMontage() override;

	virtual void OnActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData
	) override;

private:
	UFUNCTION()
	void HandleMontageEnded();

	/**********************************************************************/
	/*                              Montage                               */
	/**********************************************************************/
	UPROPERTY(EditDefaultsOnly, Category = "Climb|Montage", meta = (Categories = "Ge.Montage"))
	FGameplayTag ClimbDownLedgeMontageTag = MontageTags::Ge_Montage_Climb_LedgeDrop;

	UPROPERTY()
	UAnimMontage* ClimbDownLedgeMontage = nullptr;
};
