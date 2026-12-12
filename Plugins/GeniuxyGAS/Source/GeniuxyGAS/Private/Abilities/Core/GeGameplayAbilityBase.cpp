// Fill out your copyright notice in the Description page of Project Settings.


#include "Abilities/Core/GeGameplayAbilityBase.h"

#include "AbilitySystemGlobals.h"
#include "Animation/AnimMontage.h"
#include "AttributeSets/GeAttributeSetBase.h"
#include "Comps/GeAbilitySystemComponent.h"
#include "Data/GeDataTableSubsystem.h"
#include "Tags/CooldownTags.h"
#include "Tags/DataTags.h"
#include "Types/GeAbilityDef.h"
#include "Utils/GeDebugHelper.h"

namespace
{
	/** 冷却下限（秒）：数据漏配时，别让能力退化成每帧一放 */
	constexpr float MinCooldownSeconds = 0.05f;
}

UGeGameplayAbilityBase::UGeGameplayAbilityBase()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void UGeGameplayAbilityBase::PostInitProperties()
{
	Super::PostInitProperties();

	SyncFromAbilityDef();
}

void UGeGameplayAbilityBase::PostLoad()
{
	Super::PostLoad();

	SyncFromAbilityDef();
}

void UGeGameplayAbilityBase::SyncFromAbilityDef()
{
	// 表是唯一真源：按类查自己那一行，拿身份 tag 和触发事件（属性只作表里没配时的兜底）
	if (const FGeAbilityDef* AbilityDef = GeAbilityDefs::FindByClass(GetClass()))
	{
		if (AbilityDef->AbilityTag.IsValid())
		{
			// 身份 tag：标签查询 / 调试 / 将来按 tag 激活都靠它；AddTag 是幂等的
			AbilityTags.AddTag(AbilityDef->AbilityTag);
		}

		if (AbilityDef->TriggerEventTag.IsValid())
		{
			TriggerEventTag = AbilityDef->TriggerEventTag;
		}
	}

	if (TriggerEventTag.IsValid())
	{
		SetEventTrigger(TriggerEventTag);
	}
}

/**********************************************************************/
/*                          Activation Flow                           */
/**********************************************************************/

void UGeGameplayAbilityBase::SetEventTrigger(FGameplayTag EventTag)
{
	// 先摘掉已有的事件触发，保证最终只有一条（子类覆盖父类事件时靠这个）
	AbilityTriggers.RemoveAll([](const FAbilityTriggerData& TriggerData)
	{
		return TriggerData.TriggerSource == EGameplayAbilityTriggerSource::GameplayEvent;
	});

	if (!EventTag.IsValid())
	{
		return;
	}

	FAbilityTriggerData TriggerData;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	TriggerData.TriggerTag = EventTag;
	AbilityTriggers.Add(TriggerData);
}

void UGeGameplayAbilityBase::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	// 蓝图事件（K2_ActivateAbility / K2_ActivateAbilityFromEvent）由引擎基类派发
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	// 1) 子类前置准备（例如闪避要先算方向，因为蒙太奇按方向取）
	if (!PrepareActivation())
	{
		K2_EndAbility();
		return;
	}

	// 2) 预加载蒙太奇：失败就结束，并且**在这里 return**。
	//    子类的 OnActivateAbility() 不会被调用，所以子类不用再判活。
	if (!PreLoadMontage())
	{
		K2_EndAbility();
		return;
	}

	// 3) 子类真正的激活逻辑
	OnActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

/**********************************************************************/
/*                              Data Access                           */
/**********************************************************************/

UGeAbilitySystemComponent* UGeGameplayAbilityBase::GetOwnerASC()
{
	if (!OwnerASC)
	{
		OwnerASC = Cast<UGeAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo());
	}

	return OwnerASC;
}

const UGeAttributeSetBase* UGeGameplayAbilityBase::GetOwnerAttributeSet() const
{
	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	return AbilitySystemComponent ? AbilitySystemComponent->GetSet<UGeAttributeSetBase>() : nullptr;
}

