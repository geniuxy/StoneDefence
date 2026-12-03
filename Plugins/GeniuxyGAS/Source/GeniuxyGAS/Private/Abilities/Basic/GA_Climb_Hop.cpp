// Fill out your copyright notice in the Description page of Project Settings.


#include "Abilities/Basic/GA_Climb_Hop.h"

#include "GeniuxyDebugHelper.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Comps/GeAbilitySystemComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tags/MontageTags.h"
#include "Tags/StatsTags.h"

UGA_Climb_Hop::UGA_Climb_Hop()
{
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	ActivationOwnedTags.AddTag(StatsTags::Ge_Stats_Hopping);
	ActivationBlockedTags.AddTag(StatsTags::Ge_Stats_Hopping);

	ActivationBlockedTags.AddTag(StatsTags::Ge_Stats_Dead);

	// 默认蒙太奇 Tag
	HopMontageTags.Add(EInputDirection::Forward, MontageTags::Ge_Montage_Climb_Hop_Up);
	HopMontageTags.Add(EInputDirection::Backward, MontageTags::Ge_Montage_Climb_Hop_Down);
	HopMontageTags.Add(EInputDirection::Left, MontageTags::Ge_Montage_Climb_Hop_Left);
	HopMontageTags.Add(EInputDirection::Right, MontageTags::Ge_Montage_Climb_Hop_Right);
}

bool UGA_Climb_Hop::PrepareActivation()
{
	return BuildHopContext();
}

void UGA_Climb_Hop::OnActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	if (!K2_CommitAbility())
	{
		K2_EndAbility();
		return;
	}

	bMontageFinished = true;
	bDashFinished = true;

	if (HopMontage)
	{
		PlayHopMontage();
	}

	const bool bMontageDrivesMovement = bUseMontageRootMotion && HopMontage && HopMontage->HasRootMotion();
	if (!bMontageDrivesMovement)
	{
		// 没蒙太奇也照样位移：美术资源还没配的时候，四向逻辑也能先验证
		StartFallbackDash();
	}

	TryFinishAbility();
}

void UGA_Climb_Hop::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	HopMontage = nullptr;
	bMontageFinished = true;
	bDashFinished = true;

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

bool UGA_Climb_Hop::PreLoadMontage()
{
	HopMontage = nullptr;

	const FGameplayTag MontageTag = GetHopMontageTag();

	// 缺蒙太奇时只告警、继续用兜底位移，方便先联调方向和手感。
	if (!MontageTag.IsValid())
	{
		return true;
	}

	const TSoftObjectPtr<UAnimMontage> SoftMontage = GetMontageByTag(MontageTag);
	if (SoftMontage.IsNull())
	{
		Debug::Print(
			FString::Printf(
				TEXT("[GA_Climb_Hop] %s 的 AnimationSet 里没有 Tag %s 对应的蒙太奇，本次闪避只有位移"),
				*GetName(), *MontageTag.ToString()),
			"Hop.PreLoad", 8.f, FColor::Yellow);
		return true;
	}

	// 注意：不能只凭 ASC 的 AreMontagesLoaded() 判断「已加载」，
	// 这里的 LoadMontageByTag 内部是 Get() -> 拿不到再 LoadSynchronous()。
	HopMontage = LoadMontageByTag(MontageTag);
	if (!HopMontage)
	{
		Debug::Print(
			FString::Printf(
				TEXT("[GA_Climb_Hop] %s 的蒙太奇 %s（%s）加载失败，本次闪避只有位移"),
				*GetName(), *MontageTag.ToString(), *SoftMontage.ToSoftObjectPath().ToString()),
			"Hop.PreLoad", 8.f, FColor::Yellow);
		return true;
	}

	return true;
}

bool UGA_Climb_Hop::BuildHopContext()
{
	HopMontage = nullptr;
	HopDirection = DefaultHopDirection;
	HopWorldDirection = FVector::ForwardVector;

	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	if (!Character)
	{
		return false;
	}

	const FVector RefRight = Character->GetActorRightVector().GetSafeNormal();
	const FVector RefUp = Character->GetActorUpVector().GetSafeNormal();

	// 输入方向优先取「这一帧刚按下的输入」：
	// HandleMoveInput 在能力输入之前执行，已经把这一帧的方向写进 PendingMovementInputVector；
	// 而 CMC 的 Acceleration 还是上一次移动 tick 的值，会晚一帧 ——
	// 刚按方向就翻滚时，只看 Acceleration 会拿到上一帧的旧方向（表现就是「按左却往前翻」）。
	// 服务端上 Pending 通常是 0，会自动退回 Acceleration（也就是客户端上行还原的那份输入）。
	FVector InputDir = FVector::ZeroVector;
	if (const UCharacterMovementComponent* MoveComp = Character->GetCharacterMovement())
	{
		InputDir = Character->GetPendingMovementInputVector();
		if (InputDir.IsNearlyZero())
		{
			InputDir = MoveComp->GetCurrentAcceleration();
		}
	}
	InputDir = InputDir.GetSafeNormal();

	if (InputDir.IsNearlyZero())
	{
		// 没按方向键：用默认方向
		HopDirection = DefaultHopDirection;
	}
	else
	{
		const float RightDot = FVector::DotProduct(InputDir, RefRight);
		const float UpDot = FVector::DotProduct(InputDir, RefUp);

		const float AbsRight = FMath::Abs(RightDot);
		const float AbsUp = FMath::Abs(UpDot);

		// 三根轴里取最大的那根：斜着按只取主轴，这是四向闪避，不做八向
		if (AbsUp > AbsRight)
		{
			HopDirection = UpDot >= 0.f ? EInputDirection::Forward : EInputDirection::Backward;
		}
		else
		{
			HopDirection = RightDot >= 0.f ? EInputDirection::Right : EInputDirection::Left;
		}
	}

	switch (HopDirection)
	{
	case EInputDirection::Forward:
		HopWorldDirection = RefUp;
		break;
	case EInputDirection::Backward:
		HopWorldDirection = -RefUp;
		break;
	case EInputDirection::Left:
		HopWorldDirection = -RefRight;
		break;
	case EInputDirection::Right:
		HopWorldDirection = RefRight;
		break;
	}

	HopWorldDirection = HopWorldDirection.GetSafeNormal();

	return !HopWorldDirection.IsNearlyZero();
}

