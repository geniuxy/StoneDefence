// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/TDActorBase.h"
#include "TDGridVolume.generated.h"

/** 格子状态位：Free 之外用位标记，方便后面挂「被塔占 / 路径上 / 地形挡」多种原因 */
UENUM()
enum class ETDCellState : uint8
{
	Free = 0,
	Occupied = 1 << 0,
	Blocked = 1 << 1,
};
ENUM_CLASS_FLAGS(ETDCellState)

/**
 * 建造网格：世界坐标 ↔ 格子索引、占用与可建标记、PIE 里画网格和鼠标高亮。
 * 摆进关卡即可，Actor 的 Transform 就是网格原点（格子沿本地 XY 平面排）。
 */
UCLASS()
class GENIUXYTD_API ATDGridVolume : public ATDActorBase
{
	GENERATED_BODY()

public:
	ATDGridVolume();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/**********************************************************************/
	/*                            坐标换算                                */
	/**********************************************************************/

	/** 格子中心点 */
	FVector CellToWorld(const FIntPoint& Cell) const;

	/** 格子左下角（画网格线用） */
	FVector CellToWorldCorner(const FIntPoint& Cell) const;

	/** 世界坐标转格子；落在网格外返回 false */
	bool WorldToCell(const FVector& World, FIntPoint& OutCell) const;

	bool IsInside(const FIntPoint& Cell) const;

	/**********************************************************************/
	/*                            格子状态                                */
	/**********************************************************************/

	/** 越界一律返回 Blocked，调用方不用先判 IsInside */
	ETDCellState GetCellState(const FIntPoint& Cell) const;

	bool CanBuildAt(const FIntPoint& Cell) const;

	void SetCellOccupied(const FIntPoint& Cell, bool bOccupied);

	void SetCellBlocked(const FIntPoint& Cell, bool bBlocked);

	void ResetCells();

	/** 路径压住的格子整批替换：旧的清掉、新的标 Blocked，不影响 PreBlockedCells */
	void SetPathCells(const TArray<FIntPoint>& InCells);

	FORCEINLINE const TArray<FIntPoint>& GetPathCells() const { return PathCells; }

	FORCEINLINE float GetCellSize() const { return CellSize; }
	FORCEINLINE FIntPoint GetGridSize() const { return GridSize; }

protected:
	void EnsureCellData();

	void ApplyPreBlockedCells();

	int32 CellToIndex(const FIntPoint& Cell) const;

	/** 鼠标射线与网格平面求交，取所在格 */
	bool GetHoveredCell(FIntPoint& OutCell) const;

	void DrawDebugGrid() const;

	/** 单格边长（cm） */
	UPROPERTY(EditAnywhere, Category = "TD|Grid", meta = (ClampMin = "10.0"))
	float CellSize = 200.f;

	/** 网格行列数；改尺寸会重建状态数组（已有占用会被清掉） */
	UPROPERTY(EditAnywhere, Category = "TD|Grid")
	FIntPoint GridSize = FIntPoint(10, 10);

	/** PIE 里画网格线和鼠标高亮，纯调试用 */
	UPROPERTY(EditAnywhere, Category = "TD|Debug")
	bool bDrawDebugGrid = true;

	/** 手填的不可建格子，摆关卡时用来让高亮出现红色；路径占用以后由样条自动标 */
	UPROPERTY(EditAnywhere, Category = "TD|Grid")
	TArray<FIntPoint> PreBlockedCells;

	/** 每格状态位，见 ETDCellState */
	UPROPERTY(Transient)
	TArray<uint8> CellStates;

	/** 被路径压住的格子；由路径 Actor 每次重建时整批替换，存在这里才好精确清掉旧标记 */
	UPROPERTY(Transient)
	TArray<FIntPoint> PathCells;

	/** 上一次打屏的鼠标格，用来避免每帧重复打印 */
	FIntPoint LastHoverCell = FIntPoint(-1, -1);
};
