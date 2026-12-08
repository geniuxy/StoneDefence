#include "Path/TDPathSpline.h"

#include "Components/SplineComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Grid/TDGridVolume.h"
#include "Utils/GeDebugHelper.h"

ATDPathSpline::ATDPathSpline()
{
	Spline = CreateDefaultSubobject<USplineComponent>(TEXT("Spline"));
	SetRootComponent(Spline);

	// 只有调试线要每帧重画，逻辑本身不 Tick
	PrimaryActorTick.bCanEverTick = true;
}

void ATDPathSpline::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// 配了格子就以格子为准，手拖的样条点会被覆盖
	if (IsGridPath())
	{
		RebuildFromCells();
	}

	// 编辑器里拖点时也能立刻看到哪些格子被路压住
	MarkPathBlockedCells();
}

void ATDPathSpline::BeginPlay()
{
	Super::BeginPlay();

	// 网格的 BeginPlay 可能比这里晚、且会重建一次状态，所以运行期再登记一次
	MarkPathBlockedCells();

	Debug::Print(
		FString::Printf(
			TEXT("[Path] 长度 %.0fcm，终点 %s，占用 %d 格"),
			GetPathLength(),
			*GetLocationAtDistance(GetPathLength()).ToCompactString(),
			Grid ? Grid->GetPathCellCount() : 0),
		TEXT("TD.Path"),
		8.f,
		FColor::Cyan);
}

void ATDPathSpline::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	DrawDebugPath();
}

ATDPathSpline* ATDPathSpline::FindFirstInWorld(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<ATDPathSpline> It(World); It; ++It)
	{
		return *It;
	}

	return nullptr;
}

/**********************************************************************/
/*                             Grid Path                              */
/**********************************************************************/

bool ATDPathSpline::IsGridPath() const
{
	return Grid != nullptr && WaypointCells.Num() >= 2;
}

void ATDPathSpline::RebuildFromCells()
{
	if (!IsGridPath() || !Spline)
	{
		return;
	}

	TArray<FVector> Points;
	Points.Reserve(WaypointCells.Num());
	for (const FIntPoint& Cell : WaypointCells)
	{
		Points.Add(Grid->CellToWorld(Cell) + FVector(0.f, 0.f, PathHeightOffset));
	}

	Spline->ClearSplinePoints(false);
	Spline->AddSplinePoint(Points[0], ESplineCoordinateSpace::World, false);
	for (int32 Index = 1; Index < Points.Num() - 1; ++Index)
	{
		AddRoundedCorner(Points[Index - 1], Points[Index], Points[Index + 1]);
	}
	Spline->AddSplinePoint(Points.Last(), ESplineCoordinateSpace::World, false);

	// 全部用直线段：倒角已经用点采样出来了，再让样条自己弯会把路拐出格子
	for (int32 Index = 0; Index < Spline->GetNumberOfSplinePoints(); ++Index)
	{
		Spline->SetSplinePointType(Index, ESplinePointType::Linear, false);
	}

	Spline->UpdateSpline();
}

void ATDPathSpline::AddRoundedCorner(const FVector& Prev, const FVector& Corner, const FVector& Next)
{
	const FVector InDir = (Corner - Prev).GetSafeNormal();
	const FVector OutDir = (Next - Corner).GetSafeNormal();
	const float MaxRadius = FMath::Min((Corner - Prev).Size(), (Next - Corner).Size()) * 0.5f;
	const float Radius = FMath::Min(CornerRadius, MaxRadius);

	// 直着走或半径被压没了，直接过点
	if (Radius <= 1.f || FVector::DotProduct(InDir, OutDir) > 0.999f)
	{
		Spline->AddSplinePoint(Corner, ESplineCoordinateSpace::World, false);
		return;
	}

	// 二次贝塞尔：两端点各退 Radius，控制点就是拐角本身，切线自然接上两条直线
	const FVector Start = Corner - InDir * Radius;
	const FVector End = Corner + OutDir * Radius;
	const int32 NumSteps = 6;

	Spline->AddSplinePoint(Start, ESplineCoordinateSpace::World, false);
	for (int32 Step = 1; Step <= NumSteps; ++Step)
	{
		const float T = static_cast<float>(Step) / NumSteps;
		Spline->AddSplinePoint(
			FMath::Lerp(FMath::Lerp(Start, Corner, T), FMath::Lerp(Corner, End, T), T),
			ESplineCoordinateSpace::World,
			false);
	}
}

