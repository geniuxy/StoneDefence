#include "Characters/TDCharacterBase.h"

#include "AttributeSets/GeAttributeSetBase.h"
#include "Comps/GeAbilitySystemComponent.h"
#include "Effects/Damage/GE_Damage.h"
#include "Tags/DataTags.h"
#include "Tags/StatsTags.h"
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

void ATDCharacterBase::BindGASChangeDelegates()
{
	if (AbilitySystemComp)
	{
		AbilitySystemComp->RegisterGameplayTagEvent(StatsTags::Ge_Stats_Dead).AddUObject(
			this, &ThisClass::DeathTagUpdated
		);
	}
}

void ATDCharacterBase::UnBindGASChangeDelegates()
{
	if (IsValid(AbilitySystemComp))
	{
	}
}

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

bool ATDCharacterBase::ReceiveDamage(AActor* DamageCauser)
{
	if (!AbilitySystemComp)
	{
		return false;
	}

	FGameplayEffectContextHandle Context = AbilitySystemComp->MakeEffectContext();
	Context.AddInstigator(DamageCauser, DamageCauser);
	Context.AddSourceObject(this);

	FGameplayEffectSpecHandle SpecHandle = AbilitySystemComp->MakeOutgoingSpec(UGE_Damage::StaticClass(), 1.f, Context);
	if (!SpecHandle.IsValid())
	{
		return false;
	}

	AbilitySystemComp->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data);

	return true;
}

bool ATDCharacterBase::IsDead() const
{
	return AbilitySystemComp && AbilitySystemComp->HasMatchingGameplayTag(StatsTags::Ge_Stats_Dead);
}

void ATDCharacterBase::OnDeath()
{
	Debug::Print(FString::Printf(TEXT("[Damage] %s 死亡（未在子类里处理）"), *GetName()),
		TEXT("TD.Death"), 3.f, FColor::Red);
}

void ATDCharacterBase::DeathTagUpdated(FGameplayTag Tag, int NewCount)
{
	Debug::Print(FString::Printf(TEXT("[Death Tag] %s 死亡（未在子类里处理）"), *GetName()),
		TEXT("TD.Death"), 3.f, FColor::Red);

	OnDeath();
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
