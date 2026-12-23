#include "Actors/Tower/TDTowerBase.h"

#include "Abilities/GameplayAbility.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "AttributeSets/GeAttributeSetBase.h"
#include "Comps/GeAbilitySystemComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimationAsset.h"
#include "Data/PA_AbilitySystemGenerics_TD_Tower.h"
#include "DeveloperSettings/TDGameSettings.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Types/GeAbilityDef.h"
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
#include "Types/TDTowerUpgradeDef.h"
#include "Tags/TDTags.h"
#include "UObject/ConstructorHelpers.h"
#include "Utils/GeDebugHelper.h"
#include "Utils/GeMeshHelper.h"
#include "Utils/GeWorldHelper.h"
#include "Utils/TDTagHelper.h"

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

	RangeIndicator = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RangeIndicator"));
	RangeIndicator->SetupAttachment(Root);
	RangeIndicator->SetMobility(EComponentMobility::Movable);
	RangeIndicator->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RangeIndicator->SetGenerateOverlapEvents(false);
	RangeIndicator->SetCastShadow(false);
	RangeIndicator->SetCanEverAffectNavigation(false);
	RangeIndicator->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> RangePlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (RangePlaneMesh.Succeeded())
	{
		RangeIndicator->SetStaticMesh(RangePlaneMesh.Object);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RangeRingMaterial(
		TEXT("/Game/_Blueprints/Materials/M_TD_RangeRing.M_TD_RangeRing"));
	if (RangeRingMaterial.Succeeded())
	{
		RangeIndicator->SetMaterial(0, RangeRingMaterial.Object);
	}

	// 只为 GetActorBounds 服务（引擎的 Attribute 调试 HUD 靠它定位文字），不挡任何东西
	BoundsBox = CreateDefaultSubobject<UBoxComponent>(TEXT("BoundsBox"));
	BoundsBox->SetupAttachment(Root);
	BoundsBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BoundsBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	BoundsBox->SetGenerateOverlapEvents(false);
	BoundsBox->SetBoxExtent(FVector(60.f, 60.f, 110.f));

	AbilitySystemComp = CreateDefaultSubobject<UGeAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AttributeSet = CreateDefaultSubobject<UGeAttributeSetBase>(TEXT("AttributeSet"));

	// 塔也是纯 C++ 类：直接用 C++ 定义的塔 PA（CDO 就是唯一那份配置），AttackDamage 等数值走属性表
	AbilitySystemComp->SetAbilitySystemGenerics(GetMutableDefault<UPA_AbilitySystemGenerics_TD_Tower>());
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

	// 归属存 PlayerState：控制器只复制给本人（bOnlyRelevantToOwner），别人客户端上塔的 Owner 是空的
	if (HasAuthority() && !bGhost)
	{
		if (const AController* OwningController = Cast<AController>(GetOwner()))
		{
			OwnerPlayerState = OwningController->GetPlayerState<ATDPlayerStateBase>();
		}
	}

	// 生成阶段套过就不再套；没套过的是客户端复制来的塔和关卡里手摆的塔，这里补一次
	// 顺序不能动：能力要先进 BasicAbilities，ServerSideInit 才授予
	if (!bTowerDefApplied)
	{
		ApplyTowerDef();
	}

	if (AbilitySystemComp)
	{
		// 属性表按 tag 认人（三座塔共用一个类）
		AbilitySystemComp->InitAbilityActorInfo(this, this);

		// 属性只在服务器初始化：客户端等复制
		if (HasAuthority())
		{
			AbilitySystemComp->ServerSideInit();
		}

		// 射程变了（升级 / GE / 复制到客户端）就地刷射程圈，不每帧轮询
		AbilitySystemComp->GetGameplayAttributeValueChangeDelegate(
			UGeAttributeSetBase::GetAttackRangeAttribute()
		).AddUObject(
			this, &ThisClass::HandleAttackRangeChanged
		);
	}

	StartIdleAnimation();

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
	DOREPLIFETIME(ATDTowerBase, OwnerPlayerState);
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

	if (RangeIndicator && RangeIndicator->IsVisible())
	{
		UpdateRangeIndicator();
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
	GeMesh::ApplyMaterialToAllSlots(BodyMesh, InMaterial);
	GeMesh::ApplyMaterialToAllSlots(WeaponMesh, InMaterial);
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
	if (!HasAuthority() || !AbilitySystemComp || TriggerFireEventTags.IsEmpty())
	{
		return;
	}

	FGameplayEventData Payload;

	Payload.Instigator = this;
	Payload.Target = Target;

	// 直接走 ASC 的事件入口（SendGameplayEventToActor 内部就是这一句），少一层蓝图库跳转
	// 一个塔可以挂好几个能力，逐个事件发；每个能力自己判冷却
	for (const FGameplayTag& EventTag : TriggerFireEventTags)
	{
		Payload.EventTag = EventTag;
		AbilitySystemComp->HandleGameplayEvent(EventTag, &Payload);
	}
}

/**********************************************************************/
/*                              Tower Def                             */
/**********************************************************************/

void ATDTowerBase::SetupFromTowerDef(FGameplayTag InTowerTag)
{
	SetActorTag(InTowerTag);
	ApplyTowerDef();
}

void ATDTowerBase::ApplyTowerDefValues(const FTDTowerDef& TowerDef)
{
	// 基类没有独有字段；投射物塔在这里补炮口插槽
}

void ATDTowerBase::ApplyTowerAppearance(const FTDTowerDef& TowerDef)
{
	if (USkeletalMesh* Mesh = TowerDef.BodyMesh.LoadSynchronous())
	{
		BodyMesh->SetSkeletalMesh(Mesh);
	}

	if (UStaticMesh* Mesh = TowerDef.WeaponMesh.LoadSynchronous())
	{
		WeaponMesh->SetStaticMesh(Mesh);
	}

	if (UMaterialInterface* Material = TowerDef.BodyMaterial.LoadSynchronous())
	{
		BodyMesh->SetMaterial(0, Material);
	}

	if (UAnimationAsset* Animation = TowerDef.IdleAnimation.LoadSynchronous())
	{
		IdleAnimation = Animation;
	}
}

void ATDTowerBase::GrantTowerAbilities(const FTDTowerDef& TowerDef)
{
	if (!AbilitySystemComp)
	{
		return;
	}

	GrantedAbilityClasses = ResolveTowerAbilityClasses(TowerDef);

	// 出生这批只往 BasicAbilities 里排，真正的授予由随后的 ServerSideInit → GiveInitialAbilities 做
	for (const TSubclassOf<UGameplayAbility>& AbilityClass : GrantedAbilityClasses)
	{
		AbilitySystemComp->AddBasicAbility(AbilityClass);
	}
}

TArray<TSubclassOf<UGameplayAbility>> ATDTowerBase::ResolveTowerAbilityClasses(const FTDTowerDef& TowerDef) const
{
	// 塔不认识 GA 类：按 tag 查能力表拿到实现类
	TArray<TSubclassOf<UGameplayAbility>> AbilityClasses;
	for (const FGameplayTag& AbilityTag : TowerDef.BasicAbilityTags)
	{
		const FGeAbilityDef* AbilityDef = GeAbilityDefs::Find(AbilityTag);
		if (!AbilityDef || !AbilityDef->AbilityClass)
		{
			Debug::Print(
				FString::Printf(TEXT("[Tower] 能力「%s」在 DT_AbilityDefs 里没有行（或没填 AbilityClass）"), *AbilityTag.ToString()),
				TEXT("TD.TowerData.MissingAbility"),
				6.f,
				FColor::Orange);
			continue;
		}

		AbilityClasses.Add(AbilityDef->AbilityClass);
	}

	return AbilityClasses;
}

void ATDTowerBase::RefreshTowerAbilities(const FTDTowerDef& TowerDef)
{
	if (!HasAuthority() || bGhost || !AbilitySystemComp)
	{
		return;
	}

	const TArray<TSubclassOf<UGameplayAbility>> NewClasses = ResolveTowerAbilityClasses(TowerDef);

	// 差量替换：只清「旧有、新没有」的，只授「新有、旧没有」的；两级共用的那条 GA 原样保留，
	// 不然 ClearAbility 会把正在激活的它 End 掉（冷却 GE 虽然还在 ASC 上，但实例状态会重置）
	TArray<TSubclassOf<UGameplayAbility>> ClassesToRemove;
	for (const TSubclassOf<UGameplayAbility>& OldClass : GrantedAbilityClasses)
	{
		if (!NewClasses.Contains(OldClass))
		{
			ClassesToRemove.Add(OldClass);
		}
	}

	if (ClassesToRemove.Num() > 0)
	{
		// 先拷贝再遍历：ClearAbility 会改 ActivatableAbilities 数组
		const TArray<FGameplayAbilitySpec> GrantedSpecs = AbilitySystemComp->GetActivatableAbilities();
		for (const FGameplayAbilitySpec& Spec : GrantedSpecs)
		{
			if (!Spec.Ability)
			{
				continue;
			}

			const TSubclassOf<UGameplayAbility> SpecClass(Spec.Ability->GetClass());
			if (ClassesToRemove.Contains(SpecClass))
			{
				AbilitySystemComp->ClearAbility(Spec.Handle);
			}
		}
	}

	for (const TSubclassOf<UGameplayAbility>& NewClass : NewClasses)
	{
		if (!GrantedAbilityClasses.Contains(NewClass))
		{
			AbilitySystemComp->GrantAbilityByClass(NewClass);
		}
	}

	GrantedAbilityClasses = NewClasses;
}

void ATDTowerBase::ApplyTowerDefLook(const FTDTowerDef& TowerDef)
{
	TargetingStrategy = TowerDef.TargetingStrategy;
	TargetScanInterval = FMath::Max(TowerDef.TargetScanInterval, 0.01f);
	// 表里没配事件就保留 C++ 默认（单个 Ge.Event.Shoot）
	if (!TowerDef.AttackAbilitiesEventTags.IsEmpty())
	{
		TriggerFireEventTags = TowerDef.AttackAbilitiesEventTags;
	}

	ApplyTowerAppearance(TowerDef);
	ApplyTowerDefValues(TowerDef);
}

void ATDTowerBase::ApplyTowerDef()
{
	// 生成阶段和 BeginPlay 都会走到这里，能力重复排进 BasicAbilities 会被 GiveAbility 授予两次
	if (bTowerDefApplied)
	{
		return;
	}

	const FTDTowerDef* TowerDef = TDTowerDefs::Find(ActorTag);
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
					TEXT("[Tower] %s 的 ActorTag「%s」在 DT_Actor_Tower 里没有行，用 C++ 默认值"),
					*ClassName.ToString(),
					*ActorTag.ToString()),
				TEXT("TD.TowerData.MissingRow"),
				8.f,
				FColor::Orange);
		}

		return;
	}

	ApplyTowerDefLook(*TowerDef);

	// 出生这批能力只排队一次（ServerSideInit 授予）；升级换级由 RefreshTowerAbilities 做差量替换
	if (HasAuthority() && !bGhost)
	{
		GrantTowerAbilities(*TowerDef);
	}

	bTowerDefApplied = true;
}

