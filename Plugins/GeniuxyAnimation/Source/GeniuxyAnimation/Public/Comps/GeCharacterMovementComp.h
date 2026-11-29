// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "GameFramework/CharacterMovementComponent.h"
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

	bool TraceClimbableSurfaces();

	FHitResult TraceFromEyeHeight(
		float TraceDistance,
		float TraceStartOffset = 0.f,
		bool bShowDebugShape = false,
		bool bDrawPersistantShapes = false
	);

protected:
	virtual void PhysClimb(float DeltaTime, int32 Iterations);

	void ProcessClimbableSurfaceInfo();

	bool CheckShouldStopClimbing();

	bool CheckHasReachedFloor();

	/**
	 * 玩家当前是不是在「往墙下爬」。
	 *
	 * 为什么不能用 Velocity 判断：PhysClimb 末尾会把 Velocity 改写成
	 * 「本帧真实位移 / DeltaTime」，只要胶囊被地面顶住，每帧算出来的只有
	 * MaxClimbAcceleration * DeltaTime（60fps、300 时 ≈ 5 cm/s）就当场被清零，
	 * 永远够不到 -10 这种阈值。Acceleration 是 CMC 每帧按输入算出来的
	 * （ControlledCharacterMove -> ScaleInputAcceleration），碰撞挡住位移也不会清零。
	 */
	bool WantsToClimbDown() const;

	void StopClimbing();

	FQuat GetClimbRotation(float DeltaTime);

	FVector GetUnRotatedClimbVelocity() const;

	void SnapMovementToClimbableSurfaces(float DeltaTime);

	bool CheckHasReachedLedge();

	TArray<FHitResult> DoCapsuleTraceMultiByObject(
		const FVector& Start,
		const FVector& End,
		bool bShowDebugShape = false,
		bool bDrawPersistantShapes = false
	);

	FHitResult DoLineTraceSingleByObject(
		const FVector& Start,
		const FVector& End,
		bool bShowDebugShape = false,
		bool bDrawPersistantShapes = false
	);

protected:
	TArray<FHitResult> ClimbableSurfacesTracedResults;

	FVector CurrentClimbableSurfaceLocation;
	FVector CurrentClimbableSurfaceNormal;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing")
	TArray<TEnumAsByte<EObjectTypeQuery>> ClimbableSurfaceTraceTypes;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing")
	float ClimbCapsuleTraceRadius = 35.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing")
	float ClimbCapsuleTraceHalfHeight = 50.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing")
	float MaxBreakClimbDeceleration = 400.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing")
	float MaxClimbSpeed = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing")
	float MaxClimbAcceleration = 300.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing")
	UAnimMontage* IdleToClimbMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing")
	UAnimMontage* ClimbToTopMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing")
	float ClimbDownWalkableSurfaceTraceOffset = 50.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing")
	float ClimbDownLedgeTraceOffset = 100.f;

	/**
	 * 判定「已经爬到地面」的距离（cm）：脚底到这个距离内的**可行走**地面就算到底、退出攀爬。
	 *
	 * 这个阈值必须小：太大 = 人还挂在墙上就被判成到底、提前掉下来；
	 * 太小 = 已经站到地上也不判到底（会卡在攀爬模式里按向下没反应）。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Climbing", meta = (ClampMin = "0.0"))
	float ClimbFloorReachedDistance = 10.f;

	/** 打开后攀爬期间每帧打一行落地判定（屏幕 + 日志，同键原地刷新），用来查「为什么没退出攀爬」 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character Movement: Climbing|Debug")
	bool bDebugClimb = false;

public:
	/** 当前攀爬墙面的法线（朝角色这一侧）。只在攀爬模式期间有效，其它时候是零向量 */
	FORCEINLINE FVector GetClimbableSurfaceNormal() const { return CurrentClimbableSurfaceNormal; }
};
