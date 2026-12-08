#include "Path/TDPathFollowComponent.h"

#include "Characters/TDCharacterBase.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Path/TDPathSpline.h"

UTDPathFollowComponent::UTDPathFollowComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UTDPathFollowComponent::BeginPlay()
{
	Super::BeginPlay();

	ResolvePath();
	TraveledDistance = StartDistance;

	if (const AActor* Owner = GetOwner())
	{
		CachedHeightOffset = HeightOffset + (bAutoHeightFromOwner ? Owner->GetSimpleCollisionHalfHeight() : 0.f);
	}

	// 出生点常常只是粗略位置，第一帧就吸到路径上，免得看到怪先横着飘一下
	ApplyTransform(0.f, true);
}

void UTDPathFollowComponent::TickComponent(
	float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bFinished || !Path)
	{
		return;
	}

	const float Length = Path->GetPathLength();
	if (Length <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	TraveledDistance += ResolveSpeed() * DeltaTime;
	if (TraveledDistance >= Length)
	{
		TraveledDistance = Length;
		ApplyTransform(DeltaTime, false);
		Finish();
		return;
	}

	ApplyTransform(DeltaTime, false);
}

/**********************************************************************/
/*                            路径推进                                */
/**********************************************************************/

void UTDPathFollowComponent::Restart()
{
	bFinished = false;
	TraveledDistance = StartDistance;
	ApplyTransform(0.f, true);
}

float UTDPathFollowComponent::GetProgress() const
{
	if (!Path)
	{
		return 0.f;
	}

	const float Length = Path->GetPathLength();
	return Length > KINDA_SMALL_NUMBER ? FMath::Clamp(TraveledDistance / Length, 0.f, 1.f) : 0.f;
}

/**********************************************************************/
/*                            内部实现                                */
/**********************************************************************/

void UTDPathFollowComponent::ResolvePath()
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

void UTDPathFollowComponent::ApplyTransform(float DeltaTime, bool bInstantRotation)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Path)
	{
		return;
	}

	const FVector Location = Path->GetLocationAtDistance(TraveledDistance) + FVector(0.f, 0.f, CachedHeightOffset);
	// 不扫掠：怪之间的胶囊挡不挡都不该让它卡在半路，塔也没有碰撞
	Owner->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);

	// 只取 yaw：样条在上下坡时会带俯仰，怪不该跟着前后翻
	const FRotator Desired(0.f, Path->GetRotationAtDistance(TraveledDistance).Yaw, 0.f);
	const FRotator NewRotation = bInstantRotation
		? Desired
		: FMath::RInterpTo(Owner->GetActorRotation(), Desired, DeltaTime, TurnSpeed);

	Owner->SetActorRotation(NewRotation, ETeleportType::TeleportPhysics);
}

float UTDPathFollowComponent::ResolveSpeed() const
{
	// 速度只认属性集：减速 GE 改 MoveSpeed，下一帧自然就慢下来；
	// 属性还是 0（没初始化 / 被冻住）就原样返回 0，不要用兜底速度盖掉它
	if (const ATDCharacterBase* Character = Cast<ATDCharacterBase>(GetOwner()))
	{
		return Character->GetMoveSpeed();
	}

	return FallbackSpeed;
}

void UTDPathFollowComponent::Finish()
{
	if (bFinished)
	{
		return;
	}

	bFinished = true;
	OnPathFinished.Broadcast();
}
