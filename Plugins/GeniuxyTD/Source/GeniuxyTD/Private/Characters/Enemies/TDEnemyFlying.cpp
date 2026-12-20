#include "Characters/Enemies/TDEnemyFlying.h"

#include "Net/UnrealNetwork.h"
#include "Path/TDPathFollowComponent.h"
#include "Path/TDPathSpline.h"
#include "Tags/TDTags.h"
#include "Utils/GeDebugHelper.h"

ATDEnemyFlying::ATDEnemyFlying(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 直线飞行自己 Tick 推进，不靠 CharacterMovement，也不靠路径推进组件
	PrimaryActorTick.bCanEverTick = true;

	CharacterTag = TDTags::TD_Enemy_Flying;
}

void ATDEnemyFlying::BeginPlay()
{
	Super::BeginPlay();

	// 基类把「到站结算」绑在路径组件上；飞行不跟样条，解开再停掉它的 Tick
	PathFollow->OnPathFinished.RemoveAll(this);
	PathFollow->SetComponentTickEnabled(false);

	ResolveFlightSegment();
	ApplyFlightLocation(0.f);
}

void ATDEnemyFlying::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ATDEnemyFlying, TraveledDistance);
}

void ATDEnemyFlying::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HasAuthority())
	{
		AdvanceOnServer(DeltaSeconds);
	}
	else
	{
		InterpolateOnClient(DeltaSeconds);
	}
}

/**********************************************************************/
/*                          Flight Segment                            */
/**********************************************************************/

void ATDEnemyFlying::ResolveFlightSegment()
{
	const ATDPathSpline* Path = ATDPathSpline::FindFirstInWorld(this);
	if (!Path)
	{
		Debug::Print(TEXT("[Enemy] 飞行敌人生成时找不到路径，原地不动"), TEXT("TD.Enemy.Flying"), 5.f, FColor::Orange);
		return;
	}

	// 两端都算「出生高度 + FlyHeight」：路径终点的 Z 是路面，不能直接拿
	FlightStart = GetActorLocation() + FVector(0.f, 0.f, FlyHeight);
	const FVector PathEnd = Path->GetLocationAtDistance(Path->GetPathLength());
	FlightEnd = FVector(PathEnd.X, PathEnd.Y, FlightStart.Z);

	TotalDistance = FVector::Dist(FlightStart, FlightEnd);
	bSegmentValid = TotalDistance > 1.f;

	if (!bSegmentValid)
	{
		Debug::Print(TEXT("[Enemy] 飞行距离为 0（起点就是终点？），不做飞行"), TEXT("TD.Enemy.Flying"), 5.f, FColor::Orange);
	}
}

void ATDEnemyFlying::ApplyFlightLocation(float Distance)
{
	if (!bSegmentValid)
	{
		return;
	}

	const float Alpha = FMath::Clamp(Distance / TotalDistance, 0.f, 1.f);
	SetActorLocation(FMath::Lerp(FlightStart, FlightEnd, Alpha), false, nullptr, ETeleportType::TeleportPhysics);

	const FVector Direction = FlightEnd - FlightStart;
	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(Direction.Rotation());
	}
}

/**********************************************************************/
/*                              Advance                               */
/**********************************************************************/

void ATDEnemyFlying::AdvanceOnServer(float DeltaSeconds)
{
	if (!bSegmentValid || bFlightFinished)
	{
		return;
	}

	// 速度只认属性集：减速 GE 改完下一帧就生效；受击硬直由 GetEffectiveMoveSpeed 压成 0
	TraveledDistance = FMath::Min(TraveledDistance + GetEffectiveMoveSpeed() * DeltaSeconds, TotalDistance);
	ApplyFlightLocation(TraveledDistance);

	if (TraveledDistance >= TotalDistance)
	{
		bFlightFinished = true;
		FinishFlight();
	}
}

void ATDEnemyFlying::InterpolateOnClient(float DeltaSeconds)
{
	if (!bSegmentValid)
	{
		return;
	}

	// 追得比实际速度快，30Hz 的复制值之间才不会一格一格跳
	const float ChaseSpeed = FMath::Max(GetMoveSpeed(), 100.f) * 1.5f;
	ClientDistance = FMath::FInterpConstantTo(ClientDistance, TraveledDistance, DeltaSeconds, ChaseSpeed);
	ApplyFlightLocation(ClientDistance);
}

void ATDEnemyFlying::FinishFlight()
{
	// 到站结算（扣基地血 / 通知波次 / 销毁）在基类里，飞行只要把它叫起来
	HandlePathFinished();
}
