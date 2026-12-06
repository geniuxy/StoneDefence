#include "Grid/TDGridVolume.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Utils/GeDebugHelper.h"

ATDGridVolume::ATDGridVolume()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ATDGridVolume::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// 编辑器里改 GridSize 要立刻重建，不然状态数组和显示的格子对不上
	ResetCells();
	ApplyPreBlockedCells();
}

void ATDGridVolume::BeginPlay()
{
	Super::BeginPlay();

	EnsureCellData();
	ApplyPreBlockedCells();
}

void ATDGridVolume::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

#if ENABLE_DRAW_DEBUG
	if (!bDrawDebugGrid)
	{
		return;
	}

	DrawDebugGrid();

	FIntPoint HoverCell;
	if (!GetHoveredCell(HoverCell))
	{
		LastHoverCell = FIntPoint(-1, -1);
		return;
	}

	const bool bCanBuild = CanBuildAt(HoverCell);
	const FColor Color = bCanBuild ? FColor::Green : FColor::Red;

	DrawDebugSolidBox(
		GetWorld(),
		CellToWorld(HoverCell),
		FVector(CellSize * 0.45f, CellSize * 0.45f, 4.f),
		GetActorQuat(),
		Color,
		false,
		0.f);

	// 只在换格时打屏，每帧打会把日志刷满
	if (HoverCell != LastHoverCell)
	{
		LastHoverCell = HoverCell;
		Debug::Print(
			FString::Printf(TEXT("[Grid] 格 (%d,%d) %s"), HoverCell.X, HoverCell.Y, bCanBuild ? TEXT("可建") : TEXT("不可建")),
			TEXT("Grid.Hover"),
			3.f,
			Color);
	}
#endif
}

/**********************************************************************/
/*                            坐标换算                                */
/**********************************************************************/

FVector ATDGridVolume::CellToWorld(const FIntPoint& Cell) const
{
	return GetActorTransform().TransformPosition(
		FVector((Cell.X + 0.5f) * CellSize, (Cell.Y + 0.5f) * CellSize, 0.f));
}

FVector ATDGridVolume::CellToWorldCorner(const FIntPoint& Cell) const
{
	return GetActorTransform().TransformPosition(FVector(Cell.X * CellSize, Cell.Y * CellSize, 0.f));
}

bool ATDGridVolume::WorldToCell(const FVector& World, FIntPoint& OutCell) const
{
	if (CellSize <= KINDA_SMALL_NUMBER)
	{
		return false;
	}

	// 转本地再除格宽，这样网格整体旋转/缩放也成立
	const FVector Local = GetActorTransform().InverseTransformPosition(World);
	const FIntPoint Cell(FMath::FloorToInt(Local.X / CellSize), FMath::FloorToInt(Local.Y / CellSize));
	if (!IsInside(Cell))
	{
		return false;
	}

	OutCell = Cell;
	return true;
}

bool ATDGridVolume::IsInside(const FIntPoint& Cell) const
{
	return Cell.X >= 0 && Cell.Y >= 0 && Cell.X < GridSize.X && Cell.Y < GridSize.Y;
}

/**********************************************************************/
/*                            格子状态                                */
/**********************************************************************/

ETDCellState ATDGridVolume::GetCellState(const FIntPoint& Cell) const
{
	const int32 Index = CellToIndex(Cell);
	if (!CellStates.IsValidIndex(Index))
	{
		return ETDCellState::Blocked;
	}

	return static_cast<ETDCellState>(CellStates[Index]);
}

bool ATDGridVolume::CanBuildAt(const FIntPoint& Cell) const
{
	return GetCellState(Cell) == ETDCellState::Free;
}

void ATDGridVolume::SetCellOccupied(const FIntPoint& Cell, bool bOccupied)
{
	const int32 Index = CellToIndex(Cell);
	if (!CellStates.IsValidIndex(Index))
	{
		return;
	}

	const uint8 Flag = static_cast<uint8>(ETDCellState::Occupied);
	CellStates[Index] = bOccupied ? (CellStates[Index] | Flag) : (CellStates[Index] & ~Flag);
}

