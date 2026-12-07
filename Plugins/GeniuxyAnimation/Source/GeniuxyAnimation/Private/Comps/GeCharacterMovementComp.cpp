// Fill out your copyright notice in the Description page of Project Settings.


#include "Comps/GeCharacterMovementComp.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "GeniuxyAnimationType.h"
#include "Components/CapsuleComponent.h"
#include "Comps/Locomotions/GeLocomotionComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Tags/EventTags.h"
#include "Tags/StatsTags.h"

UGeCharacterMovementComp::UGeCharacterMovementComp()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UGeCharacterMovementComp::BeginPlay()
{
	Super::BeginPlay();

	if (!CharacterOwner) return;

	OwnerASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(CharacterOwner);

	OwningPlayerAnimInstance = CharacterOwner->GetMesh()->GetAnimInstance();

	BindGASChangeDelegates();
}

void UGeCharacterMovementComp::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindGASChangeDelegates();
	
	Super::EndPlay(EndPlayReason);
}


void UGeCharacterMovementComp::TickComponent(
	float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UGeCharacterMovementComp::PhysCustom(float DeltaTime, int32 Iterations)
{
	if (CustomMovementMode == ECustomMovementMode::MOVE_Climb)
	{
		PhysClimb(DeltaTime, Iterations);
		return;
	}

	Super::PhysCustom(DeltaTime, Iterations);
}

void UGeCharacterMovementComp::OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PreviousMovementMode, PreviousCustomMode);

	const bool bWasClimb = PreviousMovementMode == MOVE_Custom && PreviousCustomMode == ECustomMovementMode::MOVE_Climb;
	const bool bIsClimb  = IsClimbing();

	if (bIsClimb && !bWasClimb)
	{
		bSavedOrientRotationToMovement = bOrientRotationToMovement;   // 记住原值，别假设是 true
		bOrientRotationToMovement = false;                          // 交给 PhysClimb 锁 yaw

		CachedCapsuleHalfHeight = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		CharacterOwner->GetCapsuleComponent()->SetCapsuleHalfHeight(50.f);
	}
	else if (bWasClimb && !bIsClimb)
	{
		bOrientRotationToMovement = bSavedOrientRotationToMovement;  // 恢复

		CharacterOwner->GetCapsuleComponent()->SetCapsuleHalfHeight(CachedCapsuleHalfHeight);
	}
}

/**********************************************************************/
/*                               GAS                                  */
/**********************************************************************/

FVector UGeCharacterMovementComp::ConstrainAnimRootMotionVelocity(const FVector& RootMotionVelocity,
	const FVector& CurrentVelocity) const
{
	// 这里就是为了falling状态时，考虑到根运动的速度，不考虑重力的影响
	// 这段代码在Vaulting中是必须用到的
	const bool bIsPlayingRMMontage =
		IsFalling() && OwningPlayerAnimInstance && OwningPlayerAnimInstance->IsAnyMontagePlaying();
	if (bIsPlayingRMMontage)
	{
		return RootMotionVelocity;
	}

	return Super::ConstrainAnimRootMotionVelocity(RootMotionVelocity, CurrentVelocity);
}

void UGeCharacterMovementComp::BindGASChangeDelegates()
{
	if (!OwnerASC) return;
	
	ClimbEndEventHandle = OwnerASC->AddGameplayEventTagContainerDelegate(
		FGameplayTagContainer(EventTags::Ge_Event_Climb_End),
		FGameplayEventTagMulticastDelegate::FDelegate::CreateUObject(
			this, &ThisClass::HandleClimbEndEvent
		)
	);
}

void UGeCharacterMovementComp::UnbindGASChangeDelegates()
{
	if (IsValid(OwnerASC))
	{
		OwnerASC->RemoveGameplayEventTagContainerDelegate(
			FGameplayTagContainer(EventTags::Ge_Event_Climb_End), ClimbEndEventHandle
		);
	}
}

void UGeCharacterMovementComp::HandleClimbEndEvent(FGameplayTag GameplayTag, const FGameplayEventData* GameplayEventData)
{
	StopClimbing();
}

/**********************************************************************/
/*                          Speed / Accel                             */
/**********************************************************************/
float UGeCharacterMovementComp::GetMaxSpeed() const
{
	// CalcVelocity 用它做速度上限；IsExceedingMaxSpeed 也用它
	return IsClimbing() ? MaxClimbSpeed : Super::GetMaxSpeed();
}