const FGeAbilityDef* UGeGameplayAbilityBase::FindAbilityDef() const
{
	// 按类反查自己那一行（行里的 AbilityClass 就是我这个类；tag 只给塔表 / 卡牌做引用键）
	return GeAbilityDefs::FindByClass(GetClass());
}

/**********************************************************************/
/*                              Animation                             */
/**********************************************************************/

TSoftObjectPtr<UAnimMontage> UGeGameplayAbilityBase::GetMontageByTag(FGameplayTag InTag)
{
	if (!GetOwnerASC()) return nullptr;

	const auto* FoundPtr = OwnerASC->GetMontageMap().Find(InTag);
	if (!FoundPtr)
	{
		return nullptr;
	}
	return *FoundPtr;
}

UAnimMontage* UGeGameplayAbilityBase::LoadMontageByTag(FGameplayTag InTag)
{
	if (!InTag.IsValid())
	{
		return nullptr;
	}

	const TSoftObjectPtr<UAnimMontage> SoftMontage = GetMontageByTag(InTag);
	if (SoftMontage.IsNull())
	{
		return nullptr;
	}

	// 已经在内存里就直接用，否则同步读一次（不要依赖预加载标记）
	if (UAnimMontage* LoadedMontage = SoftMontage.Get())
	{
		return LoadedMontage;
	}

	return SoftMontage.LoadSynchronous();
}

/**********************************************************************/
/*                          Cooldown & Cost                           */
/**********************************************************************/

const FGameplayTagContainer* UGeGameplayAbilityBase::GetCooldownTags() const
{
	// 没配冷却 GE = 这个能力没有冷却，别拿标签去拦它
	if (!CooldownGameplayEffectClass)
	{
		return nullptr;
	}

	CachedCooldownTags.Reset();

	// 表里配的标签：一个冷却 GE 类服务所有能力，标签靠数据区分；
	// 表里没配就兜底一个通用标签，免得「冷却 GE 挂上了却拦不住」这种静默失效
	if (const FGeAbilityDef* AbilityDef = FindAbilityDef())
	{
		CachedCooldownTags.AppendTags(AbilityDef->CooldownTags);
	}

	if (CachedCooldownTags.IsEmpty())
	{
		CachedCooldownTags.AddTag(CooldownTags::Ge_Cooldown);
	}

	return &CachedCooldownTags;
}

float UGeGameplayAbilityBase::GetCooldownSeconds() const
{
	// 非激活时 CurrentSpec 可能还没有，等级按 1 算，免得曲线在 0 级读出个 0
	const int32 AbilityLevel = FMath::Max(GetAbilityLevel(), 1);

	// 1) 表里的固定冷却（技能类能力）
	if (const FGeAbilityDef* AbilityDef = FindAbilityDef())
	{
		const float FromTable = AbilityDef->CooldownTime.GetValueAtLevel(AbilityLevel);
		if (FromTable > 0.f)
		{
			return FromTable;
		}
	}

	// 2) 「攻速即冷却」：塔的 AttackInterval 在基础属性表里，改表冷却就跟着变
	if (const UGeAttributeSetBase* Attributes = GetOwnerAttributeSet())
	{
		return Attributes->GetAttackInterval();
	}

	return 0.f;
}

float UGeGameplayAbilityBase::GetCostValue() const
{
	const FGeAbilityDef* AbilityDef = FindAbilityDef();
	if (!AbilityDef)
	{
		return 0.f;
	}

	return FMath::Max(AbilityDef->CostValue.GetValueAtLevel(FMath::Max(GetAbilityLevel(), 1)), 0.f);
}

bool UGeGameplayAbilityBase::CheckCooldown(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	const FGameplayTagContainer* CooldownTags = GetCooldownTags();
	const UAbilitySystemComponent* AbilitySystemComponent =
		ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;

	// 引擎默认版这里直接 check(ASC != nullptr)，属性还没初始化好时会崩；静默放行更安全
	if (!AbilitySystemComponent || !CooldownTags || CooldownTags->Num() == 0)
	{
		return true;
	}

	if (!AbilitySystemComponent->HasAnyMatchingGameplayTags(*CooldownTags))
	{
		return true;
	}

	// 失败原因标签：照引擎来，靠它认出「是被冷却拦的」
	// 调用方如果不传Container（传 nullptr）就不用管
	if (OptionalRelevantTags)
	{
		const FGameplayTag& CooldownTag = UAbilitySystemGlobals::Get().ActivateFailCooldownTag;
		if (CooldownTag.IsValid())
		{
			OptionalRelevantTags->AddTag(CooldownTag);
		}
	}

	return false;
}