/**********************************************************************/
/*                            Tower Level                             */
/**********************************************************************/

int32 ATDTowerBase::GetTowerLevel() const
{
	return TDTowerUpgradeDefs::GetLevelNumber(ActorTag);
}

int32 ATDTowerBase::GetMaxLevel() const
{
	return TDTowerUpgradeDefs::GetMaxLevel(ActorTag);
}

int32 ATDTowerBase::GetUpgradeCost() const
{
	const FTDTowerUpgradeDef* Upgrade = TDTowerUpgradeDefs::Find(ActorTag);
	return Upgrade ? FMath::Max(0, Upgrade->UpgradeCost) : 0;
}

int32 ATDTowerBase::GetInvestedGold() const
{
	// 已投入 = 1 级造价 + 沿升级链已付的升级费（表很小，两端各自算，结果一致）
	const FGameplayTag RootTag = TDTowerUpgradeDefs::FindRootTag(ActorTag);
	return GetCost(RootTag) + TDTowerUpgradeDefs::SumUpgradeCost(RootTag, ActorTag);
}

int32 ATDTowerBase::GetSellRefund() const
{
	return FMath::RoundToInt(GetInvestedGold() * GetDefault<UTDGameSettings>()->SellRefundRatio);
}

bool ATDTowerBase::CanUpgrade(FString* OutReason) const
{
	if (bGhost)
	{
		if (OutReason)
		{
			*OutReason = TEXT("预览中的塔不能升级");
		}
		return false;
	}

	const FTDTowerUpgradeDef* Upgrade = TDTowerUpgradeDefs::Find(ActorTag);
	if (!Upgrade || !Upgrade->ToTag.IsValid())
	{
		if (OutReason)
		{
			*OutReason = TEXT("已满级");
		}
		return false;
	}

	const ATDPlayerStateBase* PlayerState = GetOwnerPlayerState();
	if (!PlayerState)
	{
		if (OutReason)
		{
			*OutReason = TEXT("这座塔没有归属玩家");
		}
		return false;
	}

	if (!PlayerState->CanAfford(Upgrade->UpgradeCost))
	{
		if (OutReason)
		{
			*OutReason = FString::Printf(TEXT("金币不够（需要 %d，现有 %d）"), Upgrade->UpgradeCost, PlayerState->GetGold());
		}
		return false;
	}

	return true;
}

