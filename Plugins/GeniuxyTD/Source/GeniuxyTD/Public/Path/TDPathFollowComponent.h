#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TDPathFollowComponent.generated.h"

class ATDPathSpline;

/** 走到路径终点时广播；敌人在这里扣基地血，12.14 的波次用它减存活数 */
DECLARE_MULTICAST_DELEGATE(FOnTDPathFinished);

/**
 * 沿 ATDPathSpline 推进：累计走过的距离，按距离取世界位置和朝向。
 * 距离只在服务器推进并复制，客户端拿它做插值自己摆位置 —— 不复制 Transform，30Hz 的瞬移没法看。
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
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	/**********************************************************************/
	/*                           Path Progress                            */
	/**********************************************************************/
public:
	/** 0..1 的进度：塔的「先打最前」直接比这个值 */
	float GetProgress() const;

	/** 离终点还剩多少路程（cm）：比「谁在前面」用它，归一化进度在路径长度不同时没法比 */
	float GetRemainingDistance() const;

	/**
	 * 走到终点广播。用普通多播（不是 Dynamic）：只有 C++ 派人绑，不需要 UFUNCTION 反射，
	 * 绑定时也不会因为「运行时类里找不到 UFunction」而断言。
	 */
	FOnTDPathFinished OnPathFinished;

	/**********************************************************************/
	/*                          Step & Transform                          */
	/**********************************************************************/
protected:
	/** 没手填就从世界里找第一条路径 */
	void ResolvePath();

	/** 服务器每帧推进距离，到终点广播并停 */
	void AdvanceOnServer(float DeltaTime);

	/** 客户端每帧把显示距离追向复制值，再摆位置 */
	void InterpolateOnClient(float DeltaTime);

	/** 按 Distance 把属主摆到路径上：Z 是「路面 + 胶囊半高」 */
	void ApplyTransform(float DeltaTime, bool bInstantRotation, float Distance);

	/** 属性是唯一速度来源；取不到属性时退回 FallbackSpeed */
	float ResolveSpeed() const;

	/** 转头速度也走属性集（和塔同一个来源）；表里没填就是 0，退回兜底值免得怪完全不转 */
	float ResolveTurnSpeed() const;

	void Finish();

	/**********************************************************************/
	/*                        Components & Tuning                         */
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

	/** 转头速度的兜底值（度/秒）：属性集的 TurnSpeed 为 0 时才用 */
	UPROPERTY(EditAnywhere, Category = "TD|Path", meta = (ClampMin = "0.0"))
	float FallbackTurnSpeed = 540.f;

	/**********************************************************************/
	/*                           Runtime State                            */
	/**********************************************************************/
private:
	/** 已走过的路径距离（cm）：只有服务器推进它，客户端拿到的是复制值 */
	UPROPERTY(Replicated)
	float TraveledDistance = 0.f;

	/** 客户端显示用的距离：追着 TraveledDistance 跑，两者之差就是插值余量 */
	float ClientDistance = 0.f;

	/** BeginPlay 里算好的抬高量：胶囊半高 + HeightOffset */
	float CachedHeightOffset = 0.f;

	bool bFinished = false;
};
