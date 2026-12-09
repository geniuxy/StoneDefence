// Copyright Epic Games, Inc. All Rights Reserved.


#include "Utils/GeDamageHelper.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AttributeSets/GeAttributeSetBase.h"
#include "Effects/Damage/GE_Damage.h"
#include "GameFramework/Actor.h"
#include "Tags/StatsTags.h"
#include "Utils/GeDebugHelper.h"

bool GeDamage::Apply(AActor* Target, AActor* Causer)
{
	UAbilitySystemComponent* SourceASC =
		Causer ? UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Causer) : nullptr;
	UAbilitySystemComponent* TargetASC =
		Target ? UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target) : nullptr;

	if (!SourceASC || !TargetASC || TargetASC->HasMatchingGameplayTag(StatsTags::Ge_Stats_Dead))
	{
		return false;
	}

	// 光有 ASC 不够：没有属性集的目标（例如只挂 loose tag 的调试假人）受击是「打了但没效果」，
	// 日志会是 0 → 0，最容易误判成伤害没生效，这里直接返回 false
	if (!TargetASC->GetSet<UGeAttributeSetBase>())
	{
		return false;
	}

	const float HealthBefore = TargetASC->GetNumericAttribute(UGeAttributeSetBase::GetHealthAttribute());

	// spec 由攻击方的 ASC 造：这样 Source 捕获读到的是攻击方的属性，Target 捕获由目标那边在
	// ApplyGameplayEffectSpecToTarget -> ApplyGameplayEffectSpecToSelf 里补上（读目标的护甲）
	FGameplayEffectContextHandle Context = SourceASC->MakeEffectContext();
	Context.AddInstigator(Causer, Causer);
	Context.AddSourceObject(Causer);

	FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(UGE_Damage::StaticClass(), 1.f, Context);
	if (!SpecHandle.IsValid())
	{
		return false;
	}

	SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data, TargetASC);

	Debug::Print(
		FString::Printf(TEXT("[Damage] %s 被 %s 打 · 血量 %.0f → %.0f"), *Target->GetName(), *Causer->GetName(),
			HealthBefore, TargetASC->GetNumericAttribute(UGeAttributeSetBase::GetHealthAttribute())),
		TEXT("TD.Damage"), 3.f, FColor::Yellow);

	return true;
}
