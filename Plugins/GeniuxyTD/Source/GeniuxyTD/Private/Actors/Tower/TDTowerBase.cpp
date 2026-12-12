#include "Actors/Tower/TDTowerBase.h"

#include "Abilities/GameplayAbilityTypes.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AttributeSets/GeAttributeSetBase.h"
#include "Comps/GeAbilitySystemComponent.h"
#include "Components/MeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/GeDataTableSubsystem.h"
#include "Data/PA_AbilitySystemGenerics_TD_Tower.h"
#include "DrawDebugHelpers.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "GameFramework/Controller.h"
#include "Grid/TDGridVolume.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Path/TDPathFollowComponent.h"
#include "Path/TDPathSpline.h"
#include "Tags/EventTags.h"
#include "Tags/TDTags.h"
#include "Utils/GeDebugHelper.h"
#include "Utils/TDTagHelper.h"
#include "UObject/UObjectGlobals.h"

namespace
{
	/** 把 Mesh 所有材质槽换成 NewMaterial */
	void ApplyToMesh(UMeshComponent* Mesh, UMaterialInterface* NewMaterial)
	{
		if (!Mesh || !NewMaterial)
		{
			return;
		}

		for (int32 Index = 0; Index < Mesh->GetNumMaterials(); ++Index)
		{
			Mesh->SetMaterial(Index, NewMaterial);
		}
	}
}

ATDTowerBase::ATDTowerBase()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	BodyMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(Root);
	// 塔不参与碰撞：鼠标走平面求交，敌人走自己的胶囊，塔挡着只会碍事
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetGenerateOverlapEvents(false);

	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(BodyMesh);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMesh->SetGenerateOverlapEvents(false);

	AbilitySystemComp = CreateDefaultSubobject<UGeAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AttributeSet = CreateDefaultSubobject<UGeAttributeSetBase>(TEXT("AttributeSet"));

	// 塔也是纯 C++ 类：直接用 C++ 定义的塔 PA（CDO 就是唯一那份配置），AttackDamage 等数值走属性表
	AbilitySystemComp->SetAbilitySystemGenerics(GetMutableDefault<UPA_AbilitySystemGenerics_TD_Tower>());

	// 默认打的是投射物：要和 PA 里授予的 GA 的 TriggerTag 对上（GA_Shoot 声明的是 Ge.Event.Shoot）
	AttackEventTag = EventTags::Ge_Event_Shoot;
}

void ATDTowerBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// 编辑器里摆塔必须贴着格子和台面，手动调 Z 一定穿模
	if (PlacementCell != FIntPoint::NoneValue)
	{
		SnapToCell(PlacementCell);
	}
}

void ATDTowerBase::BeginPlay()
{
	Super::BeginPlay();

	if (AbilitySystemComp)
	{
		AbilitySystemComp->InitAbilityActorInfo(this, this);

		// 属性只在服务器初始化：客户端等复制
		if (HasAuthority())
		{
			AbilitySystemComp->ServerSideInit();
		}
	}

	// 网格 / 待机动画都不在复制范围内，靠的是塔类默认值（蓝图里配好的），客户端也在类上拿得到。
	// 表驱动的那几项要在播待机动画之前套好（表里没行就保留 C++ 默认值）
	ApplyTowerDef();

	StartIdleAnimation();

	// 开火事件配漏了就是「塔站着不动」，而且没日志，所以开场报一次
	if (HasAuthority() && !AttackEventTag.IsValid())
	{
		Debug::Print(TEXT("[Tower] AttackEventTag 没配，这塔不会开火"), TEXT("Tower.FireTag"), 6.f, FColor::Red);
	}

	// 手工摆进关卡的塔也要占格。客户端靠这条从「复制来的格位」自己重建占用，所以别加 HasAuthority 判断
	RegisterOccupation();

	// 高台要在自己的 BeginPlay 里才登记进网格，此刻 GetSurfaceZ 还拿不到台面高度，第一次 Tick 再吸一次
	bPendingSnap = PlacementCell != FIntPoint::NoneValue;
}

void ATDTowerBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 塔没了格子就得放开，出售 / 被拆都走这条路，控制器不用记着回收
	ReleaseOccupation();

	Super::EndPlay(EndPlayReason);
}

void ATDTowerBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bPendingSnap)
	{
		bPendingSnap = false;
		SnapToCell(PlacementCell);
	}

#if ENABLE_DRAW_DEBUG
	if (bDrawDebugRange && PlacementCell != FIntPoint::NoneValue)
	{
		DrawDebugRange();
	}
#endif

	// Ghost 只跟光标走，不索敌也不转头
	if (bGhost)
	{
		return;
	}

	ValidateCurrentTarget();

	if (!CurrentTarget.IsValid())
	{
		// 有目标时每帧只判有效性；没目标才按间隔重扫
		ScanCooldown -= DeltaSeconds;
		if (ScanCooldown <= 0.f)
		{
			ScanCooldown = TargetScanInterval;
			FindTarget();
		}
	}

	FaceTarget(DeltaSeconds);
	TryFire();
}

void ATDTowerBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ATDTowerBase, PlacementCell);
}

/**********************************************************************/
/*                             Placement                              */
/**********************************************************************/

void ATDTowerBase::SnapToCell(const FIntPoint& InCell)
{
	PlacementCell = InCell;

	if (ATDGridVolume* FoundGrid = ResolveGrid())
	{
		SetActorLocation(FoundGrid->GetCellBuildLocation(InCell));
	}
}

void ATDTowerBase::RegisterOccupation()
{
	if (bGhost || bOccupationRegistered || PlacementCell == FIntPoint::NoneValue)
	{
		return;
	}

	ATDGridVolume* FoundGrid = ResolveGrid();
	if (!FoundGrid)
	{
		return;
	}

	FoundGrid->SetCellOccupied(PlacementCell, true);
	bOccupationRegistered = true;
}

void ATDTowerBase::ReleaseOccupation()
{
	if (bOccupationRegistered && Grid)
	{
		Grid->SetCellOccupied(PlacementCell, false);
	}

	bOccupationRegistered = false;
}

ATDGridVolume* ATDTowerBase::ResolveGrid()
{
	if (!Grid)
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<ATDGridVolume> It(World); It; ++It)
			{
				Grid = *It;
				break;
			}
		}
	}

	return Grid;
}

/**********************************************************************/
/*                           Ghost Preview                            */
/**********************************************************************/

void ATDTowerBase::EnterGhostMode()
{
	if (bGhost)
	{
		return;
	}

	bGhost = true;
	SetActorEnableCollision(false);

	// 幽灵不算真塔：清掉索敌，免得它对着敌人转头干扰摆放判断
	CurrentTarget = nullptr;
}

void ATDTowerBase::SetGhostMaterial(UMaterialInterface* InMaterial)
{
	ApplyToMesh(BodyMesh, InMaterial);
	ApplyToMesh(WeaponMesh, InMaterial);
}

/**********************************************************************/
/*                             Targeting                              */
/**********************************************************************/

void ATDTowerBase::FindTarget()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector Origin = GetActorLocation();
	const float RangeSq = FMath::Square(GetAttackRange());
	const bool bPickFrontMost = TargetingStrategy == ETDTargetingStrategy::FrontMost;

	AActor* BestTarget = nullptr;
	float BestDistanceSq = TNumericLimits<float>::Max();
	float BestRemaining = TNumericLimits<float>::Max();

	// 按 Tag 找而不是按类找：调试假人和 12.09 的 ATDEnemyBase 打同一个 Tag 就能被锁定
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Candidate = *It;
		if (!IsValid(Candidate) || Candidate == this || !TDTagHelper::HasTag(Candidate, TDTags::TD_Enemy))
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(Origin, Candidate->GetActorLocation());
		if (DistSq > RangeSq)
		{
			continue;
		}

		if (bPickFrontMost)
		{
			const float Remaining = GetRemainingPathDistance(Candidate);
			// 越靠前越好；剩余路程一样（两个怪叠在同一处）才按远近兜底，免得每轮扫描来回换人
			const bool bBetter = Remaining < BestRemaining - KINDA_SMALL_NUMBER
				|| (FMath::IsNearlyEqual(Remaining, BestRemaining) && DistSq < BestDistanceSq);
			if (!bBetter)
			{
				continue;
			}

			BestRemaining = Remaining;
		}
		else if (DistSq >= BestDistanceSq)
		{
			continue;
		}

		BestDistanceSq = DistSq;
		BestTarget = Candidate;
	}

	if (BestTarget == CurrentTarget.Get())
	{
		return;
	}

	CurrentTarget = BestTarget;

	if (BestTarget)
	{
		// 距终点一起打出来，方便确认「最前」真的选的是领头的那个
		const FString Message = bPickFrontMost
			? FString::Printf(
				TEXT("[Tower] 锁定 %s（%.0f cm，距终点 %.0f cm）"),
				*BestTarget->GetName(),
				FMath::Sqrt(BestDistanceSq),
				GetRemainingPathDistance(BestTarget))
			: FString::Printf(TEXT("[Tower] 锁定 %s（%.0f cm）"), *BestTarget->GetName(), FMath::Sqrt(BestDistanceSq));

		Debug::Print(Message, TEXT("Tower.Target"), 3.f, FColor::Green);
	}
	else
	{
		Debug::Print(TEXT("[Tower] 射程内无目标"), TEXT("Tower.Target"), 3.f, FColor::Cyan);
	}
}

