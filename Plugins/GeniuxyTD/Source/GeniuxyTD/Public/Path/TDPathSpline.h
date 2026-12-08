// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/TDActorBase.h"
#include "TDPathSpline.generated.h"

class USplineComponent;
class ATDGridVolume;

/**
 * 敌人行进路径：起点到终点，按距离取世界坐标。
 * 两种摆法：①填格子序号（推荐，配了 Grid 就用这个）②不填格子时退回手拖样条点。
 */
UCLASS()
class GENIUXYTD_API ATDPathSpline : public ATDActorBase
{
	GENERATED_BODY()

public:
	ATDPathSpline();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	USplineComponent* GetSpline() const { return Spline; }

	/** 关卡里第一条路径；敌人推进组件、调试假人、调试刷怪都靠它，别各自写一遍遍历 */
	static ATDPathSpline* FindFirstInWorld(const UObject* WorldContext);

	/** 路径总长（cm），样条没点时是 0 */
	UFUNCTION(BlueprintPure, Category = "TD|Path")
	float GetPathLength() const;

	/** 按距离取世界坐标；越界自动夹到首尾 */
	UFUNCTION(BlueprintPure, Category = "TD|Path")
	FVector GetLocationAtDistance(float InDistance) const;

	/** 按距离取世界朝向，敌人/投射物贴路径转向用 */
	UFUNCTION(BlueprintPure, Category = "TD|Path")
	FRotator GetRotationAtDistance(float InDistance) const;

	/** 距离夹进 [0, 总长]：沿路径推进的单位都先过这一手，走过头就停在终点 */
	float ClampDistance(float InDistance) const;

	/** 按 WaypointCells 重建样条；改格子数组会自动调，也可在 Details 里点按钮重来 */
	UFUNCTION(CallInEditor, Category = "TD")
	void RebuildFromCells();

	/** 把路径压住的格子塞进 OutCells（网格重排后靠这个重算）；自己不碰网格状态 */
	void CollectBlockedCells(TArray<FIntPoint>& OutCells) const;

protected:
	virtual void BeginPlay() override;

	/** 配了 Grid 且至少 2 个格子，才走格子路径 */
	bool IsGridPath() const;

	/** 把自己登记进网格，让网格重算占用 */
	void MarkPathBlockedCells();

	/** PIE 里画路径线，并每隔 DebugSampleInterval 打一个带距离/坐标的采样点 */
	void DrawDebugPath() const;

	/** 直线段之间插二次贝塞尔倒角，避免 90° 急转 */
	void AddRoundedCorner(const FVector& Prev, const FVector& Corner, const FVector& Next);

	UPROPERTY(VisibleAnywhere, Category = "TD|Path")
	TObjectPtr<USplineComponent> Spline;

	/** 格子来源；不填就还按手拖样条点走 */
	UPROPERTY(EditInstanceOnly, Category = "TD|Path")
	TObjectPtr<ATDGridVolume> Grid;

	/** 起点格 → 每个弯 → 终点格，填 Grid 的格子索引 (X,Y) 即可 */
	UPROPERTY(EditAnywhere, Category = "TD|Path")
	TArray<FIntPoint> WaypointCells;

	/** 拐角倒角半径（cm），0 = 直角；会被相邻段长度的一半压住 */
	UPROPERTY(EditAnywhere, Category = "TD|Path", meta = (ClampMin = "0.0"))
	float CornerRadius = 100.f;

	/** 路径相对格子中心的高度偏移（cm），地面是 0 就不用动 */
	UPROPERTY(EditAnywhere, Category = "TD|Path")
	float PathHeightOffset = 0.f;

	UPROPERTY(EditAnywhere, Category = "TD|Path")
	bool bDrawDebugPath = true;

	/** 路径压过的格子自动标成不可建，塔放不上去 */
	UPROPERTY(EditAnywhere, Category = "TD|Path")
	bool bBlockCellsUnderPath = true;

	/** 调试采样间距（cm） */
	UPROPERTY(EditAnywhere, Category = "TD|Path", meta = (ClampMin = "50.0"))
	float DebugSampleInterval = 500.f;
};
