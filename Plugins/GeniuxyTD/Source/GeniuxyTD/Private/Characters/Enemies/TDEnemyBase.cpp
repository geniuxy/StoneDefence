#include "Characters/Enemies/TDEnemyBase.h"

#include "Actors/Tower/TDTowerBase.h"
#include "Animation/AnimSequenceBase.h"
#include "AttributeSets/GeAttributeSetBase.h"
#include "Characters/Enemies/TDEnemyAnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Comps/GeAbilitySystemComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Frameworks/GameStates/TDGameStateBase.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayEffectTypes.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Path/TDPathFollowComponent.h"
#include "Tags/TDTags.h"
#include "Utils/GeDebugHelper.h"
#include "Utils/GeTagHelper.h"
#include "UObject/ConstructorHelpers.h"
#include "Wave/TDWaveSubsystem.h"
#include "Widgets/TDWidgetDamageNumber.h"

ATDEnemyBase::ATDEnemyBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 状态机（僵直判定 / 到点周期攻击）在 Tick 里推进
	PrimaryActorTick.bCanEverTick = true;

	// 服务器没有渲染也要推进动画：攻击扣血靠攻击动画上的 AN_AttackBase，服务器不 Tick 动画就永远不扣血
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;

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
	GeTagHelper::AddLooseTag(this, TDTags::TD_Enemy);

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

	// 死了只剩尸体演死亡动画，别再打基地
	if (IsDead())
	{
		return;
	}

	// 僵直：GE（UGE_Stagger）挂的标签期间不推进也不攻击，GE 到期自动恢复
	if (IsStaggered())
	{
		// 受击打断挥击：清掉攻击状态，免得恢复后从头再播一次攻击动作、把 Notify 重复触发一遍
		bAttackSwinging = false;
		AttackSwingRemaining = 0.f;
		return;
	}

	if (EnemyState != ETDEnemyState::Attacking)
	{
		return;
	}

	// 攻击动作状态：持续攻击动画那么久，到点清掉（客户端靠复制的 bAttackSwinging 跟着回待机）
	if (bAttackSwinging)
	{
		AttackSwingRemaining -= DeltaSeconds;
		if (AttackSwingRemaining <= 0.f)
		{
			bAttackSwinging = false;
			AttackSwingRemaining = 0.f;
		}
	}

	BaseAttackCooldown -= DeltaSeconds;
	if (BaseAttackCooldown <= 0.f)
	{
		// 攻击节奏只认属性表（DT_EnemyBaseStats 的 BaseAttackInterval）
		BaseAttackCooldown = FMath::Max(GetAttackInterval(), 0.05f);

		// 进攻击状态播一次攻击动作：扣血由动画上挂的 AN_AttackBase 触发（伤害和挥击对齐）
		const FTDEnemyDef* EnemyDef = TDEnemyDefs::Find(CharacterTag);
		const UAnimSequenceBase* AttackAnim = EnemyDef ? EnemyDef->AttackAnimation.Get() : nullptr;
		if (AttackAnim && FMath::RoundToInt(GetAttackDamage()) > 0)
		{
			bAttackSwinging = true;
			// 状态保持到动画播完（序列 RateScale ≠ 1 时实际时长是 长度 / RateScale，不然状态和画面差一截）
			const float RateScale = AttackAnim->RateScale;
			AttackSwingRemaining = RateScale > KINDA_SMALL_NUMBER ? AttackAnim->GetPlayLength() / RateScale : AttackAnim->GetPlayLength();
		}
	}
}

void ATDEnemyBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ATDEnemyBase, EnemyState);
	DOREPLIFETIME(ATDEnemyBase, bAttackSwinging);
}

/**********************************************************************/
/*                             GAS Setup                              */
/**********************************************************************/

void ATDEnemyBase::BindGASChangeDelegates()
{
	Super::BindGASChangeDelegates();

	// 伤害飘字绑血量变化：服务器改属性时触发，客户端靠属性复制触发同一个委托，两端各弹各的
	if (AbilitySystemComp)
	{
		AbilitySystemComp->GetGameplayAttributeValueChangeDelegate(
			UGeAttributeSetBase::GetHealthAttribute()
		).AddUObject(
			this, &ATDEnemyBase::HandleHealthChanged
		);
	}
}