float ATDTowerBase::GetRemainingPathDistance(const AActor* Candidate) const
{
	// 有路径组件就信它的进度（服务器推进、客户端拿复制值）：单位统一成 cm，才能和下一条估算比大小
	if (const UTDPathFollowComponent* PathFollow = Candidate->FindComponentByClass<UTDPathFollowComponent>())
	{
		return PathFollow->GetRemainingDistance();
	}

	// 没挂路径组件的目标（调试假人、以后的飞行怪）按到终点的直线距离估，够用且不用做样条投影
	const ATDPathSpline* PathSpline = ResolveTargetingPath();
	if (!PathSpline)
	{
		return 0.f;
	}

	return FVector::Dist(Candidate->GetActorLocation(), PathSpline->GetLocationAtDistance(PathSpline->GetPathLength()));
}

ATDPathSpline* ATDTowerBase::ResolveTargetingPath() const
{
	if (!TargetingPath.IsValid())
	{
		TargetingPath = ATDPathSpline::FindFirstInWorld(this);
	}

	return TargetingPath.Get();
}

void ATDTowerBase::ValidateCurrentTarget()
{
	if (!IsWithinRange(CurrentTarget.Get()))
	{
		CurrentTarget = nullptr;
		// 清掉冷却，下一帧立刻重找，不然丢目标后要空等一个间隔
		ScanCooldown = 0.f;
	}
}

bool ATDTowerBase::IsWithinRange(const AActor* Target) const
{
	return Target && FVector::DistSquared(GetActorLocation(), Target->GetActorLocation()) <= FMath::Square(GetAttackRange());
}

void ATDTowerBase::FaceTarget(float DeltaSeconds)
{
	const AActor* Target = CurrentTarget.Get();
	if (!Target)
	{
		return;
	}

	FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	ToTarget.Z = 0.f;
	if (ToTarget.IsNearlyZero())
	{
		return;
	}

	const FRotator Desired(0.f, ToTarget.Rotation().Yaw, 0.f);
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), Desired, DeltaSeconds, GetTurnSpeed()));
}

/**********************************************************************/
/*                               Firing                               */
/**********************************************************************/

void ATDTowerBase::TryFire()
{
	AActor* Target = CurrentTarget.Get();
	if (!IsValid(Target))
	{
		return;
	}

	// 伤害只在服务器落地；事件发在客户端也只会去激活自己那份没有能力的 ASC
	if (!HasAuthority() || !AbilitySystemComp || !AttackEventTag.IsValid())
	{
		return;
	}

	FGameplayEventData Payload;
	Payload.EventTag = AttackEventTag;
	Payload.Instigator = this;
	Payload.Target = Target;

	// 直接走 ASC 的事件入口（SendGameplayEventToActor 内部就是这一句），少一层蓝图库跳转
	AbilitySystemComp->HandleGameplayEvent(AttackEventTag, &Payload);
}

/**********************************************************************/
/*                              Tower Def                             */
/**********************************************************************/

