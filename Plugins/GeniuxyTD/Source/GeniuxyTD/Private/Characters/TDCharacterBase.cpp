#include "Characters/TDCharacterBase.h"

#include "AttributeSets/GeAttributeSetBase.h"
#include "Comps/GeAbilitySystemComponent.h"
#include "Effects/Damage/GE_Damage.h"
#include "Tags/DataTags.h"
#include "Utils/GeDebugHelper.h"

ATDCharacterBase::ATDCharacterBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AbilitySystemComp = CreateDefaultSubobject<UGeAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AttributeSet = CreateDefaultSubobject<UGeAttributeSetBase>(TEXT("AttributeSet"));
}

void ATDCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	// 敌人没有 PlayerState 当 Owner，Avatar 就是自己；少了这一步 SetNumericAttributeBase 全落空
	if (AbilitySystemComp)
	{
		AbilitySystemComp->InitAbilityActorInfo(this, this);
	}

	InitializeAttributes();
}

/**********************************************************************/
/*                             GAS Setup                              */
/**********************************************************************/

void ATDCharacterBase::InitializeAttributes()
{
}

void ATDCharacterBase::SetBaseAttribute(const FGameplayAttribute& Attribute, float Value)
{
	if (AbilitySystemComp)
	{
		AbilitySystemComp->SetNumericAttributeBase(Attribute, Value);
	}
}

/**********************************************************************/
/*                               Damage                               */
/**********************************************************************/

bool ATDCharacterBase::ApplyTDamage(float Amount, AActor* DamageCauser)
{
	if (Amount <= 0.f || bDead || !AbilitySystemComp)
	{
		return false;
	}

	const float HealthBefore = GetHealth();

	FGameplayEffectContextHandle Context = AbilitySystemComp->MakeEffectContext();
	Context.AddInstigator(DamageCauser, DamageCauser);
	Context.AddSourceObject(this);

	FGameplayEffectSpecHandle SpecHandle = AbilitySystemComp->MakeOutgoingSpec(UGE_Damage::StaticClass(), 1.f, Context);
	if (!SpecHandle.IsValid())
	{
		return false;
	}

	// GE 的 Modifier 是 Health += 数值，所以伤害要按负数传
	SpecHandle.Data->SetSetByCallerMagnitude(DataTags::Ge_Data_SetByCaller_Damage, -Amount);
	AbilitySystemComp->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data);

	Debug::Print(
		FString::Printf(TEXT("[Damage] %s 受到 %.0f（%s）· 血量 %.0f → %.0f"),
			*GetName(), Amount, DamageCauser ? *DamageCauser->GetName() : TEXT("未知"), HealthBefore, GetHealth()),
		TEXT("TD.Damage"), 3.f, FColor::Yellow);

	CheckDeath(DamageCauser);
	return bDead;
}

void ATDCharacterBase::OnDeath(AActor* DamageCauser)
{
	Debug::Print(FString::Printf(TEXT("[Damage] %s 死亡（未在子类里处理）"), *GetName()),
		TEXT("TD.Death"), 3.f, FColor::Red);
}

void ATDCharacterBase::CheckDeath(AActor* DamageCauser)
{
	if (bDead || GetHealth() > 0.f)
	{
		return;
	}

	// 先立死标记再回调：两座塔同一帧打空血时，只结算一次
	bDead = true;
	OnDeath(DamageCauser);
}

/**********************************************************************/
/*                            Data Access                             */
/**********************************************************************/

float ATDCharacterBase::GetHealth() const
{
	return AttributeSet ? AttributeSet->GetHealth() : 0.f;
}

float ATDCharacterBase::GetMaxHealth() const
{
	return AttributeSet ? AttributeSet->GetMaxHealth() : 0.f;
}

float ATDCharacterBase::GetMoveSpeed() const
{
	return AttributeSet ? AttributeSet->GetMoveSpeed() : 0.f;
}

float ATDCharacterBase::GetBounty() const
{
	return AttributeSet ? AttributeSet->GetGold() : 0.f;
}
