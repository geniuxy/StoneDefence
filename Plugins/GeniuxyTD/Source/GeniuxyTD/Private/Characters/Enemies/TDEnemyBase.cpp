#include "Characters/Enemies/TDEnemyBase.h"

#include "Actors/Tower/TDTowerBase.h"
#include "Animation/AnimationAsset.h"
#include "Comps/GeAbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Effects/GrantTag/GE_Stagger.h"
#include "Frameworks/GameStates/TDGameStateBase.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Path/TDPathFollowComponent.h"
#include "Tags/TDTags.h"
#include "Utils/GeDebugHelper.h"
#include "Utils/GeGameplayCueHelper.h"
#include "Utils/TDTagHelper.h"
#include "UObject/ConstructorHelpers.h"
#include "Wave/TDWaveSubsystem.h"

ATDEnemyBase::ATDEnemyBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 状态机（僵直判定 / 到点周期攻击）在 Tick 里推进
	PrimaryActorTick.bCanEverTick = true;

	// 朝向由推进组件 / 飞行自己算，别让控制器转向抢（以后挂 AIController 也一样）
	bUseControllerRotationYaw = false;

	// 位置由推进组件两端各自算（服务器推进距离、客户端插值），别再复制 Transform，不然两边抢着写位置
	SetReplicatingMovement(false);

	// 每秒只同步一个推进距离，30Hz 足够插值（默认 100Hz 纯浪费带宽）
	NetUpdateFrequency = 30.f;

	// 身份 tag = 属性表的行键
	CharacterTag = TDTags::TD_Enemy_Minion;

	PathFollow = CreateDefaultSubobject<UTDPathFollowComponent>(TEXT("PathFollow"));

	PlaceholderMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderMesh"));
	PlaceholderMesh->SetupAttachment(GetCapsuleComponent());
	PlaceholderMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlaceholderMesh->SetGenerateOverlapEvents(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		PlaceholderMesh->SetStaticMesh(CylinderMesh.Object);
	}

	// 引擎圆柱是直径 100、高 100 且轴心在正中；缩成正好包住默认胶囊（直径 68、高 176）
	PlaceholderMesh->SetRelativeScale3D(FVector(0.68f, 0.68f, 1.76f));
}

void ATDEnemyBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// 蓝图配了骨骼网格就说明有真身了，占位圆柱让位
	PlaceholderMesh->SetVisibility(GetMesh()->GetSkeletalMeshAsset() == nullptr);
}

void ATDEnemyBase::BeginPlay()
{
	Super::BeginPlay();

	// 位移全部由推进组件直接摆位置，CharacterMovement 只留胶囊当碰撞体
	GetCharacterMovement()->DisableMovement();

	// 服务器是 Spawn 时写好的 tag，客户端拿到的是复制下来的：
	// 两端都在这里查同一行、各自套外观（网格不复制）
	ApplyEnemyAppearance();

	// 塔只认 Tag 不认类
	TDTagHelper::AddLooseTag(this, TDTags::TD_Enemy);

	PathFollow->OnPathFinished.AddUObject(this, &ATDEnemyBase::HandlePathFinished);
}

void ATDEnemyBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// 状态推进只在服务器：客户端看复制下来的状态和属性表现
	if (!HasAuthority())
	{
		return;
	}

	// 僵直：GE（UGE_Stagger）挂的标签期间不推进也不攻击，GE 到期自动恢复
	if (IsStaggered())
	{
		return;
	}

	if (EnemyState != ETDEnemyState::Attacking)
	{
		return;
	}

	BaseAttackCooldown -= DeltaSeconds;
	if (BaseAttackCooldown <= 0.f)
	{
		// 攻击节奏只认属性表（DT_EnemyBaseStats 的 BaseAttackInterval）
		BaseAttackCooldown = FMath::Max(GetAttackInterval(), 0.05f);
		ApplyBaseDamageOnce();
	}
}

void ATDEnemyBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ATDEnemyBase, EnemyState);
}

/**********************************************************************/
/*                             Appearance                             */
/**********************************************************************/

void ATDEnemyBase::ApplyEnemyAppearance()
{
	const FTDEnemyDef* EnemyDef = TDEnemyDefs::Find(CharacterTag);
	if (!EnemyDef)
	{
		return;
	}

	if (USkeletalMesh* LoadedMesh = EnemyDef->BodyMesh.LoadSynchronous())
	{
		GetMesh()->SetSkeletalMesh(LoadedMesh);
	}

	if (UMaterialInterface* Material = EnemyDef->BodyMaterial.LoadSynchronous())
	{
		GetMesh()->SetMaterial(0, Material);
	}

	// 单节点循环播放（和塔的待机动画一个路子）：敌人位移不走 CharacterMovement，
	// UGeAnimInstanceBase 拿到的速度恒为 0，状态机等 12.24 再接 ABP
	if (UAnimationAsset* Animation = EnemyDef->MoveAnimation.LoadSynchronous())
	{
		if (GetMesh()->GetSkeletalMeshAsset())
		{
			GetMesh()->PlayAnimation(Animation, true);
		}
	}

	// 表里配了网格（或蓝图自带网格）就让占位圆柱让位
	PlaceholderMesh->SetVisibility(GetMesh()->GetSkeletalMeshAsset() == nullptr);
}

