// Fill out your copyright notice in the Description page of Project Settings.


#include "Abilities/Basic/GA_Climb_LedgeDrop.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "GameFramework/Character.h"
#include "Interfaces/GeStateEvaluator.h"
#include "Tags/AbilityTags.h"
#include "Tags/StatsTags.h"

UGA_Climb_LedgeDrop::UGA_Climb_LedgeDrop()
{
	AbilityTags.AddTag(AbilityTags::Ge_Ability_Climb_LedgeDrop);
	AbilityTags.AddTag(AbilityTags::Ge_Ability_Group_Climb);

	ActivationBlockedTags.AddTag(StatsTags::Ge_Stats_Climbing);
	ActivationBlockedTags.AddTag(StatsTags::Ge_Stats_Dead);

	CancelAbilitiesWithTag.AddTag(AbilityTags::Ge_Ability_Group_Ground);
	BlockAbilitiesWithTag.AddTag(AbilityTags::Ge_Ability_Group_Ground);

	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

bool UGA_Climb_LedgeDrop::PrepareActivation()
{
	const AActor* Avatar = GetAvatarActorFromActorInfo();
	const ACharacter* Character = Cast<ACharacter>(Avatar);
	const IGeStateEvaluator* StateEvaluator = Cast<IGeStateEvaluator>(Avatar);

	if (!Character || !StateEvaluator)
	{
		return false;
	}

	if (!StateEvaluator->CanClimbDownLedge())
	{
		return false;
	}

	return true;
}

bool UGA_Climb_LedgeDrop::PreLoadMontage()
{
	ClimbDownLedgeMontage = LoadMontageByTag(ClimbDownLedgeMontageTag);

	if (!ClimbDownLedgeMontage)
	{
		return false;
	}

	return true;
}

void UGA_Climb_LedgeDrop::OnActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	UAbilityTask_PlayMontageAndWait* MontageTask =
		UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, ClimbDownLedgeMontage);

	if (!MontageTask)
	{
		K2_EndAbility();
		return;
	}

	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::HandleMontageEnded);
	MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::HandleMontageEnded);
	MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::HandleMontageEnded);
	MontageTask->OnCancelled.AddDynamic(this, &ThisClass::HandleMontageEnded);
	MontageTask->ReadyForActivation();
}

void UGA_Climb_LedgeDrop::HandleMontageEnded()
{
	if (IsActive())
	{
		K2_EndAbility();
	}
}
