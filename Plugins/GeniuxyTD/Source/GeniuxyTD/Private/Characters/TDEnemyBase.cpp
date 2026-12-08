#include "Characters/TDEnemyBase.h"

#include "AttributeSets/GeAttributeSetBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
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

	PathFollow->OnPathFinished.AddDynamic(this, &ATDEnemyBase::HandlePathFinished);
}

/**********************************************************************/
/*                          Assembly & Stats                          */
/**********************************************************************/

void ATDEnemyBase::InitializeAttributes()
{
	SetBaseAttribute(UGeAttributeSetBase::GetMaxHealthAttribute(), MaxHealth);
	SetBaseAttribute(UGeAttributeSetBase::GetHealthAttribute(), MaxHealth);
	SetBaseAttribute(UGeAttributeSetBase::GetMoveSpeedAttribute(), MoveSpeed);
	SetBaseAttribute(UGeAttributeSetBase::GetGoldAttribute(), static_cast<float>(Bounty));

	// 打屏取的是「属性集回读值」而不是配置值：ASC 没接好的话这里会是 0，一眼能看出来
	Debug::Print(
		FString::Printf(TEXT("[Enemy] %s 血量 %.0f/%.0f · 移速 %.0f · 赏金 %.0f"),
			*GetName(), GetHealth(), GetMaxHealth(), GetMoveSpeed(), GetBounty()),
		TEXT("TD.Enemy.Spawn"), 3.f, FColor::Cyan);
}

/**********************************************************************/
/*                              Path End                              */
/**********************************************************************/

void ATDEnemyBase::HandlePathFinished()
{
	// 基地血归 PlayerState（权威边界），怪只负责发起这一下
	if (ATDPlayerStateBase* TDPlayerState = Cast<ATDPlayerStateBase>(UGameplayStatics::GetPlayerState(this, 0)))
	{
		TDPlayerState->ApplyBaseDamage(BaseDamage);
	}

	Debug::Print(FString::Printf(TEXT("[Enemy] 到达终点，基地 -%d"), BaseDamage),
		TEXT("TD.Enemy.Arrive"), 3.f, FColor::Red);

	// 走到终点也算离场，不然后面波次永远清不了场
	if (UTDWaveSubsystem* Waves = GetWorld() ? GetWorld()->GetSubsystem<UTDWaveSubsystem>() : nullptr)
	{
		Waves->NotifyEnemyRemoved(this);
	}

	Destroy();
}

/**********************************************************************/
/*                               Death                                */
/**********************************************************************/

void ATDEnemyBase::OnDeath(AActor* DamageCauser)
{
	// 金币只在敌人自己的死亡流程里加一次，塔和投射物都不准加
	const int32 Reward = FMath::RoundToInt(GetBounty());
	if (ATDPlayerStateBase* TDPlayerState = Cast<ATDPlayerStateBase>(UGameplayStatics::GetPlayerState(this, 0)))
	{
		TDPlayerState->AddGold(Reward);
	}

	if (UTDWaveSubsystem* Waves = GetWorld() ? GetWorld()->GetSubsystem<UTDWaveSubsystem>() : nullptr)
	{
		Waves->NotifyEnemyRemoved(this);
	}

	Debug::Print(
		FString::Printf(TEXT("[Enemy] %s 被 %s 击杀，赏金 +%d"), *GetName(),
			DamageCauser ? *DamageCauser->GetName() : TEXT("未知"), Reward),
		TEXT("TD.Enemy.Death"), 3.f, FColor::Green);

	Destroy();
}
