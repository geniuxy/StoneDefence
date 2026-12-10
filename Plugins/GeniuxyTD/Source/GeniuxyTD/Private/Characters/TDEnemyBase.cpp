#include "Characters/TDEnemyBase.h"

#include "Actors/Tower/TDTowerBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Frameworks/GameStates/TDGameStateBase.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Path/TDPathFollowComponent.h"
#include "Tags/TDTags.h"
#include "Utils/GeDebugHelper.h"
#include "Utils/TDTagHelper.h"
#include "UObject/ConstructorHelpers.h"
#include "Wave/TDWaveSubsystem.h"

ATDEnemyBase::ATDEnemyBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// ACharacter 的构造函数把这条默认设成 true；12.19 挂上 AIController 后它会跟推进组件抢旋转
	bUseControllerRotationYaw = false;

	// 位置由推进组件两端各自算（服务器推进距离、客户端插值），别再复制 Transform，不然两边抢着写位置
	SetReplicatingMovement(false);

	// 每秒只同步一个推进距离，30Hz 足够插值（默认 100Hz 纯浪费带宽）
	NetUpdateFrequency = 30.f;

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

	// 塔只认 Tag 不认类
	TDTagHelper::AddLooseTag(this, TDTags::TD_Enemy);

	PathFollow->OnPathFinished.AddUObject(this, &ATDEnemyBase::HandlePathFinished);
}

/**********************************************************************/
/*                             Settlement                             */
/**********************************************************************/

ATDPlayerStateBase* ATDEnemyBase::ResolveKillerPlayerState(const AActor* Killer) const
{
	// 金币是每人一份，所以赏金必须归「谁打死的」：击杀者是塔，塔记着造它的控制器
	if (const ATDTowerBase* KillerTower = Cast<ATDTowerBase>(Killer))
	{
		return KillerTower->GetOwnerPlayerState();
	}

	// 以后若有别的伤害来源（玩家本体、召唤物），也顺着「谁的家伙 → 它的控制器」往上找
	if (const APawn* KillerPawn = Cast<APawn>(Killer))
	{
		if (const AController* KillerController = KillerPawn->GetController())
		{
			return KillerController->GetPlayerState<ATDPlayerStateBase>();
		}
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

	if (ATDGameStateBase* TDGameState = GetWorld() ? GetWorld()->GetGameState<ATDGameStateBase>() : nullptr)
	{
		TDGameState->ServerApplyBaseDamage(BaseDamage);
	}

	Debug::Print(FString::Printf(TEXT("[Enemy] 到达终点，基地 -%d"), BaseDamage),
		TEXT("TD.Enemy.Arrive"), 3.f, FColor::Red);

	NotifyWaveRemoved();
	Destroy();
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
