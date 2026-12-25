// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/TDActorBase.h"
#include "TDGridVolume.generated.h"

class APlayerController;
class ATDPathSpline;
class ATDBuildPlatform;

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
public:
	/** 格子中心点 */
	FVector CellToWorld(const FIntPoint& Cell) const;

	/** 格子左下角（画网格线用） */
	FVector CellToWorldCorner(const FIntPoint& Cell) const;

	/** 世界坐标转格子；落在网格外返回 false */
	bool WorldToCell(const FVector& World, FIntPoint& OutCell) const;

	bool IsInside(const FIntPoint& Cell) const;

	/** 网格几何中心（世界坐标）：开局相机摆这儿，不按格子取整 */
	FVector GetGridCenter() const;

	/**********************************************************************/
	/*                            格子状态                                */
	/**********************************************************************/
public:
	/** 越界一律返回 Blocked，调用方不用先判 IsInside */
	ETDCellState GetCellState(const FIntPoint& Cell) const;

	/** 该格有没有建造台（平台在 BeginPlay 才登记，游戏跑起来后才准） */
	bool HasPlatformAt(const FIntPoint& Cell) const;

	/**
	 * 这格能不能建塔 —— 越界 / 路面 / 已有塔 / 没台子都在这里判，调用方别再自己拼一遍。
	 * OutReason 只给调试提示用，传不传都行。
	 */
	bool CanBuildAt(const FIntPoint& Cell, FString* OutReason = nullptr) const;

	void SetCellOccupied(const FIntPoint& Cell, bool bOccupied);

	void SetCellBlocked(const FIntPoint& Cell, bool bBlocked);

	/**********************************************************************/
	/*                            路径占用                                */
	/**********************************************************************/
public:
	/** 路径登记进网格：之后网格重建（改 GridSize）会自己回头重算，不用路径再管 */
	void RegisterPath(ATDPathSpline* Path);

	/** 重算所有路径的占用并集 */
	void RebuildPathCells();

	/**********************************************************************/
	/*                            高台高度                                */
	/**********************************************************************/
public:
	/** 高台登记进网格：查这一格台面高度的时候要问它 */
	void RegisterPlatform(ATDBuildPlatform* Platform);

	/** 该格最高的台面世界高度；这一格没高台就返回网格平面高度 */
	float GetSurfaceZ(const FIntPoint& Cell);

	/** 格子中心的世界坐标，Z 已经抬到该格台面，塔直接放这儿 */
	FVector GetCellBuildLocation(const FIntPoint& Cell);

	/**********************************************************************/
	/*                           光标与高亮                               */
	/**********************************************************************/
public:
	/**
	 * 光标下的格子；没有光标 / 视线与网格平面平行 / 落在网格外都返回 false。
	 * CursorOwner = 按谁的光标算（放置 / 选塔由控制器传自己）；不传就取本机的第一个本地玩家。
	 * 不能拿 GetFirstPlayerController：联机 listen server 里它可能是别的客户端的服务器侧 PC，没有本机光标。
	 */
	bool GetCellUnderCursor(FIntPoint& OutCell, const APlayerController* CursorOwner = nullptr) const;

	/** 放置流程接管高亮时关掉网格自带的悬停块，免得和 Ghost 的方块叠在一起 */
	void SetHoverMarkerEnabled(bool bEnabled);

	/**********************************************************************/
	/*                            数据访问                                */
	/**********************************************************************/
public:
	FORCEINLINE int32 GetPathCellCount() const { return PathCells.Num(); }
	FORCEINLINE float GetCellSize() const { return CellSize; }
	FORCEINLINE FIntPoint GetGridSize() const { return GridSize; }

	/**********************************************************************/
	/*                            状态重建                                */
	/**********************************************************************/
private:
	/** 状态数组重置成 Free，然后把 PreBlocked 和路径占用重放一遍 */
	void RebuildCellStates();

	void ApplyPreBlockedCells();

	/**********************************************************************/
	/*                          索引与位操作                              */
	/**********************************************************************/
private:
	/** 按格子索引改一个状态位，越界直接忽略 */
	void SetCellFlag(const FIntPoint& Cell, ETDCellState Flag, bool bEnabled);

	int32 CellToIndex(const FIntPoint& Cell) const;

	/**********************************************************************/
	/*                            调试绘制                                */
	/**********************************************************************/
private:
	void DrawDebugGrid() const;

	/**********************************************************************/
	/*                              属性                                  */
	/**********************************************************************/
private:
	/** 关掉就退回「任何空格都能建」，做陷阱/路障塔时会用到 */
	UPROPERTY(EditAnywhere, Category = "TD|Grid")
	bool bRequirePlatformToBuild = true;

	/** 单格边长（cm） */
	UPROPERTY(EditAnywhere, Category = "TD|Grid", meta = (ClampMin = "10.0"))
	float CellSize = 200.f;

	/** 网格行列数；改尺寸会重建状态数组 */
	UPROPERTY(EditAnywhere, Category = "TD|Grid")
	FIntPoint GridSize = FIntPoint(10, 10);

	/** PIE 里画网格线和鼠标高亮，纯调试用 */
	UPROPERTY(EditAnywhere, Category = "TD|Debug")
	bool bDrawDebugGrid = true;

	/** 鼠标悬停高亮块开关，放置流程会临时关掉它接管高亮 */
	UPROPERTY(Transient)
	bool bDrawHoverMarker = true;

	/** 手填的不可建格子（地形/装饰用）；路面占用由路径自己标，不用填这里 */
	UPROPERTY(EditAnywhere, Category = "TD|Grid")
	TArray<FIntPoint> PreBlockedCells;

	/** 每格状态位，见 ETDCellState */
	UPROPERTY(Transient)
	TArray<uint8> CellStates;

	/** 所有路径占用的并集；留一份才好精确清掉旧标记 */
	UPROPERTY(Transient)
	TArray<FIntPoint> PathCells;

	/** 登记过的路径；弱引用，路径删了自动跳过 */
	TArray<TWeakObjectPtr<ATDPathSpline>> RegisteredPaths;

	/** 登记过的高台；弱引用，删了自动跳过 */
	TArray<TWeakObjectPtr<ATDBuildPlatform>> Platforms;

	/** 上一次打屏的鼠标格，用来避免每帧重复打印 */
	FIntPoint LastHoverCell = FIntPoint::NoneValue;
};