float UGeCharacterMovementComp::GetMaxAcceleration() const
{
	// ScaleInputAcceleration（输入 → Acceleration 的放大倍数）和 CalcVelocity 的 MaxAccel 都用它
	return IsClimbing() ? MaxClimbAcceleration : Super::GetMaxAcceleration();
}

float UGeCharacterMovementComp::GetMaxBrakingDeceleration() const
{
	return IsClimbing() ? MaxBreakClimbDeceleration : Super::GetMaxBrakingDeceleration();
}

/**********************************************************************/
/*                               Climb                                */
/**********************************************************************/
namespace
{
	/** 探针胶囊「中心」的前向偏移（cm）：加上探针半径就是抓墙距离（30 + 32 = 62cm）。 */
	constexpr float ClimbTraceForwardOffset = 30.f;

	/** 探针胶囊比身体小多少（cm）：放大只会带来穿透、蹭地面、抓侧后方，够得着交给上面的偏移。 */
	constexpr float ClimbTraceCapsuleShrink = 2.f;
}

bool UGeCharacterMovementComp::IsClimbing() const
{
	return MovementMode == MOVE_Custom && CustomMovementMode == ECustomMovementMode::MOVE_Climb;
}

bool UGeCharacterMovementComp::CanStartClimbing()
{
	if (IsFalling()) return false;
	if (!TraceClimbableSurfaces()) return false;
	if (!TraceFromEyeHeight(100.f).bBlockingHit) return false;

	return true;
}

bool UGeCharacterMovementComp::CanClimbDownLedge()
{
	if (IsFalling()) return false;

	const FVector ComponentLocation = UpdatedComponent->GetComponentLocation();
	const FVector ComponentForward = UpdatedComponent->GetForwardVector();
	const FVector DownVector = -UpdatedComponent->GetUpVector();

	const FVector WalkableSurfaceTraceStart =
		ComponentLocation + ComponentForward * ClimbDownWalkableSurfaceTraceOffset;
	const FVector WalkableSurfaceTraceEnd = WalkableSurfaceTraceStart + DownVector * 150.f;

	FHitResult WalkableSurfaceHit = DoLineTraceSingleByObject(WalkableSurfaceTraceStart, WalkableSurfaceTraceEnd);

	const FVector LedgeTraceStart = WalkableSurfaceHit.TraceStart + ComponentForward * ClimbDownLedgeTraceOffset;
	const FVector LedgeTraceEnd = LedgeTraceStart + DownVector * 300.f;

	FHitResult LedgeTraceHit = DoLineTraceSingleByObject(LedgeTraceStart, LedgeTraceEnd);

	if (WalkableSurfaceHit.bBlockingHit && !LedgeTraceHit.bBlockingHit)
	{
		return true;
	}

	return false;
}

bool UGeCharacterMovementComp::CanStartVaulting(FVector& OutVaultStartPosition, FVector& OutVaultLandPosition)
{
	if (IsFalling()) return false;

	OutVaultStartPosition = FVector::ZeroVector;
	OutVaultLandPosition = FVector::ZeroVector;

	const FVector ComponentLocation = UpdatedComponent->GetComponentLocation();
	const FVector ComponentForward = UpdatedComponent->GetForwardVector();
	const FVector UpVector = UpdatedComponent->GetUpVector();
	const FVector DownVector = -UpdatedComponent->GetUpVector();

	for (int32 i = 0; i < 5; i++)
	{
		// 这里的检测距离distance 75.f 是为了适当小于 检测能否start climb 的检测距离(30+50)
		const FVector Start = ComponentLocation + UpVector * 75.f +
			ComponentForward * 75.f * (i + 1);

		const FVector End = Start + DownVector * 75.f * (i + 1);

		FHitResult VaultTraceHit = DoLineTraceSingleByObject(Start, End);

		if (i == 0 && VaultTraceHit.bBlockingHit)
		{
			OutVaultStartPosition = VaultTraceHit.ImpactPoint;
		}

		if (i == 4 && VaultTraceHit.bBlockingHit)
		{
			OutVaultLandPosition = VaultTraceHit.ImpactPoint;
		}
	}

	if (OutVaultStartPosition != FVector::ZeroVector && OutVaultLandPosition != FVector::ZeroVector)
	{
		return true;
	}

	return false;
}

