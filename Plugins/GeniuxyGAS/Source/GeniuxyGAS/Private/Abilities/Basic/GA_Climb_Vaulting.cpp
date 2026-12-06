// Fill out your copyright notice in the Description page of Project Settings.


#include "Abilities/Basic/GA_Climb_Vaulting.h"

#include "Utils/GeDebugHelper.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Interfaces/GeStateEvaluator.h"
#include "MotionWarpingComponent.h"
#include "Tags/AbilityTags.h"
#include "Tags/StatsTags.h"

UGA_Climb_Vaulting::UGA_Climb_Vaulting()
{
	AbilityTags.AddTag(AbilityTags::Ge_Ability_Climb_Vaulting);
	ActivationOwnedTags.AddTag(StatsTags::Ge_Stats_Vaulting);
	ActivationOwnedTags.AddTag(StatsTags::Ge_Stats_Climbing);

	ActivationBlockedTags.AddTag(StatsTags::Ge_Stats_Climbing);
	ActivationBlockedTags.AddTag(StatsTags::Ge_Stats_Dead);

	CancelAbilitiesWithTag.AddTag(AbilityTags::Ge_Ability_Group_Ground);
	BlockAbilitiesWithTag.AddTag(AbilityTags::Ge_Ability_Group_Ground);

	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

bool UGA_Climb_Vaulting::PrepareActivation()
{
	const AActor* Avatar = GetAvatarActorFromActorInfo();
	const ACharacter* Character = Cast<ACharacter>(Avatar);
	const IGeStateEvaluator* StateEvaluator = Cast<IGeStateEvaluator>(Avatar);

	if (!Character || !StateEvaluator)
	{
		return false;
	}

	VaultingStartPosition = FVector::ZeroVector;
	VaultingLandPosition = FVector::ZeroVector;
	if (!StateEvaluator->CanStartVaulting(VaultingStartPosition, VaultingLandPosition))
	{
		return false;
	}

	return true;
}

void UGA_Climb_Vaulting::OnActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	ApplyMotionWarpingTarget();
	
	UAbilityTask_PlayMontageAndWait* MontageTask =
		UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, VaultingMontage);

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

void UGA_Climb_Vaulting::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	// 清掉 warp 目标：留着会被后面同名的蒙太奇（比如攀爬）读到，人会被拽到这个位置
	if (const ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo()))
	{
		if (UMotionWarpingComponent* WarpingComp = Character->FindComponentByClass<UMotionWarpingComponent>())
		{
			WarpingComp->RemoveWarpTarget(VaultStartWarpTargetName);
			WarpingComp->RemoveWarpTarget(VaultLandWarpTargetName);
		}
	}

	VaultingStartPosition = FVector::ZeroVector;
	VaultingLandPosition = FVector::ZeroVector;

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

bool UGA_Climb_Vaulting::PreLoadMontage()
{
	VaultingMontage = LoadMontageByTag(VaultingMontageTag);

	if (!VaultingMontage)
	{
		return false;
	}

	return true;
}

void UGA_Climb_Vaulting::ApplyMotionWarpingTarget()
{
	// 能力模块不能引用 SdCharacterBase，组件一律从 Avatar 上找
	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	UMotionWarpingComponent* WarpingComp =
		Character ? Character->FindComponentByClass<UMotionWarpingComponent>() : nullptr;

	if (!WarpingComp)
	{
		// 没组件不会报错，只是蒙太奇里的 warp 窗口全部失效、退化成纯 root motion，很难查
		Debug::Print(
			FString::Printf(TEXT("[GA_Climb_Vaulting] %s 上没有 MotionWarpingComponent，本次不 warp"),
				*GetNameSafe(Character)),
			"Vault.Warp.NoComponent", 8.f, FColor::Yellow);
		return;
	}

	WarpingComp->AddOrUpdateWarpTargetFromLocation(VaultStartWarpTargetName, VaultingStartPosition);
	WarpingComp->AddOrUpdateWarpTargetFromLocation(VaultLandWarpTargetName, VaultingLandPosition);
}

void UGA_Climb_Vaulting::HandleMontageEnded()
{
	if (IsActive())
	{
		K2_EndAbility();
	}
}