void UGeGameplayAbilityBase::ApplyCooldown(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo) const
{
	if (!CooldownGameplayEffectClass)
	{
		return;
	}

	const float ConfiguredSeconds = GetCooldownSeconds();
	const float Seconds = FMath::Max(ConfiguredSeconds, MinCooldownSeconds);

	if (ConfiguredSeconds <= 0.f)
	{
		Debug::Print(
			FString::Printf(TEXT("[GA] %s 没读到冷却（配置表 / 属性表 BaseAttackInterval 填了吗），先按 %.2fs 算"),
				*GetNameSafe(this), MinCooldownSeconds),
			TEXT("GA.CooldownMissing"), 4.f, FColor::Yellow);
	}

	FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(CooldownGameplayEffectClass, GetAbilityLevel());
	if (!SpecHandle.IsValid())
	{
		return;
	}

	// 时长是 GE 里的 SetByCaller 键，必须 Apply 之前塞进 spec
	SpecHandle.Data->SetSetByCallerMagnitude(DataTags::Ge_Data_SetByCaller_Cooldown, Seconds);

	// 冷却标签跟着这次 spec 走：GE 类上不挂牌，否则所有能力的冷却会互相拦
	if (const FGameplayTagContainer* CooldownTags = GetCooldownTags())
	{
		for (const FGameplayTag& CooldownTag : *CooldownTags)
		{
			SpecHandle.Data->DynamicGrantedTags.AddTag(CooldownTag);
			SpecHandle.Data->AddDynamicAssetTag(CooldownTag);
		}
	}

	ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, SpecHandle);
}

bool UGeGameplayAbilityBase::CheckCost(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	const float Cost = GetCostValue();
	if (Cost <= 0.f || !CostGameplayEffectClass)
	{
		return true;
	}

	// SetByCaller 的数值引擎的 CanApplyAttributeModifiers 算不到（它按 GE 默认值算），只能自己比
	const FGameplayAttribute CostAttribute = GetCostAttributeFromClass();
	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	const bool bCanAfford = AbilitySystemComponent && CostAttribute.IsValid()
		&& AbilitySystemComponent->GetNumericAttribute(CostAttribute) >= Cost;

	if (!bCanAfford && OptionalRelevantTags)
	{
		const FGameplayTag& CostTag = UAbilitySystemGlobals::Get().ActivateFailCostTag;
		if (CostTag.IsValid())
		{
			OptionalRelevantTags->AddTag(CostTag);
		}
	}

	return bCanAfford;
}

void UGeGameplayAbilityBase::ApplyCost(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo) const
{
	const float Cost = GetCostValue();
	if (Cost <= 0.f || !CostGameplayEffectClass)
	{
		return;
	}

	FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(CostGameplayEffectClass, GetAbilityLevel());
	if (!SpecHandle.IsValid())
	{
		return;
	}

	// GE_Cost_Base 对属性做加法，所以消耗传负数
	SpecHandle.Data->SetSetByCallerMagnitude(DataTags::Ge_Data_SetByCaller_Cost, -Cost);
	ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, SpecHandle);
}

FGameplayAttribute UGeGameplayAbilityBase::GetCostAttributeFromClass() const
{
	const UGameplayEffect* CostEffect = GetCostGameplayEffect();
	if (!CostEffect)
	{
		return FGameplayAttribute();
	}

	// 取第一个 Additive 修饰器：GE_Cost_Base 就是这么写的（Energy += -消耗）
	for (const FGameplayModifierInfo& Modifier : CostEffect->Modifiers)
	{
		if (Modifier.ModifierOp == EGameplayModOp::Additive)
		{
			return Modifier.Attribute;
		}
	}

	return FGameplayAttribute();
}