void UGeCharacterMovementComp::PhysClimb(float DeltaTime, int32 Iterations)
{
	if (DeltaTime < MIN_TICK_TIME || !CharacterOwner) return;

	/*Process all the climbable surfaces info*/
	TraceClimbableSurfaces();
	ProcessClimbableSurfaceInfo();

	/*Check if we should stop climbing*/
	if (CheckShouldStopClimbing() || CheckHasReachedFloor())
	{
		StopClimbing();
		return;
	}

	RestorePreAdditiveRootMotionVelocity();

	if (!HasAnimRootMotion() && !CurrentRootMotion.HasOverrideVelocity())
	{
		//Define the max climb speed and acceleration
		CalcVelocity(DeltaTime, 0.f, true, MaxBreakClimbDeceleration);
	}

	ApplyRootMotionToVelocity(DeltaTime);

	FVector OldLocation = UpdatedComponent->GetComponentLocation();
	const FVector Adjusted = Velocity * DeltaTime;
	FHitResult Hit(1.f);

	//Handle climb rotation
	SafeMoveUpdatedComponent(Adjusted, GetClimbRotation(DeltaTime), true, Hit);

	if (Hit.Time < 1.f)
	{
		//adjust and try again
		HandleImpact(Hit, DeltaTime, Adjusted);
		SlideAlongSurface(Adjusted, (1.f - Hit.Time), Hit.Normal, Hit, true);
	}

	if (!HasAnimRootMotion() && !CurrentRootMotion.HasOverrideVelocity())
	{
		Velocity = (UpdatedComponent->GetComponentLocation() - OldLocation) / DeltaTime;
	}

	/* Snap(吸附) movement to climbable surfaces */
	SnapMovementToClimbableSurfaces(DeltaTime);
	
	if (CheckHasReachedLedge() && OwnerASC && !OwnerASC->HasMatchingGameplayTag(StatsTags::Ge_Stats_ClimbingToTop))
	{
		if (CharacterOwner && CharacterOwner->HasAuthority())
		{
			FGameplayEventData Data;
			Data.EventTag = EventTags::Ge_Event_Climb_ToTop;
			Data.Instigator = CharacterOwner;
			Data.Target = CharacterOwner;
			UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(CharacterOwner, Data.EventTag, Data);
		}
	}
}

bool UGeCharacterMovementComp::TraceClimbableSurfaces()
{
	const FVector StartOffset = UpdatedComponent->GetForwardVector() * ClimbTraceForwardOffset;
	const FVector Start = UpdatedComponent->GetComponentLocation() + StartOffset;
	const FVector End = Start + UpdatedComponent->GetForwardVector();

	const TArray<FHitResult> HitResults = DoClimbCapsuleTraceMulti(Start, End);

	// 兜底：就算有人把斜坡标成可攀爬，可走面也不算攀爬面（否则地面法线混进平均会让夹角骤降）。
	const float WalkableZ = GetWalkableFloorZ();

	ClimbableSurfacesTracedResults.Reset();

	for (const FHitResult& HitResult : HitResults)
	{
		const bool bWalkableSurface =
			FVector::DotProduct(HitResult.ImpactNormal, FVector::UpVector) >= WalkableZ;

		if (bWalkableSurface) continue;

		ClimbableSurfacesTracedResults.Add(HitResult);
	}

	return !ClimbableSurfacesTracedResults.IsEmpty();
}

FHitResult UGeCharacterMovementComp::TraceFromEyeHeight(float TraceDistance, float TraceStartOffset)
{
	const FVector ComponentLocation = UpdatedComponent->GetComponentLocation();
	// 这里获取眼睛位置要用CharacterOwner->BaseEyeHeight
	const FVector EyeHeightOffset =
		UpdatedComponent->GetUpVector() * (CharacterOwner->BaseEyeHeight + TraceStartOffset);

	const FVector Start = ComponentLocation + EyeHeightOffset;
	const FVector End = Start + UpdatedComponent->GetForwardVector() * TraceDistance;

	return DoClimbLineTraceSingle(Start, End);
}

void UGeCharacterMovementComp::ProcessClimbableSurfaceInfo()
{
	CurrentClimbableSurfaceLocation = FVector::ZeroVector;
	CurrentClimbableSurfaceNormal = FVector::ZeroVector;

	if (ClimbableSurfacesTracedResults.IsEmpty()) return;

	// 结果里只剩可爬的面（地面已在 TraceClimbableSurfaces 滤掉），直接平均即可。
	for (const FHitResult& TracedHitResult : ClimbableSurfacesTracedResults)
	{
		CurrentClimbableSurfaceLocation += TracedHitResult.ImpactPoint;
		CurrentClimbableSurfaceNormal += TracedHitResult.ImpactNormal;
	}

	CurrentClimbableSurfaceLocation /= ClimbableSurfacesTracedResults.Num();
	CurrentClimbableSurfaceNormal = CurrentClimbableSurfaceNormal.GetSafeNormal();
}

