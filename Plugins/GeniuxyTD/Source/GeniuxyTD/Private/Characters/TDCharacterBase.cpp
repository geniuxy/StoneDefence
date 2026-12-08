#include "Characters/TDCharacterBase.h"

#include "AttributeSets/GeAttributeSetBase.h"
#include "Comps/GeAbilitySystemComponent.h"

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