/**********************************************************************/
/*                             AI State                               */
/**********************************************************************/

void ATDEnemyBase::SetEnemyState(ETDEnemyState NewState)
{
	if (EnemyState == NewState)
	{
		return;
	}

	EnemyState = NewState;
}

void ATDEnemyBase::OnRep_EnemyState()
{
}

void ATDEnemyBase::HandleArrived()
{
	// 到点行为查表：缺行按「攻击基地」处理（不同行可以一型打基地、一型自爆）
	const FTDEnemyDef* EnemyDef = TDEnemyDefs::Find(CharacterTag);
	const bool bExplode = EnemyDef && EnemyDef->ArriveBehavior == ETDEnemyArriveBehavior::Explode;

	if (bExplode)
	{
		SetEnemyState(ETDEnemyState::Exploding);
		ApplyBaseDamageOnce();
		NotifyWaveRemoved();
		Destroy();
		return;
	}

	// 停在终点打基地：进状态先等一个 AttackInterval，第一下由 Tick 到点再打
	SetEnemyState(ETDEnemyState::Attacking);
	BaseAttackCooldown = FMath::Max(GetAttackInterval(), 0.05f);
}

void ATDEnemyBase::ApplyBaseDamageOnce()
{
	// 伤害只认属性表（DT_EnemyBaseStats 的 BaseAttackDamage）；没配就算 0，打不动基地也别刷屏
	const int32 Damage = FMath::RoundToInt(GetAttackDamage());
	if (Damage <= 0)
	{
		return;
	}

	if (ATDGameStateBase* TDGameState = GetWorld() ? GetWorld()->GetGameState<ATDGameStateBase>() : nullptr)
	{
		TDGameState->ServerApplyBaseDamage(Damage);
	}
}

/**********************************************************************/
/*                            Hit Feedback                            */
/**********************************************************************/

void ATDEnemyBase::ApplyHitFlash()
{
	if (!HasAuthority())
	{
		return;
	}

	// 闪红时长 = 僵直 GE 的时长：要不要僵直由命中 GE 决定，但闪红每次都播
	const float FlashDuration = UGE_Stagger::GetStaggerSeconds();

	// 闪红借敌人自己的 ASC 多播，各端用同一个时长播（服务器本地也执行）
	if (UGeAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		ASC->NetMulticast_PlayLocalCue(TDTags::TD_Cue_Enemy_Hit, GetActorLocation(), FlashDuration);
	}
	else
	{
		GeGameplayCue::ExecuteLocal(this, TDTags::TD_Cue_Enemy_Hit,
			GeGameplayCue::MakeParams(this, GetActorLocation(), FlashDuration));
	}
}

/**********************************************************************/
/*                             Settlement                             */
/**********************************************************************/

ATDPlayerStateBase* ATDEnemyBase::ResolveKillerPlayerState(const AActor* Killer) const
{
	// 金币是每人一份，所以赏金必须归「谁打死的」：目前唯一的伤害来源是塔，塔记着造它的控制器。
	// 以后若有别的来源（玩家本体、召唤物），在这里补一个分支就行
	if (const ATDTowerBase* KillerTower = Cast<ATDTowerBase>(Killer))
	{
		return KillerTower->GetOwnerPlayerState();
	}

	return nullptr;
}

void ATDEnemyBase::NotifyWaveRemoved()
{
	if (UTDWaveSubsystem* Waves = GetWorld() ? GetWorld()->GetSubsystem<UTDWaveSubsystem>() : nullptr)
	{
		Waves->NotifyEnemyRemoved(this);
	}
}

/**********************************************************************/
/*                              Path End                              */
/**********************************************************************/

void ATDEnemyBase::HandlePathFinished()
{
	// 推进只在服务器跑，这条正常只会在服务器触发；判一次 authority 只是防以后有人手动 Finish
	if (!HasAuthority())
	{
		return;
	}

	HandleArrived();
}

/**********************************************************************/
/*                               Death                                */
/**********************************************************************/

void ATDEnemyBase::OnDeath(AActor* Killer)
{
	// 死亡结算只在服务器做：客户端的属性复制到 0 也会走一遍死亡事件，不挡会重复加钱 / 本地销毁
	if (!HasAuthority())
	{
		return;
	}

	// 金币只在敌人自己的死亡流程里加一次，塔和投射物都不准加
	const int32 Reward = FMath::RoundToInt(GetBounty());
	ATDPlayerStateBase* OwnerPlayerState = ResolveKillerPlayerState(Killer);
	if (OwnerPlayerState)
	{
		OwnerPlayerState->ServerAddGold(Reward);
	}

	NotifyWaveRemoved();

	// 没归属（自爆、环境伤害、击杀者已退出）就不结算，但要把话说明白，别以为是赏金掉了
	Debug::Print(
		FString::Printf(TEXT("[Enemy] %s 被 %s 击杀，赏金 +%d → %s"), *GetName(),
			Killer ? *Killer->GetName() : TEXT("未知"), Reward,
			OwnerPlayerState ? *OwnerPlayerState->GetPlayerName() : TEXT("无归属，未结算")),
		TEXT("TD.Enemy.Death"), 3.f, OwnerPlayerState ? FColor::Green : FColor::Orange);

	Destroy();
}
