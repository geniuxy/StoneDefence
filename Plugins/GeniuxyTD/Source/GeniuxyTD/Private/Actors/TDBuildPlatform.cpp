#include "Actors/TDBuildPlatform.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Grid/TDGridVolume.h"
#include "UObject/ConstructorHelpers.h"

ATDBuildPlatform::ATDBuildPlatform()
{
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 默认给个引擎方块：Cube 边长 100cm，缩放换算都按 100 来
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
	}
}

void ATDBuildPlatform::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (!Grid)
	{
		return;
	}

	// 位置、尺寸都从格子推，省得在视口里手动对齐
	SetActorLocation(Grid->CellToWorld(Cell));

	const float Width = Grid->GetCellSize() * WidthRatio;
	Mesh->SetRelativeScale3D(FVector(Width / 100.f, Width / 100.f, Height / 100.f));
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, Height * 0.5f));

	RegisterToGrid();
}

void ATDBuildPlatform::BeginPlay()
{
	Super::BeginPlay();

	// PIE 不会重跑构造脚本，这里补一次登记，否则网格查不到台面高度
	RegisterToGrid();
}

float ATDBuildPlatform::GetTopZ() const
{
	if (!Grid)
	{
		return GetActorLocation().Z + Height;
	}

	// 以网格所在平面为基准，Actor 的 Z 不影响台面高度
	return Grid->CellToWorld(Cell).Z + Height;
}

void ATDBuildPlatform::RegisterToGrid()
{
	if (Grid)
	{
		Grid->RegisterPlatform(this);
	}
}
