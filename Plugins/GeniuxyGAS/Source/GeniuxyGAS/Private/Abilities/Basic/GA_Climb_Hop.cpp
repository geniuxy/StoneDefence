// Fill out your copyright notice in the Description page of Project Settings.


#include "Abilities/Basic/GA_Climb_Hop.h"

#include "Utils/GeDebugHelper.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimMontage.h"
#include "Comps/GeAbilitySystemComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tags/MontageTags.h"
#include "Tags/StatsTags.h"

namespace
{
	const TCHAR* Hop_PreLoad = TEXT("Hop.PreLoad");
	const TCHAR* Hop_Fallback = TEXT("Hop.Fallback");
	const TCHAR* Hop_Dash = TEXT("Hop.Dash");
	const TCHAR* Hop_MontageCancelled = TEXT("Hop.MontageCancelled");

	/** 角度归一到 [0, 360) */
	float NormalizeAngle(float InAngle)
	{
		const float Angle = FMath::Fmod(InAngle, 360.f);
		return Angle < 0.f ? Angle + 360.f : Angle;
	}

	/** 方向 -> 角度（0 = 上 / 90 = 右 / 180 = 下 / 270 = 左） */
	float AngleFromDirection(EInputDirection InDirection)
	{
		switch (InDirection)
		{
		case EInputDirection::Forward: return 0.f;
		case EInputDirection::ForwardRight: return 45.f;
		case EInputDirection::Right: return 90.f;
		case EInputDirection::BackwardRight: return 135.f;
		case EInputDirection::Backward: return 180.f;
		case EInputDirection::BackwardLeft: return 225.f;
		case EInputDirection::Left: return 270.f;
		case EInputDirection::ForwardLeft: return 315.f;
		default: break;
		}
		return 0.f;
	}

	FString HopDirectionToString(EInputDirection InDirection)
	{
		switch (InDirection)
		{
		case EInputDirection::Forward: return TEXT("上");
		case EInputDirection::ForwardRight: return TEXT("右上");
		case EInputDirection::Right: return TEXT("右");
		case EInputDirection::BackwardRight: return TEXT("右下");
		case EInputDirection::Backward: return TEXT("下");
		case EInputDirection::BackwardLeft: return TEXT("左下");
		case EInputDirection::Left: return TEXT("左");
		case EInputDirection::ForwardLeft: return TEXT("左上");
		default: break;
		}
		return TEXT("未知");
	}
}

UGA_Climb_Hop::UGA_Climb_Hop()
{
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	ActivationOwnedTags.AddTag(StatsTags::Ge_Stats_Hopping);
	ActivationOwnedTags.AddTag(StatsTags::Ge_Stats_Cannot_Move);
	ActivationBlockedTags.AddTag(StatsTags::Ge_Stats_Hopping);

	ActivationBlockedTags.AddTag(StatsTags::Ge_Stats_Dead);

	// 默认蒙太奇 Tag：八向都填上，角色没配斜向资源时 PreLoadMontage 会自动退回主轴
	HopMontageTags.Add(EInputDirection::Forward, MontageTags::Ge_Montage_Climb_Hop_Up);
	HopMontageTags.Add(EInputDirection::Backward, MontageTags::Ge_Montage_Climb_Hop_Down);
	HopMontageTags.Add(EInputDirection::Left, MontageTags::Ge_Montage_Climb_Hop_Left);
	HopMontageTags.Add(EInputDirection::Right, MontageTags::Ge_Montage_Climb_Hop_Right);

	HopMontageTags.Add(EInputDirection::ForwardLeft, MontageTags::Ge_Montage_Climb_Hop_UpLeft);
	HopMontageTags.Add(EInputDirection::ForwardRight, MontageTags::Ge_Montage_Climb_Hop_UpRight);
	HopMontageTags.Add(EInputDirection::BackwardLeft, MontageTags::Ge_Montage_Climb_Hop_DownLeft);
	HopMontageTags.Add(EInputDirection::BackwardRight, MontageTags::Ge_Montage_Climb_Hop_DownRight);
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
		// 没蒙太奇也照样位移：美术资源还没配的时候，方向逻辑也能先验证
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

	// 斜向没有资源（老角色只配了四向）就退回主轴：位移方向一起改，动画才不会和位移错开。
	const EInputDirection CardinalDirection = GetCardinalDirection();
	if (HopDirection != CardinalDirection)
	{
		HopMontage = TryLoadMontage(HopDirection);
		if (HopMontage)
		{
			return true;
		}

		Debug::Print(
			FString::Printf(
				TEXT("[GA_Climb_Hop] %s 没有%s方向的蒙太奇，本次退回%s"),
				*GetName(), *HopDirectionToString(HopDirection), *HopDirectionToString(CardinalDirection)),
			Hop_Fallback, 6.f, FColor::Yellow);

		HopDirection = CardinalDirection;
		UpdateHopWorldDirection();
	}

	HopMontage = TryLoadMontage(HopDirection);
	if (!HopMontage)
	{
		// 缺蒙太奇时只告警、继续用兜底位移，方便先联调方向和手感。
		const FGameplayTag MontageTag = GetHopMontageTag(HopDirection);
		Debug::Print(
			FString::Printf(
				TEXT("[GA_Climb_Hop] %s 的%s方向%s，本次只有位移"),
				*GetName(), *HopDirectionToString(HopDirection),
				MontageTag.IsValid()
					? TEXT("在 AnimationSet 里没有对应的蒙太奇（或加载失败）")
					: TEXT("没有配置蒙太奇 Tag")),
			Hop_PreLoad, 8.f, FColor::Yellow);
	}

	return true;
}

