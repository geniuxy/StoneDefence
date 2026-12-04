// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Types/GeniuxyCommonMacro.h"
#include "GeCharacterMovementComp.generated.h"

class UAbilitySystemComponent;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class GENIUXYANIMATION_API UGeCharacterMovementComp : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UGeCharacterMovementComp();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void TickComponent(
		float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction
	) override;

protected:
	virtual void PhysCustom(float DeltaTime, int32 Iterations) override;

	virtual void OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode) override;

	/** 保留的原本攀爬前的OrientRotationToMovement状态 */
	bool bSavedOrientRotationToMovement = true;

	/** 攀爬前记下的胶囊半高（BeginPlay 里初始化；为 0 表示还没记过，退出攀爬时不要拿它恢复） */
	float CachedCapsuleHalfHeight = 0.f;

	virtual FVector ConstrainAnimRootMotionVelocity(
		const FVector& RootMotionVelocity,
		const FVector& CurrentVelocity
	) const override;

	UPROPERTY()
	UAnimInstance* OwningPlayerAnimInstance;
	/**********************************************************************/
	/*                               GAS                                  */
	/**********************************************************************/
protected:
	UPROPERTY()
	UAbilitySystemComponent* OwnerASC;

private:
	void BindGASChangeDelegates();
	void UnbindGASChangeDelegates();

	FDelegateHandle ClimbEndEventHandle;
	void HandleClimbEndEvent(FGameplayTag GameplayTag, const FGameplayEventData* GameplayEventData);

	/**********************************************************************/
	/*                          Speed / Accel                             */
	/**********************************************************************/
public:
	/**
	 * 让 MaxClimbSpeed / MaxClimbAcceleration / MaxBreakClimbDeceleration 真正生效。
	 *
	 * 为什么必须覆盖：PhysClimb 里那两句引擎调用读的是虚函数，不是这几个 UPROPERTY ——
	 *   - CalcVelocity()        → GetMaxSpeed()（速度上限）、GetMaxAcceleration()（加速上限）
	 *   - ScaleInputAcceleration → GetMaxAcceleration()（输入 → Acceleration 的放大倍数）
	 * 不覆盖的话，攀爬用的还是 MaxWalkSpeed / MaxAcceleration（走路那套）。
	 */
	virtual float GetMaxSpeed() const override;
	virtual float GetMaxAcceleration() const override;
	virtual float GetMaxBrakingDeceleration() const override;

	/**********************************************************************/
	/*                               Climb                                */
	/**********************************************************************/
protected:
	bool IsClimbing() const;

public:
	bool CanStartClimbing();
	bool CanClimbDownLedge();
	bool CanStartVaulting(FVector& OutVaultStartPosition, FVector& OutVaultLandPosition);

	bool TraceClimbableSurfaces();

	FHitResult TraceFromEyeHeight(float TraceDistance, float TraceStartOffset = 0.f);

protected:
	virtual void PhysClimb(float DeltaTime, int32 Iterations);

	void ProcessClimbableSurfaceInfo();

	bool CheckShouldStopClimbing();

	bool CheckHasReachedFloor();

	/** 玩家是否在往下爬。不用 Velocity：贴地时 PhysClimb 每帧会把速度改写清零，永远测不到。 */
	bool WantsToClimbDown() const;

	void StopClimbing();

	FQuat GetClimbRotation(float DeltaTime);

	FVector GetUnRotatedClimbVelocity() const;

	void SnapMovementToClimbableSurfaces(float DeltaTime);

	bool CheckHasReachedLedge();

	/** 取探墙胶囊的尺寸：跟随角色自身胶囊（攀爬中半高会被改成 50），比身体小一点点 */
	void GetClimbTraceCapsuleSize(float& OutRadius, float& OutHalfHeight) const;

	/** 三个 trace 共用的调试绘制模式，由下面两个开关决定 */
	EDrawDebugTrace::Type GetClimbDebugTraceType() const;

	/** 把 ClimbableSurfaceCollisionChannel 转成 Kismet trace 要的 ETraceTypeQuery */
	ETraceTypeQuery GetClimbTraceType() const;

	/** 探墙：走 ClimbableSurfaceCollisionChannel，只有标记过的表面才算可攀爬 */
	TArray<FHitResult> DoClimbCapsuleTraceMulti(const FVector& Start, const FVector& End);

	/** 找墙/找顶：同样走 ClimbableSurfaceCollisionChannel */
	FHitResult DoClimbLineTraceSingle(const FVector& Start, const FVector& End);

	/** 找地面：按物体类型（WorldStatic）查，和「可不可爬」无关 */
	FHitResult DoLineTraceSingleByObject(const FVector& Start, const FVector& End);

protected:
	TArray<FHitResult> ClimbableSurfacesTracedResults;

	FVector CurrentClimbableSurfaceLocation;
	FVector CurrentClimbableSurfaceNormal;

protected:
	/**
	 * 探墙/找墙用的通道（默认 ECC_Climbable）：墙设 Block，其它保持 Ignore。
	 * 调用 trace 时用 UEngineTypes::ConvertToTraceType 转成 Trace 类型，不用关心 TraceTypeQuery 序号。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing")
	TEnumAsByte<ECollisionChannel> ClimbableSurfaceCollisionChannel = ECC_Climbable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing")
	float MaxBreakClimbDeceleration = 400.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing")
	float MaxClimbSpeed = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing")
	float MaxClimbAcceleration = 300.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing")
	float ClimbDownWalkableSurfaceTraceOffset = 20.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing")
	float ClimbDownLedgeTraceOffset = 40.f;

	/** 脚底到这个距离（cm）内有可行走地面就算到底。太大=还在墙上就掉下去，太小=站在地上也不判到底。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing", meta = (ClampMin = "0.0"))
	float ClimbFloorReachedDistance = 10.f;

	/** 攀爬的三个 trace（探墙 / 找墙 / 找地面）是否画出调试形状 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing|Debug")
	bool bShowClimbDebugShape = false;

	/** 调试形状是否常驻；关掉时只画一帧 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing|Debug")
	bool bDrawPersistantClimbDebugShape = false;

public:
	/** 当前攀爬墙面的法线（朝角色这一侧）。只在攀爬模式期间有效，其它时候是零向量 */
	FORCEINLINE FVector GetClimbableSurfaceNormal() const { return CurrentClimbableSurfaceNormal; }
};
