#pragma once

#include "CoreMinimal.h"
#include "Characters/Enemies/TDEnemyBase.h"
#include "TDEnemyFlying.generated.h"

/**
 * 飞行敌人：不走样条，从出生点直线飞到路径终点（基地）。
 *
 * 「飞」和「沿路走」是两种移动，所以它自己算位移：服务器推进 `TraveledDistance`（复制值），
 * 客户端按复制值插值 —— 和 `UTDPathFollowComponent` 一个套路，不复制 Transform。
 * 数值（血 / 移速 / 赏金）仍在 `DT_EnemyBaseStats`，`BaseFlySpeed` 这轮不用。
 */
UCLASS()
class GENIUXYTD_API ATDEnemyFlying : public ATDEnemyBase
{
	GENERATED_BODY()

public:
	ATDEnemyFlying(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/**********************************************************************/
	/*                          Flight Segment                            */
	/**********************************************************************/
protected:
	/** 出生点 → 路径终点算直线段；两端各自算，不复制 */
	void ResolveFlightSegment();

	/** 按已飞距离摆位置（两端共用） */
	void ApplyFlightLocation(float Distance);

	/**********************************************************************/
	/*                            Advance                                 */
	/**********************************************************************/
protected:
	/** 服务器推进距离，到终点走基类的到站结算 */
	void AdvanceOnServer(float DeltaSeconds);

	/** 客户端把显示距离追向复制值 */
	void InterpolateOnClient(float DeltaSeconds);

	void FinishFlight();

	/**********************************************************************/
	/*                             Tuning                                 */
	/**********************************************************************/
protected:
	/** 飞行高度（cm）：在出生高度上再抬高多少，视觉上从怪群头顶飞过 */
	UPROPERTY(EditAnywhere, Category = "TD|Flying", meta = (ClampMin = "0.0"))
	float FlyHeight = 250.f;

	/**********************************************************************/
	/*                          Runtime State                             */
	/**********************************************************************/
private:
	/** 已飞距离（cm）：只有服务器推进，客户端拿到的是复制值 */
	UPROPERTY(Replicated)
	float TraveledDistance = 0.f;

	/** 客户端显示距离：追着 TraveledDistance 跑，差值就是插值余量 */
	float ClientDistance = 0.f;

	FVector FlightStart = FVector::ZeroVector;
	FVector FlightEnd = FVector::ZeroVector;
	float TotalDistance = 0.f;

	/** 没有路径 / 已经到站：都不许再推进 */
	bool bSegmentValid = false;
	bool bFlightFinished = false;
};