void ATDTowerBase::RequestUpgrade()
{
	if (GeWorld::IsPaused(this))
	{
		Debug::Print(TEXT("[Tower] 已暂停，不能升级"), TEXT("TD.Tower.Level"), 3.f, FColor::Yellow);
		return;
	}

	FString Reason;
	if (!CanUpgrade(&Reason))
	{
		Debug::Print(FString::Printf(TEXT("[Tower] 不能升级：%s"), *Reason), TEXT("TD.Tower.Level"), 3.f, FColor::Red);
		return;
	}

	ServerRequestUpgrade();
}

void ATDTowerBase::RequestSell()
{
	if (bGhost)
	{
		return;
	}

	if (GeWorld::IsPaused(this))
	{
		Debug::Print(TEXT("[Tower] 已暂停，不能出售"), TEXT("TD.Tower.Level"), 3.f, FColor::Yellow);
		return;
	}

	if (!GetOwnerPlayerState())
	{
		Debug::Print(TEXT("[Tower] 这座塔没有归属玩家，不能出售"), TEXT("TD.Tower.Level"), 3.f, FColor::Red);
		return;
	}

	ServerRequestSell();
}

void ATDTowerBase::ServerRequestUpgrade_Implementation()
{
	if (GeWorld::IsPaused(this))
	{
		return;
	}

	// 客户端已经预判过，但金币是复制下来的可能过期，服务器必须再判一遍
	FString Reason;
	if (!CanUpgrade(&Reason))
	{
		Debug::Print(FString::Printf(TEXT("[Tower] 服务器拒绝升级：%s"), *Reason),
			TEXT("TD.Tower.Level.Server"), 3.f, FColor::Red);
		return;
	}

	ATDPlayerStateBase* PlayerState = GetOwnerPlayerState();
	const FTDTowerUpgradeDef* Upgrade = TDTowerUpgradeDefs::Find(ActorTag);
	if (!PlayerState || !Upgrade)
	{
		return;
	}

	const int32 Cost = FMath::Max(0, Upgrade->UpgradeCost);
	PlayerState->ServerTrySpendGold(Cost);
	if (!ApplyUpgradeLevel(*Upgrade))
	{
		PlayerState->ServerAddGold(Cost);
		Debug::Print(TEXT("[Tower] 升级数据缺失，金币已退回"), TEXT("TD.Tower.Level.Server"), 3.f, FColor::Red);
		return;
	}

	Debug::Print(FString::Printf(TEXT("[Tower] %s 升到 %d 级（花费 %d）"), *GetName(), GetTowerLevel(), Cost),
		TEXT("TD.Tower.Level.Server"), 3.f, FColor::Green);
}