FGameplayTag UGA_Climb_Hop::GetHopMontageTag() const
{
	if (const FGameplayTag* FoundTag = HopMontageTags.Find(HopDirection))
	{
		if (FoundTag->IsValid())
		{
			return *FoundTag;
		}
	}

	return FGameplayTag();
}

void UGA_Climb_Hop::PlayHopMontage()
{
	const float RootMotionTranslationScale = bUseMontageRootMotion ? 1.f : 0.f;

	UAbilityTask_PlayMontageAndWait* MontageTask =
		UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
			this, NAME_None, HopMontage,
			/*Rate=*/1.f,
			/*StartSection=*/NAME_None,
			/*bStopWhenAbilityEnds=*/true,
			RootMotionTranslationScale
		);

	if (!MontageTask)
	{
		bMontageFinished = true;
		return;
	}

	bMontageFinished = false;

	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::HandleMontageFinished);
	MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::HandleMontageFinished);
	MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::HandleMontageCancelled);
	MontageTask->OnCancelled.AddDynamic(this, &ThisClass::HandleMontageCancelled);
	MontageTask->ReadyForActivation();
}

void UGA_Climb_Hop::StartFallbackDash()
{
	// 距离或时长为 0：只播动画，不推位移
	if (HopDistance <= UE_KINDA_SMALL_NUMBER || HopDuration <= UE_KINDA_SMALL_NUMBER)
	{
		Debug::Print(
			FString::Printf(
				TEXT("[GA_Climb_Hop] %s 的 HopDistance=%.1f / HopDuration=%.2f，本次闪避不位移"),
				*GetName(), HopDistance, HopDuration),
			"Hop_Dash", 8.f, FColor::Yellow);
		bDashFinished = true;
		return;
	}

	// 加算（而不是覆盖）速度：飞行中闪避不应该把飞行速度清掉，
	// 只是在原本速度上叠一段闪避方向的冲量，结束再把速度交给 CMC 的刹车。
	UAbilityTask_ApplyRootMotionConstantForce* DashTask =
		UAbilityTask_ApplyRootMotionConstantForce::ApplyRootMotionConstantForce(
			this,
			NAME_None,
			HopWorldDirection,
			/*Strength=*/HopDistance / HopDuration,
			HopDuration,
			/*bIsAdditive=*/true,
			/*StrengthOverTime=*/nullptr,
			ERootMotionFinishVelocityMode::MaintainLastRootMotionVelocity,
			FVector::ZeroVector,
			/*ClampVelocityOnFinish=*/0.f,
			/*bEnableGravity=*/false
		);

	if (!DashTask)
	{
		Debug::Print(
			FString::Printf(TEXT("[GA_Climb_Hop] %s 创建位移 Task 失败"), *GetName()),
			"Hop_Dash", 8.f, FColor::Red);
		bDashFinished = true;
		return;
	}

	bDashFinished = false;

	DashTask->OnFinish.AddDynamic(this, &ThisClass::HandleDashFinished);
	DashTask->ReadyForActivation();
}

void UGA_Climb_Hop::HandleMontageFinished()
{
	bMontageFinished = true;
	TryFinishAbility();
}

void UGA_Climb_Hop::HandleMontageCancelled()
{
	// 被打断（比如被别的蒙太奇顶掉，或者这个蒙太奇本身播不起来）就别再等位移了，直接收尾
	Debug::Print(
		FString::Printf(
			TEXT("[GA_Climb_Hop] %s 的蒙太奇被打断/没能播放，本次闪避提前结束"), *GetName()),
		"Key_MontageCancelled", 8.f, FColor::Orange);

	bMontageFinished = true;
	bDashFinished = true;

	if (IsActive())
	{
		K2_EndAbility();
	}
}

void UGA_Climb_Hop::HandleDashFinished()
{
	bDashFinished = true;

	TryFinishAbility();
}

void UGA_Climb_Hop::TryFinishAbility()
{
	if (bMontageFinished && bDashFinished && IsActive())
	{
		K2_EndAbility();
	}
}
