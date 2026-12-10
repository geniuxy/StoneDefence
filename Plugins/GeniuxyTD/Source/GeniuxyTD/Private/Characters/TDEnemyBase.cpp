#include "Characters/TDEnemyBase.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Frameworks/GameStates/TDGameStateBase.h"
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

	PathFollow->OnPathFinished.AddUObject(this, &ATDEnemyBase::HandlePathFinished);
}

/**********************************************************************/
/*                             Settlement                             */
/**********************************************************************/

ATDPlayerStateBase* ATDEnemyBase::GetTDPlayerState() const
{
	return Cast<ATDPlayerStateBase>(UGameplayStatics::GetPlayerState(this, 0));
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
	// 路径推进两端都 tick，客户端也会走到这儿：扣血只能在服务器发一次
	if (HasAuthority())
	{
		if (ATDGameStateBase* TDGameState = GetWorld() ? GetWorld()->GetGameState<ATDGameStateBase>() : nullptr)
		{
			TDGameState->ServerApplyBaseDamage(BaseDamage);
		}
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
	// 金币只在敌人自己的死亡流程里加一次，塔和投射物都不准加
	const int32 Reward = FMath::RoundToInt(GetBounty());
	if (ATDPlayerStateBase* TDPlayerState = GetTDPlayerState())
	{
		TDPlayerState->ServerAddGold(Reward);
	}

	NotifyWaveRemoved();

	Debug::Print(
		FString::Printf(TEXT("[Enemy] %s 被 %s 击杀，赏金 +%d"), *GetName(),
			Killer ? *Killer->GetName() : TEXT("未知"), Reward),
		TEXT("TD.Enemy.Death"), 3.f, FColor::Green);

	Destroy();
}