void ATDEnemyBase::UnBindGASChangeDelegates()
{
	if (AbilitySystemComp)
	{
		AbilitySystemComp->GetGameplayAttributeValueChangeDelegate(
			UGeAttributeSetBase::GetHealthAttribute()
		).RemoveAll(this);
	}

	Super::UnBindGASChangeDelegates();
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

	// 表里配了动画就交给 UTDEnemyAnimInstance 的状态机（走 / 待机 / 攻击 / 受击 / 死亡）
	if (GetMesh()->GetSkeletalMeshAsset())
	{
		RequestEnemyAnimationLoad(*EnemyDef);
	}

	// 表里配了网格（或蓝图自带网格）就让占位圆柱让位
	PlaceholderMesh->SetVisibility(GetMesh()->GetSkeletalMeshAsset() == nullptr);
}

void ATDEnemyBase::RequestEnemyAnimationLoad(const FTDEnemyDef& EnemyDef)
{
	// 五段动画都走软引用：已经在内存里就直接用，没加载就交给 StreamableManager 异步拉（同 ASdCharacterBase 的蒙太奇预载）
	TArray<FSoftObjectPath> AnimationPaths;
	bool bNeedsLoad = false;
	auto CollectPath = [&AnimationPaths, &bNeedsLoad](const auto& SoftAnimation)
	{
		if (!SoftAnimation.IsNull())
		{
			AnimationPaths.Add(SoftAnimation.ToSoftObjectPath());
			bNeedsLoad |= !SoftAnimation.IsValid();
		}
	};
	CollectPath(EnemyDef.MoveAnimation);
	CollectPath(EnemyDef.IdleAnimation);
	CollectPath(EnemyDef.AttackAnimation);
	CollectPath(EnemyDef.HitAnimation);
	CollectPath(EnemyDef.DeathAnimation);

	if (AnimationPaths.IsEmpty())
	{
		// 表里一段动画都没配：停在网格默认姿势，不挂 AnimInstance
		return;
	}

	if (!bNeedsLoad)
	{
		// 同类型怪第二次起资产已经在内存：直接挂 AnimInstance，不过异步
		ApplyEnemyAnimInstance();
		return;
	}

	// 首次加载：这几帧还没有 AnimInstance，先藏住网格免得露骨架 T-Pose；加载完在回调里挂上并恢复显示
	GetMesh()->SetVisibility(false);
	UAssetManager::GetStreamableManager().RequestAsyncLoad(
		AnimationPaths,
		FStreamableDelegate::CreateUObject(this, &ATDEnemyBase::ApplyEnemyAnimInstance)
	);
}