void ATDGridVolume::SetCellBlocked(const FIntPoint& Cell, bool bBlocked)
{
	const int32 Index = CellToIndex(Cell);
	if (!CellStates.IsValidIndex(Index))
	{
		return;
	}

	const uint8 Flag = static_cast<uint8>(ETDCellState::Blocked);
	CellStates[Index] = bBlocked ? (CellStates[Index] | Flag) : (CellStates[Index] & ~Flag);
}

void ATDGridVolume::ResetCells()
{
	EnsureCellData();
	CellStates.Init(static_cast<uint8>(ETDCellState::Free), CellStates.Num());
	PathCells.Reset();
}

void ATDGridVolume::SetPathCells(const TArray<FIntPoint>& InCells)
{
	for (const FIntPoint& Cell : PathCells)
	{
		SetCellBlocked(Cell, false);
	}
	PathCells.Reset();

	for (const FIntPoint& Cell : InCells)
	{
		if (!IsInside(Cell) || PathCells.Contains(Cell))
		{
			continue;
		}

		PathCells.Add(Cell);
		SetCellBlocked(Cell, true);
	}
}

/**********************************************************************/
/*                              内部                                  */
/**********************************************************************/

void ATDGridVolume::EnsureCellData()
{
	const int32 Num = FMath::Max(0, GridSize.X) * FMath::Max(0, GridSize.Y);
	if (CellStates.Num() != Num)
	{
		CellStates.Init(static_cast<uint8>(ETDCellState::Free), Num);

		// 尺寸变了等于格子重排，旧的路径占用记录全部失效
		PathCells.Reset();
	}
}

void ATDGridVolume::ApplyPreBlockedCells()
{
	for (const FIntPoint& Cell : PreBlockedCells)
	{
		SetCellBlocked(Cell, true);
	}
}

int32 ATDGridVolume::CellToIndex(const FIntPoint& Cell) const
{
	// 用数组长度而不是 GridSize 判越界，避免 OnConstruction 之前尺寸和数组不一致
	if (Cell.X < 0 || Cell.Y < 0 || Cell.X >= GridSize.X || Cell.Y >= GridSize.Y)
	{
		return INDEX_NONE;
	}

	return Cell.Y * GridSize.X + Cell.X;
}

bool ATDGridVolume::GetHoveredCell(FIntPoint& OutCell) const
{
	const UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return false;
	}

	APlayerController* PC = World->GetFirstPlayerController();
	if (!PC)
	{
		return false;
	}

	FVector RayOrigin;
	FVector RayDir;
	if (!PC->DeprojectMousePositionToWorld(RayOrigin, RayDir))
	{
		return false;
	}

	// 没有碰撞体可打，直接和网格所在平面求交
	const FVector PlaneNormal = GetActorUpVector();
	// Denom是射线与平面法线的夹角点积，也是cosθ
	const float Denom = FVector::DotProduct(RayDir, PlaneNormal);
	if (FMath::IsNearlyZero(Denom))
	{
		return false;
	}

	// Distance是相机到鼠标点的斜线长度
	// FVector::DotProduct(GetActorLocation() - RayOrigin, PlaneNormal)是垂直距离，点积只留垂直分量
	const float Distance = FVector::DotProduct(GetActorLocation() - RayOrigin, PlaneNormal) / Denom;
	if (Distance <= 0.f)
	{
		return false;
	}

	return WorldToCell(RayOrigin + RayDir * Distance, OutCell);
}

void ATDGridVolume::DrawDebugGrid() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FColor LineColor(90, 90, 90);
	for (int32 Y = 0; Y <= GridSize.Y; ++Y)
	{
		DrawDebugLine(World, CellToWorldCorner(FIntPoint(0, Y)), CellToWorldCorner(FIntPoint(GridSize.X, Y)), LineColor, false, 0.f, 0, 1.5f);
	}

	for (int32 X = 0; X <= GridSize.X; ++X)
	{
		DrawDebugLine(World, CellToWorldCorner(FIntPoint(X, 0)), CellToWorldCorner(FIntPoint(X, GridSize.Y)), LineColor, false, 0.f, 0, 1.5f);
	}
}
