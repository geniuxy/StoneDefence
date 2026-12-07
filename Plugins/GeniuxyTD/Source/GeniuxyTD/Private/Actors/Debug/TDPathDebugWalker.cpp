#include "Actors/Debug/TDPathDebugWalker.h"

#include "AbilitySystemComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Path/TDPathSpline.h"
#include "Tags/TDTags.h"
#include "Utils/TDTagHelper.h"
#include "UObject/ConstructorHelpers.h"

ATDPathDebugWalker::ATDPathDebugWalker()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Cube 边长 100cm、轴心在正中，缩到 60cm 再抬半高才站在路面上
	Mesh->SetRelativeScale3D(FVector(0.6f));
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, 30.f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
	}

	AbilitySystem = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
}

UAbilitySystemComponent* ATDPathDebugWalker::GetAbilitySystemComponent() const
{
	return AbilitySystem;
}

void ATDPathDebugWalker::BeginPlay()
{
	Super::BeginPlay();

	// loose tag 不依赖 owner/avatar，但初始化一次契约才完整，后面接 GE 也不用再补
	AbilitySystem->InitAbilityActorInfo(this, this);

	// 塔只认 Tag 不认类，12.09 的敌人打同一个 Tag 就会被同一份索敌代码锁定
	TDTagHelper::AddLooseTag(this, TDTags::TD_Enemy);

	ResolvePath();
}

void ATDPathDebugWalker::ResolvePath()
{
	if (Path)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ATDPathSpline> It(World); It; ++It)
		{
			Path = *It;
			break;
		}
	}
}

void ATDPathDebugWalker::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!Path)
	{
		return;
	}

	const float Length = Path->GetPathLength();
	if (Length <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	Traveled += Speed * DeltaSeconds;
	if (Traveled >= Length)
	{
		if (!bLoop)
		{
			Destroy();
			return;
		}

		// 取余而不是清零：速度快时一帧能跨过终点，直接清零会往回跳一下
		Traveled = FMath::Fmod(Traveled, Length);
	}

	SetActorLocationAndRotation(Path->GetLocationAtDistance(Traveled), Path->GetRotationAtDistance(Traveled));
}