bool UGeCharacterMovementComp::CheckShouldStopClimbing()
{
	if (ClimbableSurfacesTracedResults.IsEmpty()) return true;

	const float DotResult = FVector::DotProduct(CurrentClimbableSurfaceNormal, FVector::UpVector);
	const float DegreeDiff = FMath::RadiansToDegrees(FMath::Acos(DotResult));

	if (DegreeDiff <= 60.f)
	{
		return true;
	}

	return false;
}

bool UGeCharacterMovementComp::CheckHasReachedFloor()
{
	if (!CharacterOwner || !UpdatedComponent) return false;

	// 用 CMC 自己的落地检测：走角色胶囊通道（不看攀爬通道）、自带可走坡度判定、
	// 量的是脚底到地面的真实距离，比拿探墙胶囊探地准。
	FFindFloorResult FloorResult;
	FindFloor(UpdatedComponent->GetComponentLocation(), FloorResult, /*bCanUseCachedLocation=*/false);

	const bool bFloorCloseEnough =
		FloorResult.IsWalkableFloor() && FloorResult.GetDistanceToFloor() <= ClimbFloorReachedDistance;

	// 起攀时脚就在地上，所以必须再要求「玩家在往下爬」，否则起攀那一帧就判成到底。
	const bool bWantsDown = WantsToClimbDown();

	if (!bFloorCloseEnough)
	{
		return false;
	}

	return bWantsDown;
}

bool UGeCharacterMovementComp::WantsToClimbDown() const
{
	if (!UpdatedComponent) return false;

	// 用 Acceleration 而不是 Velocity / PendingInputVector：前者被碰撞挡住也不会清零，后者会被消费成 0。
	const FVector Accel = GetCurrentAcceleration();
	if (Accel.IsNearlyZero()) return false;

	const float DownDot = FVector::DotProduct(Accel.GetSafeNormal(), -UpdatedComponent->GetUpVector());
	return DownDot > 0.3f;
}

void UGeCharacterMovementComp::StopClimbing()
{
	if (UGeLocomotionComponent* Loco = UGeLocomotionComponent::Find(CharacterOwner))
	{
		Loco->PopMode();          // 或 SetMode(EGeLocomotionMode::Ground)
	}

	// 同时把攀爬 tag 清掉（它是 montage 里的 AN 加的 GE）
	if (UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(CharacterOwner))
	{
		ASC->RemoveActiveEffects(FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(
			FGameplayTagContainer(StatsTags::Ge_Stats_Climbing))
		);
	}
}

FQuat UGeCharacterMovementComp::GetClimbRotation(float DeltaTime)
{
	// 四元数（Quaternion）是一种用于表示三维空间中旋转的数学工具
	// 不作处理的话，AActor的RootComponent就是Component的UpdatedComponent
	const FQuat CurrentQuat = UpdatedComponent->GetComponentQuat();
	// 如果当前物体有动画根运动或根运动覆盖，则保持当前旋转不变。
	if (HasAnimRootMotion() || CurrentRootMotion.HasOverrideVelocity())
	{
		return CurrentQuat;
	}

	// 如果没有上述特殊情况，则计算一个目标旋转，使物体的 X 轴指向攀爬表面法线的反方向。
	const FQuat TargetQuat = FRotationMatrix::MakeFromX(-CurrentClimbableSurfaceNormal).ToQuat();

	return FMath::QInterpTo(CurrentQuat, TargetQuat, DeltaTime, 5.f);
}

FVector UGeCharacterMovementComp::GetUnRotatedClimbVelocity() const
{
	// 假设一个角色在攀爬一个倾斜的墙壁，其速度向量在局部坐标系中是垂直向上的（相对于角色的视角）
	// 通过这个函数，可以将这个局部速度向量转换到世界坐标系中
	return UKismetMathLibrary::Quat_UnrotateVector(UpdatedComponent->GetComponentQuat(), Velocity);
}

void UGeCharacterMovementComp::SnapMovementToClimbableSurfaces(float DeltaTime)
{
	const FVector ComponentForward = UpdatedComponent->GetForwardVector();
	const FVector ComponentLocation = UpdatedComponent->GetComponentLocation();

	// 计算角色当前位置到攀爬表面的投影向量
	const FVector ProjectedCharacterToSurface =
		(CurrentClimbableSurfaceLocation - ComponentLocation).ProjectOnTo(ComponentForward);

	// 根据投影向量计算一个“吸附”向量，方向为攀爬表面法线的反方向，长度为投影向量的长度
	const FVector SnapVector = -CurrentClimbableSurfaceNormal * ProjectedCharacterToSurface.Length();

	// 将角色沿着这个“吸附”向量移动，使其“吸附”到攀爬表面上
	UpdatedComponent->MoveComponent(
		SnapVector * DeltaTime * MaxClimbSpeed,
		UpdatedComponent->GetComponentQuat(),
		true
	);
}

