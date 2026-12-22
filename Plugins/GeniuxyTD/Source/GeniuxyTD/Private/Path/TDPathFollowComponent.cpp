#include "Path/TDPathFollowComponent.h"

#include "Characters/TDCharacterBase.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Path/TDPathSpline.h"

UTDPathFollowComponent::UTDPathFollowComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	// 距离要靠组件自己复制出去（ActorComponent 默认不复制）
	SetIsReplicatedByDefault(true);
}

void UTDPathFollowComponent::BeginPlay()
{
	Super::BeginPlay();

	ResolvePath();

	if (const AActor* Owner = GetOwner())
	{
		CachedHeightOffset = HeightOffset + (bAutoHeightFromOwner ? Owner->GetSimpleCollisionHalfHeight() : 0.f);
	}

	// 只有服务器从 StartDistance 起步；客户端等复制值，晚了也无所谓，下一帧就插过去
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		TraveledDistance = StartDistance;
	}

	ClientDistance = TraveledDistance;

	// 出生点常常只是粗略位置，第一帧就吸到路径上，免得看到怪先横着飘一下
	ApplyTransform(0.f, true, ClientDistance);
}

void UTDPathFollowComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UTDPathFollowComponent, TraveledDistance);
}

void UTDPathFollowComponent::TickComponent(
	float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// 组件 Tick 不走 AGeActorBase::TickActor：UWorld::Tick 先锁存 bIsPaused 再收包，暂停复制到的
	// 这一帧世界还在 Tick，这里按当前暂停状态补拦，服务器推进和客户端插值都当场停
	if (const UWorld* World = GetWorld(); World && World->IsPaused())
	{
		return;
	}

	if (!Path || !GetOwner())
	{
		return;
	}

	// 推进只在服务器跑：两端各算一份的话，减速 / 掉帧都会让两台机器越走越偏
	if (GetOwner()->HasAuthority())
	{
		AdvanceOnServer(DeltaTime);
	}
	else
	{
		InterpolateOnClient(DeltaTime);
	}
}

/**********************************************************************/
/*                           Path Progress                            */
/**********************************************************************/

float UTDPathFollowComponent::GetProgress() const
{
	if (!Path)
	{
		return 0.f;
	}

	const float Length = Path->GetPathLength();
	return Length > KINDA_SMALL_NUMBER ? FMath::Clamp(TraveledDistance / Length, 0.f, 1.f) : 0.f;
}

float UTDPathFollowComponent::GetRemainingDistance() const
{
	// 路径还没解析出来就当「还在起点」：在「最前」里排最后，但仍然是合法目标
	if (!Path)
	{
		return TNumericLimits<float>::Max();
	}

	return FMath::Max(0.f, Path->GetPathLength() - TraveledDistance);
}

/**********************************************************************/
/*                          Step & Transform                          */
/**********************************************************************/

void UTDPathFollowComponent::ResolvePath()
{
	if (!Path)
	{
		Path = ATDPathSpline::FindFirstInWorld(this);
	}
}

void UTDPathFollowComponent::AdvanceOnServer(float DeltaTime)
{
	if (bFinished)
	{
		return;
	}

	const float TotalPathLength = Path->GetPathLength();
	if (TotalPathLength <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	TraveledDistance += ResolveSpeed() * DeltaTime;
	if (TraveledDistance >= TotalPathLength)
	{
		TraveledDistance = TotalPathLength;
		ApplyTransform(0.f, false, TraveledDistance);
		Finish();
		return;
	}

	ApplyTransform(DeltaTime, false, TraveledDistance);
}

void UTDPathFollowComponent::InterpolateOnClient(float DeltaTime)
{
	// 复制值是一跳一跳到的：用略高于移动速度的追赶速度把它抹平，既不瞬移也不会永远落后一截
	const float Gap = TraveledDistance - ClientDistance;
	const float MaxStep = FMath::Max(ResolveSpeed(), FallbackSpeed) * 1.5f * DeltaTime;

	ClientDistance = FMath::Abs(Gap) <= MaxStep ? TraveledDistance : ClientDistance + FMath::Sign(Gap) * MaxStep;

	ApplyTransform(DeltaTime, false, ClientDistance);
}

void UTDPathFollowComponent::ApplyTransform(float DeltaTime, bool bInstantRotation, float Distance)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Path)
	{
		return;
	}

	const FVector Location = Path->GetLocationAtDistance(Distance) + FVector(0.f, 0.f, CachedHeightOffset);
	// 不扫掠：怪之间的胶囊挡不挡都不该让它卡在半路，塔也没有碰撞
	Owner->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);

	// 只取 yaw：样条在上下坡时会带俯仰，怪不该跟着前后翻
	const FRotator Desired(0.f, Path->GetRotationAtDistance(Distance).Yaw, 0.f);
	const FRotator NewRotation = bInstantRotation
		? Desired
		: FMath::RInterpTo(Owner->GetActorRotation(), Desired, DeltaTime, ResolveTurnSpeed());

	Owner->SetActorRotation(NewRotation, ETeleportType::TeleportPhysics);
}

float UTDPathFollowComponent::ResolveSpeed() const
{
	// 速度只认属性集（GetEffectiveMoveSpeed）：减速 GE 改 MoveSpeed，僵直在敌人里压成 0；
	// 属性还是 0（没初始化 / 被冻住）就原样返回 0，不要用兜底速度盖掉它
	if (const ATDCharacterBase* Character = Cast<ATDCharacterBase>(GetOwner()))
	{
		return Character->GetEffectiveMoveSpeed();
	}

	return FallbackSpeed;
}

float UTDPathFollowComponent::ResolveTurnSpeed() const
{
	// 转头速度也归属性集（不同怪可以配不同转身）；0 在塔防里只会是「表没填」，
	// 不像 MoveSpeed 那样有「被冻住停住」的含义，所以这里用兜底值，免得怪直着走过去不转身
	if (const ATDCharacterBase* Character = Cast<ATDCharacterBase>(GetOwner()))
	{
		const float AttributeTurnSpeed = Character->GetTurnSpeed();
		if (AttributeTurnSpeed > KINDA_SMALL_NUMBER)
		{
			return AttributeTurnSpeed;
		}
	}

	return FallbackTurnSpeed;
}

void UTDPathFollowComponent::Finish()
{
	bFinished = true;
	OnPathFinished.Broadcast();
}
