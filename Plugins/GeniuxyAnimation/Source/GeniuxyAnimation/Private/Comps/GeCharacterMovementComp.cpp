// Fill out your copyright notice in the Description page of Project Settings.


#include "Comps/GeCharacterMovementComp.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "GeniuxyAnimationType.h"
#include "Components/CapsuleComponent.h"
#include "Comps/Locomotions/GeLocomotionComponent.h"
#include "GameFramework/Character.h"
#include "GeniuxyDebugHelper.h"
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
	const FVector StartOffset = UpdatedComponent->GetForwardVector() * 30.f;
	const FVector Start = UpdatedComponent->GetComponentLocation() + StartOffset;
	const FVector End = Start + UpdatedComponent->GetForwardVector();

	const TArray<FHitResult> HitResults = DoCapsuleTraceMultiByObject(Start, End);

	// 只留「爬得动」的面：ClimbableSurfaceTraceTypes 是按物体类型筛的，而墙和地通常都是 WorldStatic，
	// 选不掉地面。探针胶囊比身体粗、半高通常也不小，人快落地时地面就会进结果；它的 Up 法线一混进
	// ProcessClimbableSurfaceInfo 的平均值，CheckShouldStopClimbing 的夹角就会从 ~90° 掉到 ~45°
	// （一面墙 + 一块地），人在离地还有一段距离时就被判成「贴的是可走地面」提前退出攀爬。
	// 所以能走人的面（法线相对 Up 的坡度 ≤ 可走坡度）不算攀爬面。只影响攀爬结果，不影响碰撞。
	const float WalkableZ = GetWalkableFloorZ();

	ClimbableSurfacesTracedResults.Reset();

	for (const FHitResult& HitResult : HitResults)
	{
		const bool bWalkableSurface =
			FVector::DotProduct(HitResult.ImpactNormal, FVector::UpVector) >= WalkableZ;

		if (bWalkableSurface) continue;

		ClimbableSurfacesTracedResults.Add(HitResult);
	}

	if (bDebugClimb && CharacterOwner && CharacterOwner->IsLocallyControlled())
	{
		Debug::Print(
			FString::Printf(
				TEXT("[Climb.Trace] 命中=%d 可爬=%d（差值就是被滤掉的可走面，比如地面）"),
				HitResults.Num(),
				ClimbableSurfacesTracedResults.Num()),
			TEXT("Climb.Trace"),
			0.f,
			ClimbableSurfacesTracedResults.IsEmpty() ? FColor::Orange : FColor::Cyan);
	}

	return !ClimbableSurfacesTracedResults.IsEmpty();
}

FHitResult UGeCharacterMovementComp::TraceFromEyeHeight(
	float TraceDistance, float TraceStartOffset, bool bShowDebugShape, bool bDrawPersistantShapes)
{
	const FVector ComponentLocation = UpdatedComponent->GetComponentLocation();
	// 这里获取眼睛位置要用CharacterOwner->BaseEyeHeight
	const FVector EyeHeightOffset =
		UpdatedComponent->GetUpVector() * (CharacterOwner->BaseEyeHeight + TraceStartOffset);

	const FVector Start = ComponentLocation + EyeHeightOffset;
	const FVector End = Start + UpdatedComponent->GetForwardVector() * TraceDistance;

	return DoLineTraceSingleByObject(Start, End, bShowDebugShape, bDrawPersistantShapes);
}