bool UGeCharacterMovementComp::CheckHasReachedLedge()
{
	// 之后这个30.f可以换成变量，这个值根据不同的模型和动画会有所不同
	FHitResult LedgetHitResult = TraceFromEyeHeight(100.f, 30.f);

	if (!LedgetHitResult.bBlockingHit)
	{
		const FVector WalkableSurfaceTraceStart = LedgetHitResult.TraceEnd;

		const FVector DownVector = -UpdatedComponent->GetUpVector();
		const FVector WalkableSurfaceTraceEnd = WalkableSurfaceTraceStart + DownVector * 100.f;

		FHitResult WalkableSurfaceHitResult =
			DoLineTraceSingleByObject(WalkableSurfaceTraceStart, WalkableSurfaceTraceEnd);

		if (WalkableSurfaceHitResult.bBlockingHit && GetUnRotatedClimbVelocity().Z > 10.f)
		{
			return true;
		}
	}

	return false;
}

void UGeCharacterMovementComp::GetClimbTraceCapsuleSize(float& OutRadius, float& OutHalfHeight) const
{
	if (CharacterOwner && CharacterOwner->GetCapsuleComponent())
	{
		CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleSize(OutRadius, OutHalfHeight);
	}
	else
	{
		OutRadius = 34.f;
		OutHalfHeight = 50.f;
	}

	OutRadius = FMath::Max(1.f, OutRadius - ClimbTraceCapsuleShrink);
	OutHalfHeight = FMath::Max(OutRadius, OutHalfHeight - ClimbTraceCapsuleShrink);
}

EDrawDebugTrace::Type UGeCharacterMovementComp::GetClimbDebugTraceType() const
{
	if (!bShowClimbDebugShape) return EDrawDebugTrace::None;

	return bDrawPersistantClimbDebugShape ? EDrawDebugTrace::Persistent : EDrawDebugTrace::ForOneFrame;
}

ETraceTypeQuery UGeCharacterMovementComp::GetClimbTraceType() const
{
	// Kismet 的 trace 接口要 ETraceTypeQuery，这里按当前配置查表转换（属性里存的是 ECollisionChannel）
	return UEngineTypes::ConvertToTraceType(ClimbableSurfaceCollisionChannel);
}

TArray<FHitResult> UGeCharacterMovementComp::DoClimbCapsuleTraceMulti(const FVector& Start, const FVector& End)
{
	TArray<FHitResult> OutCapsuleTraceHitResults;

	float TraceRadius = 0.f;
	float TraceHalfHeight = 0.f;
	GetClimbTraceCapsuleSize(TraceRadius, TraceHalfHeight);

	UKismetSystemLibrary::CapsuleTraceMulti(
		this,
		Start,
		End,
		TraceRadius,
		TraceHalfHeight,
		GetClimbTraceType(),
		false,
		TArray<AActor*>(),
		GetClimbDebugTraceType(),
		OutCapsuleTraceHitResults,
		false
	);

	return OutCapsuleTraceHitResults;
}

FHitResult UGeCharacterMovementComp::DoClimbLineTraceSingle(const FVector& Start, const FVector& End)
{
	FHitResult OutHit;

	UKismetSystemLibrary::LineTraceSingle(
		this,
		Start,
		End,
		GetClimbTraceType(),
		false,
		TArray<AActor*>(),
		GetClimbDebugTraceType(),
		OutHit,
		false
	);

	return OutHit;
}

FHitResult UGeCharacterMovementComp::DoLineTraceSingleByObject(const FVector& Start, const FVector& End)
{
	FHitResult OutHit;

	// 只给"找脚下地面"用，所以按物体类型查 WorldStatic，跟可不可爬无关
	static const TArray<TEnumAsByte<EObjectTypeQuery>> FloorObjectTypes = {
		UEngineTypes::ConvertToObjectType(ECC_WorldStatic)
	};

	UKismetSystemLibrary::LineTraceSingleForObjects(
		this,
		Start,
		End,
		FloorObjectTypes,
		false,
		TArray<AActor*>(),
		GetClimbDebugTraceType(),
		OutHit,
		false
	);

	return OutHit;
}