void ATDTowerBase::ApplyTowerDef()
{
	const UGeDataTableSubsystem* DataTables = UGeDataTableSubsystem::Get();
	const FTDTowerDef* TowerDef = (DataTables && TowerTag.IsValid())
		? DataTables->FindRow<FTDTowerDef>(FName(TDTowerDefs::TableId), TowerTag.GetTagName())
		: nullptr;

	if (!TowerDef)
	{
		// 同一个塔类只报一次：一波塔都是同一种，别逐座刷屏。表还没建也能进 PIE 先看别的
		static TSet<FName> WarnedClasses;
		const FName ClassName = GetClass()->GetFName();
		if (!WarnedClasses.Contains(ClassName))
		{
			WarnedClasses.Add(ClassName);
			Debug::Print(
				FString::Printf(
					TEXT("[Tower] %s 的 TowerTag「%s」在 DT_Actor_Tower 里没有行，用 C++ 默认值"),
					*ClassName.ToString(),
					*TowerTag.ToString()),
				TEXT("TD.TowerData.MissingRow"),
				8.f,
				FColor::Orange);
		}

		return;
	}

	TargetingStrategy = TowerDef->TargetingStrategy;
	TargetScanInterval = FMath::Max(TowerDef->TargetScanInterval, 0.01f);
	AttackEventTag = TowerDef->AttackEventTag;

	ApplyTowerDefValues(*TowerDef);
}

void ATDTowerBase::ApplyTowerDefValues(const FTDTowerDef& TowerDef)
{
	// 基类没有独有字段；投射物塔在这里补炮口插槽
}

/**********************************************************************/
/*                            Data Access                             */
/**********************************************************************/

int32 ATDTowerBase::GetCostOfClass() const
{
	// 读表而不是读 ASC：客户端的属性要等 ServerSideInit 在服务器跑完再复制过来，之前读恒为 0
	const UPA_AbilitySystemGenerics_TD_Tower* Generics = GetDefault<UPA_AbilitySystemGenerics_TD_Tower>();
	const UDataTable* Table = Generics ? Generics->GetBaseStatDataTable() : nullptr;
	if (!Table)
	{
		return 0;
	}

	// 按 GetClass() 而不是 StaticClass()：表里的行填的是蓝图类，拿父类去比永远是 0
	const UClass* TowerClass = GetClass();

	for (const TPair<FName, uint8*>& DataPair : Table->GetRowMap())
	{
		// 暴力cast，不做检查，「我知道这段内存是什么，别拦我」
		const FBaseStats* Row = reinterpret_cast<const FBaseStats*>(DataPair.Value);
		if (Row && Row->ActorClass == TowerClass)
		{
			return FMath::RoundToInt(Row->BaseGold);
		}
	}

	return 0;
}

ATDPlayerStateBase* ATDTowerBase::GetOwnerPlayerState() const
{
	// 塔的 Owner 是造它的控制器（SpawnTowerOnServer 里设的），归属顺着这条链取，不用另存一份会漂的副本
	const AController* OwningController = Cast<AController>(GetOwner());
	return OwningController ? OwningController->GetPlayerState<ATDPlayerStateBase>() : nullptr;
}

float ATDTowerBase::GetAttackRange() const
{
	return AttributeSet ? AttributeSet->GetAttackRange() : 0;
}

float ATDTowerBase::GetAttackInterval() const
{
	return AttributeSet ? AttributeSet->GetAttackInterval() : 0;
}

float ATDTowerBase::GetTurnSpeed() const
{
	return AttributeSet ? AttributeSet->GetTurnSpeed() : 0;
}

/**********************************************************************/
/*                            Presentation                            */
/**********************************************************************/

void ATDTowerBase::StartIdleAnimation()
{
	if (!BodyMesh || !IdleAnimation)
	{
		return;
	}

	BodyMesh->PlayAnimation(IdleAnimation, true);
}

void ATDTowerBase::DrawDebugRange() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 抬 5cm 免得和地面 z-fighting；Y/Z 轴给成 XY 平面，圈才躺在地上
	const FVector Center = GetActorLocation() + FVector(0.f, 0.f, 5.f);
	DrawDebugCircle(World, Center, GetAttackRange(), 64, FColor(0, 180, 255), false, 0.f, 0, 2.f,
		FVector(1.f, 0.f, 0.f), FVector(0.f, 1.f, 0.f), false);
}