void UGeCharacterMovementComp::ProcessClimbableSurfaceInfo()
{
	CurrentClimbableSurfaceLocation = FVector::ZeroVector;
	CurrentClimbableSurfaceNormal = FVector::ZeroVector;

	if (ClimbableSurfacesTracedResults.IsEmpty()) return;

	// 结果里只剩「可爬的面」了：地面/可走斜面在 TraceClimbableSurfaces 里就被滤掉了，
	// 所以这里可以直接平均，不用再判法线。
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

	// 用 CMC 自己的落地检测，而不是拿探墙那根大胶囊去探地（那根本来就不是为地面调的）：
	//   - FindFloor 走的是角色胶囊自己的碰撞通道，不挑 ClimbableSurfaceTraceTypes
	//     （地面没配进那个数组的话，原来的写法永远探不到地）；
	//   - IsWalkableFloor() 自带 WalkableFloorZ（默认 cos44.76°）的坡度判定，
	//     不用再拿 FVector::Parallel（默认容差只有 1°，地面稍微斜一点就判不过）；
	//   - GetDistanceToFloor() 量的是「脚底到地面」的真实距离，判断的才是脚下这块地。
	FFindFloorResult FloorResult;
	FindFloor(UpdatedComponent->GetComponentLocation(), FloorResult, /*bCanUseCachedLocation=*/false);

	const bool bFloorCloseEnough =
		FloorResult.IsWalkableFloor() && FloorResult.GetDistanceToFloor() <= ClimbFloorReachedDistance;

	// 脚下有地面还不够：起攀是「站在地上按空格」开始的，脚下本来就有地面，
	// 不加「玩家在往下爬」这个条件，起攀那一帧就会把自己判成到底。
	const bool bWantsDown = WantsToClimbDown();

	if (bDebugClimb && CharacterOwner->IsLocallyControlled())
	{
		Debug::Print(
			FString::Printf(
				TEXT("[Climb.Floor] 可行走地面=%d 地距=%.1f 想往下=%d 加速度Z=%.1f 速度Z=%.1f"),
				FloorResult.IsWalkableFloor() ? 1 : 0,
				FloorResult.GetDistanceToFloor(),
				bWantsDown ? 1 : 0,
				GetCurrentAcceleration().Z,
				GetUnRotatedClimbVelocity().Z),
			TEXT("Climb.Floor"),
			0.f,
			(bFloorCloseEnough && bWantsDown) ? FColor::Green : FColor::Cyan);
	}

	if (!bFloorCloseEnough)
	{
		return false;
	}

	// 玩家在往下爬，或者真的已经在往下滑了，都算到底
	return bWantsDown || GetUnRotatedClimbVelocity().Z < -10.f;
}

bool UGeCharacterMovementComp::WantsToClimbDown() const
{
	if (!UpdatedComponent) return false;

	// 用 GetCurrentAcceleration() 而不是 Velocity / GetPendingInputVector()：
	// Acceleration 是 CMC 每帧按输入算好的（PerformMovement 之前就填好），
	// 被地面挡住位移也不会清零；PendingInputVector 会被消费成 0，和 tick 顺序绑在一起。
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
	FHitResult LedgetHitResult = TraceFromEyeHeight(100.f, 50.f);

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

TArray<FHitResult> UGeCharacterMovementComp::DoCapsuleTraceMultiByObject(
	const FVector& Start, const FVector& End, bool bShowDebugShape, bool bDrawPersistantShapes)
{
	TArray<FHitResult> OutCapsuleTraceHitResults;

	EDrawDebugTrace::Type DebugTraceType = EDrawDebugTrace::None;

	if (bShowDebugShape)
	{
		DebugTraceType = EDrawDebugTrace::ForOneFrame;

		if (bDrawPersistantShapes)
		{
			DebugTraceType = EDrawDebugTrace::Persistent;
		}
	}

	UKismetSystemLibrary::CapsuleTraceMultiForObjects(
		this,
		Start,
		End,
		ClimbCapsuleTraceRadius,
		ClimbCapsuleTraceHalfHeight,
		ClimbableSurfaceTraceTypes,
		false,
		TArray<AActor*>(),
		DebugTraceType,
		OutCapsuleTraceHitResults,
		false
	);

	return OutCapsuleTraceHitResults;
}

FHitResult UGeCharacterMovementComp::DoLineTraceSingleByObject(
	const FVector& Start, const FVector& End, bool bShowDebugShape, bool bDrawPersistantShapes)
{
	FHitResult OutHit;

	EDrawDebugTrace::Type DebugTraceType = EDrawDebugTrace::None;

	if (bShowDebugShape)
	{
		DebugTraceType = EDrawDebugTrace::ForOneFrame;

		if (bDrawPersistantShapes)
		{
			DebugTraceType = EDrawDebugTrace::Persistent;
		}
	}

	UKismetSystemLibrary::LineTraceSingleForObjects(
		this,
		Start,
		End,
		ClimbableSurfaceTraceTypes,
		false,
		TArray<AActor*>(),
		DebugTraceType,
		OutHit,
		false
	);

	return OutHit;
}