void ATDEnemyBase::ApplyEnemyAnimInstance()
{
	GetMesh()->SetAnimInstanceClass(UTDEnemyAnimInstance::StaticClass());
	GetMesh()->SetVisibility(true);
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

void ATDEnemyBase::HandleArrived()
{
	// 已经死了的尸体走到终点也别再扣血 / 自爆
	if (IsDead())
	{
		return;
	}

	// 到点行为查表：缺行按「攻击基地」处理（不同行可以一型打基地、一型自爆）
	const FTDEnemyDef* EnemyDef = TDEnemyDefs::Find(CharacterTag);
	const bool bExplode = EnemyDef && EnemyDef->ArriveBehavior == ETDEnemyArriveBehavior::Explode;

	if (bExplode)
	{
		SetEnemyState(ETDEnemyState::Exploding);
		ApplyBaseDamageOnce();
		// 自爆：播给所有客户端；方向传敌人身后（-朝向）让爆炸朝来路喷
		if (UGeAbilitySystemComponent* EnemyASC = GetAbilitySystemComponent())
		{
			EnemyASC->NetMulticast_PlayLocalCue(
				TDTags::TD_Cue_Explode, GetActorLocation(), 250.f, -GetActorForwardVector());
		}
		NotifyWaveRemoved();
		// 不能同帧 Destroy：NetMulticast 是排队到帧末才发的，立刻销毁会把 RPC 一起丢掉（客户端看不到自爆特效）
		GetMesh()->SetVisibility(false);
		PlaceholderMesh->SetVisibility(false);
		SetLifeSpan(0.1f);
		return;
	}

	// 停在终点打基地：先立刻挥一刀（冷却归零，下一帧 Tick 起手），之后的节奏按 AttackInterval
	SetEnemyState(ETDEnemyState::Attacking);
	BaseAttackCooldown = 0.f;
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
/*                          Damage Feedback                           */
/**********************************************************************/

void ATDEnemyBase::HandleHealthChanged(const FOnAttributeChangeData& Data)
{
	// 只认掉血：出生满血（0 → Max）和回血都是上涨，不弹数字
	const float Damage = Data.OldValue - Data.NewValue;
	if (Damage < 0.5f)
	{
		return;
	}

	// 飘在头顶上方一点：ACharacter 的 ActorLocation 在胶囊中心
	const float HeadHeight = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
	UTDWidgetDamageNumber::Show(this, GetActorLocation() + FVector(0.f, 0.f, HeadHeight + 30.f), Damage);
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

float ATDEnemyBase::ResolveDeathDuration() const
{
	const FTDEnemyDef* EnemyDef = TDEnemyDefs::Find(CharacterTag);
	// 死亡动画和其它几段一起由外观流程异步拉过，这里 Get() 拿内存里的；没加载上就按没配处理（立即销毁）
	const UAnimSequenceBase* DeathAnim = EnemyDef ? EnemyDef->DeathAnimation.Get() : nullptr;
	// 播完动画再留 DeathHoldTime 秒的尸体，不然一播完就没了显得太突然
	return DeathAnim ? DeathAnim->GetPlayLength() + FMath::Max(EnemyDef->DeathHoldTime, 0.f) : 0.f;
}

void ATDEnemyBase::OnDeath(AActor* Killer)
{
	// 死亡结算只在服务器做：客户端的属性复制到 0 也会走一遍死亡事件，不挡会重复加钱 / 本地销毁
	if (!HasAuthority())
	{
		return;
	}

	// 金币只在敌人自己的死亡流程里加一次，塔和投射物都不准加；
	// 一局结束后残余敌人再死也不结算，结算面板上的金币停在结束那一刻
	const int32 Reward = FMath::RoundToInt(GetBounty());
	ATDPlayerStateBase* OwnerPlayerState = ResolveKillerPlayerState(Killer);
	const ATDGameStateBase* TDGameState = GetWorld() ? GetWorld()->GetGameState<ATDGameStateBase>() : nullptr;
	const bool bGameEnded = TDGameState && TDGameState->IsGameEnded();
	const bool bRewarded = OwnerPlayerState && !bGameEnded;
	if (bRewarded)
	{
		OwnerPlayerState->ServerAddGold(Reward);
	}

	NotifyWaveRemoved();

	// 没归属（自爆、环境伤害、击杀者已退出）或本局已结束就不结算，但要把话说明白，别以为是赏金掉了
	const FString RewardTarget = bRewarded
		? OwnerPlayerState->GetPlayerName()
		: FString(bGameEnded ? TEXT("本局已结束，未结算") : TEXT("无归属，未结算"));
	Debug::Print(
		FString::Printf(TEXT("[Enemy] %s 被 %s 击杀，赏金 +%d → %s"), *GetName(),
			Killer ? *Killer->GetName() : TEXT("未知"), Reward, *RewardTarget),
		TEXT("TD.Enemy.Death"), 3.f, bRewarded ? FColor::Green : FColor::Orange);

	// 死亡特效：服务器判定，借敌人自己的 ASC 广播给所有客户端（客户端也有这份 ASC）
	if (UGeAbilitySystemComponent* EnemyASC = GetAbilitySystemComponent())
	{
		EnemyASC->NetMulticast_PlayLocalCue(TDTags::TD_Cue_Death, GetActorLocation(), 0.f, FVector::ZeroVector);
	}

	// 死亡动画播完再销毁（服务器 Destroy 会复制到客户端，两端一起收尸）
	SetEnemyState(ETDEnemyState::Dead);
	const float DeathDuration = ResolveDeathDuration();
	if (DeathDuration > 0.f)
	{
		SetLifeSpan(DeathDuration);
	}
	else
	{
		Destroy();
	}
}