void ATDPathSpline::MarkPathBlockedCells()
{
	if (Grid)
	{
		// 登记后网格会回来找 CollectBlockedCells，路径不直接改格子状态
		Grid->RegisterPath(this);
	}
}

void ATDPathSpline::CollectBlockedCells(TArray<FIntPoint>& OutCells) const
{
	if (!bBlockCellsUnderPath || !Grid || !Spline)
	{
		return;
	}

	const float Length = GetPathLength();
	if (Length <= 0.f)
	{
		return;
	}

	// 按四分之一格采样：只取拐点会漏掉直线段中间的格子
	const float Step = FMath::Max(Grid->GetCellSize() * 0.25f, 10.f);
	for (float Distance = 0.f; Distance < Length; Distance += Step)
	{
		FIntPoint Cell;
		if (Grid->WorldToCell(GetLocationAtDistance(Distance), Cell))
		{
			OutCells.AddUnique(Cell);
		}
	}

	// 循环差最后一小段，终点单独补一次
	FIntPoint EndCell;
	if (Grid->WorldToCell(GetLocationAtDistance(Length), EndCell))
	{
		OutCells.AddUnique(EndCell);
	}
}

/**********************************************************************/
/*                          Distance Queries                          */
/**********************************************************************/

float ATDPathSpline::GetPathLength() const
{
	return Spline ? Spline->GetSplineLength() : 0.f;
}

float ATDPathSpline::ClampDistance(float InDistance) const
{
	return FMath::Clamp(InDistance, 0.f, GetPathLength());
}

FVector ATDPathSpline::GetLocationAtDistance(float InDistance) const
{
	if (!Spline)
	{
		return FVector::ZeroVector;
	}

	return Spline->GetLocationAtDistanceAlongSpline(ClampDistance(InDistance), ESplineCoordinateSpace::World);
}

FRotator ATDPathSpline::GetRotationAtDistance(float InDistance) const
{
	if (!Spline)
	{
		return FRotator::ZeroRotator;
	}

	return Spline->GetRotationAtDistanceAlongSpline(ClampDistance(InDistance), ESplineCoordinateSpace::World);
}

/**********************************************************************/
/*                             Debug Draw                             */
/**********************************************************************/

void ATDPathSpline::DrawDebugPath() const
{
#if ENABLE_DRAW_DEBUG
	const UWorld* World = GetWorld();
	const float Length = GetPathLength();
	if (!bDrawDebugPath || !World || Length <= 0.f)
	{
		return;
	}

	const FColor LineColor(0, 180, 255);

	// 按距离采样再连线段：直接连样条点会把曲线拉直，弧长也对不上
	const int32 NumSegments = FMath::Clamp(FMath::CeilToInt(Length / 100.f), 8, 400);
	const float Step = Length / NumSegments;
	FVector Prev = GetLocationAtDistance(0.f);
	for (int32 Index = 1; Index <= NumSegments; ++Index)
	{
		const FVector Cur = GetLocationAtDistance(Step * Index);
		DrawDebugLine(World, Prev, Cur, LineColor, false, 0.f, 0, 3.f);
		Prev = Cur;
	}

	// 起点绿、终点红，中间每隔 DebugSampleInterval 打一个带距离和 XY 的点
	DrawDebugSphere(World, GetLocationAtDistance(0.f), 60.f, 8, FColor::Green, false, 0.f, 0, 2.f);
	DrawDebugSphere(World, GetLocationAtDistance(Length), 60.f, 8, FColor::Red, false, 0.f, 0, 2.f);

	for (float Distance = DebugSampleInterval; Distance < Length; Distance += DebugSampleInterval)
	{
		const FVector Point = GetLocationAtDistance(Distance);
		DrawDebugSphere(World, Point, 25.f, 6, FColor::Yellow, false, 0.f, 0, 1.f);
		DrawDebugString(
			World,
			Point + FVector(0.f, 0.f, 60.f),
			FString::Printf(TEXT("%.0fcm (%d,%d)"), Distance, FMath::RoundToInt(Point.X), FMath::RoundToInt(Point.Y)),
			nullptr,
			FColor::Yellow,
			0.f,
			true,
			1.2f);
	}
#endif
}