void ATDTowerBase::ServerRequestSell_Implementation()
{
	if (bGhost || GeWorld::IsPaused(this))
	{
		return;
	}

	ATDPlayerStateBase* PlayerState = GetOwnerPlayerState();
	if (!PlayerState)
	{
		Debug::Print(TEXT("[Tower] 出售失败：没有归属玩家"), TEXT("TD.Tower.Level.Server"), 3.f, FColor::Orange);
		return;
	}

	const int32 Refund = GetSellRefund();
	PlayerState->ServerAddGold(Refund);
	Debug::Print(FString::Printf(TEXT("[Tower] 出售 %s，返还 %d"), *GetName(), Refund),
		TEXT("TD.Tower.Level.Server"), 3.f, FColor::Green);

	// 格子占用由 EndPlay 的 ReleaseOccupation 释放；塔没了以后控制器下一帧清掉选中
	Destroy();
}

void ATDTowerBase::HandleActorTagChanged()
{
	// 客户端收到新身份 tag（服务器自己改完也会直接调它）：按新 tag 重套外观，属性等属性集复制
	if (bGhost || !HasActorBegunPlay())
	{
		return;
	}

	if (const FTDTowerDef* TowerDef = TDTowerDefs::Find(ActorTag))
	{
		ApplyTowerDefLook(*TowerDef);
	}

	// 升级后属性可能比 tag 晚到（客户端）：这里先刷一次，属性到齐再走属性委托
	if (RangeIndicator && RangeIndicator->IsVisible())
	{
		UpdateRangeIndicator();
	}

	OnTowerChanged.Broadcast();
}

