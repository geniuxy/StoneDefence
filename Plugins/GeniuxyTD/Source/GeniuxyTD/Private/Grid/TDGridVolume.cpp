#include "Grid/TDGridVolume.h"

#include "DrawDebugHelpers.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Path/TDPathSpline.h"
#include "Actors/TDBuildPlatform.h"
#include "Utils/GeDebugHelper.h"

namespace
{
	/** 鼠标高亮块离台面的余量（cm），避免和台面 z-fighting */
	constexpr float HoverMarkerMargin = 10.f;
}

ATDGridVolume::ATDGridVolume()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ATDGridVolume::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// 编辑器里改 GridSize 要立刻重建，不然状态数组和格线对不上
	RebuildCellStates();
}

void ATDGridVolume::BeginPlay()
{
	Super::BeginPlay();

	// 关卡加载顺序不保证，这里再重建一次，保证 PreBlocked 和路径占用都在
	RebuildCellStates();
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

	if (!bDrawHoverMarker)
	{
		LastHoverCell = FIntPoint::NoneValue;
		return;
	}

	FIntPoint HoverCell;
	if (!GetCellUnderCursor(HoverCell))
	{
		LastHoverCell = FIntPoint::NoneValue;
		return;
	}

	FString RejectReason;
	const bool bCanBuild = CanBuildAt(HoverCell, &RejectReason);
	const FColor Color = bCanBuild ? FColor::Green : FColor::Red;

	// 画在格子中间高度会被路面砖和高台盖住，按这一格的台面高度再抬一点
	const FVector HoverCenter = GetCellBuildLocation(HoverCell) + FVector(0.f, 0.f, HoverMarkerMargin);
	const FVector HoverExtent(CellSize * 0.45f, CellSize * 0.45f, 2.f);
	DrawDebugSolidBox(GetWorld(), HoverCenter, HoverExtent, GetActorQuat(), Color, false, 0.f);
	DrawDebugBox(GetWorld(), HoverCenter, HoverExtent, GetActorQuat(), Color, false, 0.f, 0, 3.f);

	// 只在换格时打屏，每帧打会把日志刷满
	if (HoverCell != LastHoverCell)
	{
		LastHoverCell = HoverCell;
		Debug::Print(
			FString::Printf(TEXT("[Grid] 格 (%d,%d) %s"), HoverCell.X, HoverCell.Y,
				bCanBuild ? TEXT("可建") : *RejectReason),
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
	return CellToIndex(Cell) != INDEX_NONE;
}

FVector ATDGridVolume::GetGridCenter() const
{
	return GetActorTransform().TransformPosition(FVector(GridSize.X * CellSize * 0.5f, GridSize.Y * CellSize * 0.5f, 0.f));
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

bool ATDGridVolume::HasPlatformAt(const FIntPoint& Cell) const
{
	for (const TWeakObjectPtr<ATDBuildPlatform>& It : Platforms)
	{
		const ATDBuildPlatform* Platform = It.Get();
		if (Platform && Platform->GetCell() == Cell)
		{
			return true;
		}
	}

	return false;
}

bool ATDGridVolume::CanBuildAt(const FIntPoint& Cell, FString* OutReason) const
{
	const ETDCellState State = GetCellState(Cell);

	if (EnumHasAnyFlags(State, ETDCellState::Blocked))
	{
		if (OutReason)
		{
			// 越界也是 Blocked，靠 IsInside 区分提示文案
			*OutReason = IsInside(Cell) ? TEXT("路面上不能建") : TEXT("网格外");
		}
		return false;
	}

	if (EnumHasAnyFlags(State, ETDCellState::Occupied))
	{
		if (OutReason)
		{
			*OutReason = TEXT("这一格已经有塔了");
		}
		return false;
	}

	// 平台没做成状态位：状态位会被 RebuildCellStates() 重置，多一份数据就多一处会失配
	if (bRequirePlatformToBuild && !HasPlatformAt(Cell))
	{
		if (OutReason)
		{
			*OutReason = TEXT("只能建在建造台上");
		}
		return false;
	}

	if (OutReason)
	{
		OutReason->Reset();
	}
	return true;
}

void ATDGridVolume::SetCellOccupied(const FIntPoint& Cell, bool bOccupied)
{
	SetCellFlag(Cell, ETDCellState::Occupied, bOccupied);
}

void ATDGridVolume::SetCellBlocked(const FIntPoint& Cell, bool bBlocked)
{
	SetCellFlag(Cell, ETDCellState::Blocked, bBlocked);
}

/**********************************************************************/
/*                            路径占用                                */
/**********************************************************************/

void ATDGridVolume::RegisterPath(ATDPathSpline* Path)
{
	if (!Path)
	{
		return;
	}

	RegisteredPaths.AddUnique(Path);
	RebuildPathCells();
}

void ATDGridVolume::RebuildPathCells()
{
	for (const FIntPoint& Cell : PathCells)
	{
		SetCellFlag(Cell, ETDCellState::Blocked, false);
	}
	PathCells.Reset();

	for (int32 Index = RegisteredPaths.Num() - 1; Index >= 0; --Index)
	{
		ATDPathSpline* Path = RegisteredPaths[Index].Get();
		if (!Path)
		{
			RegisteredPaths.RemoveAt(Index);
			continue;
		}

		// 直接往并集里塞：AddUnique 顺手把跨路径、跨采样点的重复一起去掉
		const int32 Before = PathCells.Num();
		Path->CollectBlockedCells(PathCells);
		for (int32 CellIndex = Before; CellIndex < PathCells.Num(); ++CellIndex)
		{
			SetCellFlag(PathCells[CellIndex], ETDCellState::Blocked, true);
		}
	}
}

/**********************************************************************/
/*                            高台高度                                */
/**********************************************************************/

void ATDGridVolume::RegisterPlatform(ATDBuildPlatform* Platform)
{
	if (Platform)
	{
		Platforms.AddUnique(Platform);
	}
}

float ATDGridVolume::GetSurfaceZ(const FIntPoint& Cell)
{
	float TopZ = GetActorLocation().Z;
	for (int32 Index = Platforms.Num() - 1; Index >= 0; --Index)
	{
		ATDBuildPlatform* Platform = Platforms[Index].Get();
		if (!Platform)
		{
			Platforms.RemoveAt(Index);
			continue;
		}

		if (Platform->GetCell() == Cell)
		{
			TopZ = FMath::Max(TopZ, Platform->GetTopZ());
		}
	}

	return TopZ;
}

FVector ATDGridVolume::GetCellBuildLocation(const FIntPoint& Cell)
{
	FVector Location = CellToWorld(Cell);
	Location.Z = GetSurfaceZ(Cell);
	return Location;
}

/**********************************************************************/
/*                           光标与高亮                               */
/**********************************************************************/

bool ATDGridVolume::GetCellUnderCursor(FIntPoint& OutCell, const APlayerController* CursorOwner) const
{
	const UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return false;
	}

	// 谁的光标：优先用调用方给的本地控制器；网格自己的悬停高亮不传时找本机的本地玩家。
	// 不能用 GetFirstPlayerController：listen server 的 PlayerControllerList 里还混着各客户端的服务器侧 PC
	const APlayerController* PC = CursorOwner;
	if (!PC)
	{
		if (const ULocalPlayer* LocalPlayer = World->GetFirstLocalPlayerFromController())
		{
			PC = LocalPlayer->PlayerController;
		}
	}
	if (!PC || !PC->IsLocalController())
	{
		return false;
	}

	FVector RayOrigin;
	FVector RayDir;
	if (!PC->DeprojectMousePositionToWorld(RayOrigin, RayDir))
	{
		return false;
	}

	// 没有碰撞体可打，直接和网格所在平面求交；Denom = 射线与法线夹角的余弦
	const FVector PlaneNormal = GetActorUpVector();
	const float Denom = FVector::DotProduct(RayDir, PlaneNormal);
	if (FMath::IsNearlyZero(Denom))
	{
		return false;
	}

	// 分子是相机到平面的垂直距离（点积只留法线分量），除 cos 得到沿射线的斜线长度
	const float Distance = FVector::DotProduct(GetActorLocation() - RayOrigin, PlaneNormal) / Denom;
	if (Distance <= 0.f)
	{
		return false;
	}

	return WorldToCell(RayOrigin + RayDir * Distance, OutCell);
}

void ATDGridVolume::SetHoverMarkerEnabled(bool bEnabled)
{
	bDrawHoverMarker = bEnabled;
}

/**********************************************************************/
/*                            状态重建                                */
/**********************************************************************/

void ATDGridVolume::RebuildCellStates()
{
	CellStates.Init(static_cast<uint8>(ETDCellState::Free), FMath::Max(0, GridSize.X) * FMath::Max(0, GridSize.Y));
	PathCells.Reset();

	ApplyPreBlockedCells();
	RebuildPathCells();
}

void ATDGridVolume::ApplyPreBlockedCells()
{
	for (const FIntPoint& Cell : PreBlockedCells)
	{
		SetCellBlocked(Cell, true);
	}
}

/**********************************************************************/
/*                          索引与位操作                              */
/**********************************************************************/

void ATDGridVolume::SetCellFlag(const FIntPoint& Cell, ETDCellState Flag, bool bEnabled)
{
	const int32 Index = CellToIndex(Cell);
	if (!CellStates.IsValidIndex(Index))
	{
		return;
	}

	const uint8 Bits = static_cast<uint8>(Flag);
	CellStates[Index] = bEnabled ? (CellStates[Index] | Bits) : (CellStates[Index] & ~Bits);
}

int32 ATDGridVolume::CellToIndex(const FIntPoint& Cell) const
{
	// CellStates 由 RebuildCellStates 保证和 GridSize 同尺寸，所以这里直接用 GridSize 判越界
	if (Cell.X < 0 || Cell.Y < 0 || Cell.X >= GridSize.X || Cell.Y >= GridSize.Y)
	{
		return INDEX_NONE;
	}

	return Cell.Y * GridSize.X + Cell.X;
}

/**********************************************************************/
/*                            调试绘制                                */
/**********************************************************************/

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
