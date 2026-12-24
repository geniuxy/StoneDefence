#include "Characters/TDCharacterBase.h"

#include "Abilities/GameplayAbilityTypes.h"
#include "AbilitySystemComponent.h"
#include "AttributeSets/GeAttributeSetBase.h"
#include "Comps/GeAbilitySystemComponent.h"
#include "Data/PA_AbilitySystemGenerics_TD_Enemy.h"
#include "GameplayEffectTypes.h"
#include "Tags/EventTags.h"
#include "Tags/StatsTags.h"
#include "Utils/GeDebugHelper.h"
#include "UObject/UObjectGlobals.h"

ATDCharacterBase::ATDCharacterBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AbilitySystemComp = CreateDefaultSubobject<UGeAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AttributeSet = CreateDefaultSubobject<UGeAttributeSetBase>(TEXT("AttributeSet"));

	// 敌人是纯 C++ 类、没有蓝图可配 PA：直接用 C++ 定义的 PA 子类（CDO 就是唯一那份配置）
	AbilitySystemComp->SetAbilitySystemGenerics(GetMutableDefault<UPA_AbilitySystemGenerics_TD_Enemy>());
}

void ATDCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	// 敌人没有 PlayerState 当 Owner，Avatar 就是自己；少了这一步 SetNumericAttributeBase 全落空
	if (AbilitySystemComp)
	{
		AbilitySystemComp->InitAbilityActorInfo(this, this);

		// 属性只在服务器初始化：客户端等复制，别自己写（会和服务器打架）
		if (HasAuthority())
		{
			AbilitySystemComp->ServerSideInit();
		}
	}
}

/**********************************************************************/
/*                             GAS Setup                              */
/**********************************************************************/

void ATDCharacterBase::BindGASChangeDelegates()
{
	if (!AbilitySystemComp)
	{
		return;
	}

	// 所有关心的 gameplay 事件共用一份过滤器 + 一个句柄：加事件只在这里加 tag，
	// 再在 HandleGameplayEvent 里补分支，不会再多个句柄成员要人记得解绑
	GameplayEventTagFilter.AddTag(EventTags::Ge_Event_Dead);

	GameplayEventHandle = AbilitySystemComp->AddGameplayEventTagContainerDelegate(
		GameplayEventTagFilter,
		FGameplayEventTagMulticastDelegate::FDelegate::CreateUObject(
			this, &ThisClass::HandleGameplayEvent));
}

void ATDCharacterBase::UnBindGASChangeDelegates()
{
	if (!IsValid(AbilitySystemComp) || !GameplayEventHandle.IsValid())
	{
		return;
	}

	AbilitySystemComp->RemoveGameplayEventTagContainerDelegate(GameplayEventTagFilter, GameplayEventHandle);

	GameplayEventHandle.Reset();
	GameplayEventTagFilter.Reset();
}

void ATDCharacterBase::HandleGameplayEvent(FGameplayTag EventTag, const FGameplayEventData* Payload)
{
	if (EventTag == EventTags::Ge_Event_Dead)
	{
		HandleDeadEvent(Payload);
	}

	// 以后要监听别的 gameplay 事件：BindGASChangeDelegates 里往过滤器加 tag，这里补一个分支
}

/**********************************************************************/
/*                               Damage                               */
/**********************************************************************/

bool ATDCharacterBase::IsDead() const
{
	return AbilitySystemComp && AbilitySystemComp->HasMatchingGameplayTag(StatsTags::Ge_Stats_Dead);
}

bool ATDCharacterBase::IsStaggered() const
{
	return AbilitySystemComp && AbilitySystemComp->HasMatchingGameplayTag(StatsTags::Ge_Stats_Staggered);
}

void ATDCharacterBase::OnDeath(AActor* Killer)
{
	Debug::Print(FString::Printf(TEXT("[Damage] %s 死亡（未在子类里处理）"), *GetName()),
		TEXT("TD.Death"), 3.f, FColor::Red);
}

void ATDCharacterBase::HandleDeadEvent(const FGameplayEventData* Payload)
{
	// 死亡事件在 ASC 里被 Ge_Stats.Health_Empty 挡着，只会发一次；这里再兜一层
	if (bDeathHandled)
	{
		return;
	}
	bDeathHandled = true;

	// 击杀者从这一发的 GE context 里取：ASC 发 Ge.Event.Dead 时把 context 一起带过来了
	AActor* Killer = nullptr;
	if (const FGameplayEffectContext* Context = Payload ? Payload->ContextHandle.Get() : nullptr)
	{
		Killer = Context->GetEffectCauser() ? Context->GetEffectCauser() : Context->GetInstigator();
	}

	OnDeath(Killer);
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

float ATDCharacterBase::GetBaseMoveSpeed() const
{
	// 基础值不随 GE 变（减速改的是当前值），客户端也从属性复制里拿到
	return AbilitySystemComp ? AbilitySystemComp->GetNumericAttributeBase(UGeAttributeSetBase::GetMoveSpeedAttribute()) : 0.f;
}

float ATDCharacterBase::GetTurnSpeed() const
{
	return AttributeSet ? AttributeSet->GetTurnSpeed() : 0.f;
}

float ATDCharacterBase::GetAttackDamage() const
{
	return AttributeSet ? AttributeSet->GetAttackDamage() : 0.f;
}

float ATDCharacterBase::GetAttackInterval() const
{
	return AttributeSet ? AttributeSet->GetAttackInterval() : 0.f;
}

float ATDCharacterBase::GetBounty() const
{
	return AttributeSet ? AttributeSet->GetGold() : 0.f;
}
