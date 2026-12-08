#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TDPathFollowComponent.generated.h"

class ATDPathSpline;

/** 走到路径终点时广播；敌人在这里扣基地血，12.14 的波次用它减存活数 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTDPathFinished);

/**
 * 沿 ATDPathSpline 推进：自己累计走过的距离，按距离取世界位置和朝向。
 * 速度只认属主属性集里的 MoveSpeed（减速 GE 改完下一帧就生效），不碰 CharacterMovement 的 Velocity，
 * 也不吃重力 —— 路径高度已经把地形算进去了。
 */
UCLASS(ClassGroup = (TD), meta = (BlueprintSpawnableComponent))
class GENIUXYTD_API UTDPathFollowComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTDPathFollowComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(
		float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction
	) override;

	/**********************************************************************/
	/*                            路径推进                                */
	/**********************************************************************/
public:
	/** 从头再走一遍 */
	UFUNCTION(BlueprintCallable, Category = "TD|Path")
	void Restart();

	/** 0..1 的进度：12.11 的「最前」索敌直接比这个值 */
	UFUNCTION(BlueprintPure, Category = "TD|Path")
	float GetProgress() const;

	UFUNCTION(BlueprintPure, Category = "TD|Path")
	float GetTraveledDistance() const { return TraveledDistance; }

	UFUNCTION(BlueprintPure, Category = "TD|Path")
	bool HasFinished() const { return bFinished; }

	UPROPERTY(BlueprintAssignable, Category = "TD|Path")
	FOnTDPathFinished OnPathFinished;

	/**********************************************************************/
	/*                            内部实现                                */
	/**********************************************************************/
protected:
	/** 没手填就从世界里找第一条路径 */
	void ResolvePath();

	/** 按当前距离把属主摆到路径上：Z 是「路面 + 胶囊半高」 */
	void ApplyTransform(float DeltaTime, bool bInstantRotation);

	/** 属性是唯一速度来源；取不到属性时退回 FallbackSpeed */
	float ResolveSpeed() const;

	void Finish();

	/**********************************************************************/
	/*                         组件与设计参数                             */
	/**********************************************************************/
protected:
	/** 留空 = 自动用关卡里第一条路径 */
	UPROPERTY(EditAnywhere, Category = "TD|Path")
	TObjectPtr<ATDPathSpline> Path;

	/** 起点偏移（cm）：同一波怪要错开出生时用 */
	UPROPERTY(EditAnywhere, Category = "TD|Path", meta = (ClampMin = "0.0"))
	float StartDistance = 0.f;

	/** 属主没有 MoveSpeed 属性时的兜底速度（cm/s） */
	UPROPERTY(EditAnywhere, Category = "TD|Path", meta = (ClampMin = "0.0"))
	float FallbackSpeed = 300.f;

	/** 样条画在地面上、角色原点在胶囊中心，所以要自动抬半个胶囊高 */
	UPROPERTY(EditAnywhere, Category = "TD|Path")
	bool bAutoHeightFromOwner = true;

	/** 额外高度（cm）：关掉 bAutoHeightFromOwner 时这就是唯一的高度来源 */
	UPROPERTY(EditAnywhere, Category = "TD|Path")
	float HeightOffset = 0.f;

	/** 转头速度（度/秒） */
	UPROPERTY(EditAnywhere, Category = "TD|Path", meta = (ClampMin = "0.0"))
	float TurnSpeed = 540.f;

	/**********************************************************************/
	/*                           运行时状态                               */
	/**********************************************************************/
private:
	/** 已走过的路径距离（cm） */
	float TraveledDistance = 0.f;

	/** BeginPlay 里算好的抬高量：胶囊半高 + HeightOffset */
	float CachedHeightOffset = 0.f;

	bool bFinished = false;
};