bool UGA_Climb_Hop::BuildHopContext()
{
	HopMontage = nullptr;
	HopDirection = DefaultHopDirection;
	HopInputAngle = AngleFromDirection(DefaultHopDirection);
	HopWorldDirection = FVector::ForwardVector;

	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	if (!Character)
	{
		return false;
	}

	// 爬墙时角色是贴在墙面上的：自身的右 / 上轴张开的就是墙面平面，八向全在这个平面里
	HopRefRight = Character->GetActorRightVector().GetSafeNormal();
	HopRefUp = Character->GetActorUpVector().GetSafeNormal();

	// 输入方向优先取「这一帧刚按下的输入」：
	// HandleMoveInput 在能力输入之前执行，已经把这一帧的方向写进 PendingMovementInputVector；
	// 而 CMC 的 Acceleration 还是上一次移动 tick 的值，会晚一帧 ——
	// 刚按方向就跳时，只看 Acceleration 会拿到上一帧的旧方向。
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
		HopInputAngle = AngleFromDirection(DefaultHopDirection);
	}
	else
	{
		const float RightDot = FVector::DotProduct(InputDir, HopRefRight);
		const float UpDot = FVector::DotProduct(InputDir, HopRefUp);

		// 0° = 上、90° = 右，按 45° 分扇区：斜着按就能落到斜向自己那一档
		HopInputAngle = FMath::RadiansToDegrees(FMath::Atan2(RightDot, UpDot));
	}

	HopDirection = SnapDirectionFromAngle(HopInputAngle, bAllowEightWayHop);
	UpdateHopWorldDirection();

	return !HopWorldDirection.IsNearlyZero();
}

EInputDirection UGA_Climb_Hop::SnapDirectionFromAngle(float InAngle, bool bAllowDiagonal) const
{
	const float Step = bAllowDiagonal ? 45.f : 90.f;
	const int32 Sector = FMath::RoundToInt(NormalizeAngle(InAngle) / Step) % (bAllowDiagonal ? 8 : 4);

	if (!bAllowDiagonal)
	{
		switch (Sector)
		{
		case 0: return EInputDirection::Forward;
		case 1: return EInputDirection::Right;
		case 2: return EInputDirection::Backward;
		default: return EInputDirection::Left;
		}
	}

	switch (Sector)
	{
	case 0: return EInputDirection::Forward;
	case 1: return EInputDirection::ForwardRight;
	case 2: return EInputDirection::Right;
	case 3: return EInputDirection::BackwardRight;
	case 4: return EInputDirection::Backward;
	case 5: return EInputDirection::BackwardLeft;
	case 6: return EInputDirection::Left;
	default: return EInputDirection::ForwardLeft;
	}
}

EInputDirection UGA_Climb_Hop::GetCardinalDirection() const
{
	return SnapDirectionFromAngle(HopInputAngle, false);
}

void UGA_Climb_Hop::UpdateHopWorldDirection()
{
	// 用方向对应的整数角度算，而不是原始输入角度：位移和动画方向锁死，不会出现「斜着播动画却走主轴」
	const float AngleRadians = FMath::DegreesToRadians(AngleFromDirection(HopDirection));
	HopWorldDirection =
		(HopRefUp * FMath::Cos(AngleRadians) + HopRefRight * FMath::Sin(AngleRadians)).GetSafeNormal();
}

FGameplayTag UGA_Climb_Hop::GetHopMontageTag(EInputDirection InDirection) const
{
	if (const FGameplayTag* FoundTag = HopMontageTags.Find(InDirection))
	{
		if (FoundTag->IsValid())
		{
			return *FoundTag;
		}
	}

	return FGameplayTag();
}

UAnimMontage* UGA_Climb_Hop::TryLoadMontage(EInputDirection InDirection)
{
	const FGameplayTag MontageTag = GetHopMontageTag(InDirection);
	if (!MontageTag.IsValid())
	{
		return nullptr;
	}

	// 注意：不能只凭 ASC 的 AreMontagesLoaded() 判断「已加载」，
	// 这里的 LoadMontageByTag 内部是 Get() -> 拿不到再 LoadSynchronous()。
	return LoadMontageByTag(MontageTag);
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
				TEXT("[GA_Climb_Hop] %s 的 HopDistance=%.1f / HopDuration=%.2f，本次不位移"),
				*GetName(), HopDistance, HopDuration),
			Hop_Dash, 8.f, FColor::Yellow);
		bDashFinished = true;
		return;
	}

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
			Hop_Dash, 8.f, FColor::Red);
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
			TEXT("[GA_Climb_Hop] %s 的蒙太奇被打断/没能播放，本次跳跃提前结束"), *GetName()),
		Hop_MontageCancelled, 8.f, FColor::Orange);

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