bool ATDTowerBase::ApplyUpgradeLevel(const FTDTowerUpgradeDef& UpgradeDef)
{
	const FTDTowerDef* NextTowerDef = TDTowerDefs::Find(UpgradeDef.ToTag);
	if (!NextTowerDef || !AbilitySystemComp)
	{
		return false;
	}

	// 属性的身份 tag 换成新级；属性行缺了就换回旧 tag（外观也跟着还原），别留下半升级状态
	const FGameplayTag OldTag = ActorTag;
	SetActorTag(UpgradeDef.ToTag);
	if (!AbilitySystemComp->ReinitializeBaseAttributes())
	{
		SetActorTag(OldTag);
		if (const FTDTowerDef* OldTowerDef = TDTowerDefs::Find(OldTag))
		{
			ApplyTowerDefLook(*OldTowerDef);
		}
		return false;
	}

	// 升级不掉血，属性按新等级重置后把当前血量拉满
	AbilitySystemComp->ApplyFullStatsEffect();
	// 新等级可以配自己的 GA（BasicAbilityTags）：按新表做差量替换，同一套就不重授
	RefreshTowerAbilities(*NextTowerDef);
	HandleActorTagChanged();
	return true;
}

/**********************************************************************/
/*                            Data Access                             */
/**********************************************************************/

ATDPlayerStateBase* ATDTowerBase::GetOwnerPlayerState() const
{
	// 归属是复制的 PlayerState：控制器只复制给本人，顺 Owner 链在别人客户端上会取空
	if (OwnerPlayerState)
	{
		return OwnerPlayerState;
	}

	// 服务器上字段还没填（出生早于 BeginPlay / 手摆塔）：顺 Owner 链现取
	if (HasAuthority())
	{
		const AController* OwningController = Cast<AController>(GetOwner());
		return OwningController ? OwningController->GetPlayerState<ATDPlayerStateBase>() : nullptr;
	}

	return nullptr;
}

int32 ATDTowerBase::GetCost(FGameplayTag InTowerTag) const
{
	// 读表而不是读 ASC：客户端的属性要等 ServerSideInit 在服务器跑完再复制过来，之前读恒为 0
	const UPA_AbilitySystemGenerics_TD_Tower* Generics = GetDefault<UPA_AbilitySystemGenerics_TD_Tower>();
	const UDataTable* Table = Generics ? Generics->GetBaseStatDataTable() : nullptr;
	if (!Table || !InTowerTag.IsValid())
	{
		return 0;
	}

	// 行键只有身份 tag（三座塔共用一个类，造价靠它区分）；没这行就是 0 = 免费，调用方自己会打屏
	for (const TPair<FName, uint8*>& DataPair : Table->GetRowMap())
	{
		// 暴力cast，不做检查，「我知道这段内存是什么，别拦我」
		const FBaseStats* Row = reinterpret_cast<const FBaseStats*>(DataPair.Value);
		if (Row && Row->ActorTag == InTowerTag)
		{
			return FMath::RoundToInt(Row->BaseGold);
		}
	}

	return 0;
}

float ATDTowerBase::GetAttackDamage() const
{
	return AttributeSet ? AttributeSet->GetAttackDamage() : 0;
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

void ATDTowerBase::SetRangeIndicatorVisible(bool bVisible)
{
	if (!RangeIndicator)
	{
		return;
	}

	RangeIndicator->SetVisibility(bVisible);
	if (bVisible)
	{
		UpdateRangeIndicator();
	}
}

FBox ATDTowerBase::GetSelectionBounds() const
{
	FBox Bounds(ForceInit);
	TArray<UPrimitiveComponent*> PrimitiveComponents;
	GetComponents(PrimitiveComponents);
	for (UPrimitiveComponent* Component : PrimitiveComponents)
	{
		if (Component && Component != RangeIndicator.Get())
		{
			Bounds += Component->Bounds.GetBox();
		}
	}
	return Bounds;
}

void ATDTowerBase::UpdateRangeIndicator() const
{
	// 圈铺在网格平面上、路砖顶（10）之上，别贴在台面：台子 60 高，贴台面看起来像悬空
	const float Range = FMath::Max(0.f, GetAttackRange());
	const FVector Loc = GetActorLocation();
	const float GroundZ = Grid ? Grid->CellToWorld(PlacementCell).Z : Loc.Z;
	RangeIndicator->SetRelativeLocation(FVector(0.f, 0.f, GroundZ + 12.f - Loc.Z));
	RangeIndicator->SetRelativeScale3D(FVector(Range / 50.f, Range / 50.f, 1.f));
}

void ATDTowerBase::HandleAttackRangeChanged(const FOnAttributeChangeData& Data)
{
	if (RangeIndicator && RangeIndicator->IsVisible())
	{
		UpdateRangeIndicator();
	}
}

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
