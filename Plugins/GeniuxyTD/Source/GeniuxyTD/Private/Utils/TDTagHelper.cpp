#include "Utils/TDTagHelper.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/Actor.h"
#include "Tags/StatsTags.h"

UAbilitySystemComponent* TDTagHelper::FindAbilitySystem(const AActor* Actor)
{
	// 引擎这个函数已经覆盖了 IAbilitySystemInterface 和「身上找组件」两种情况，别再自己写一遍。
	// 它自己要的是非 const（虽然只读）：读标签不该改 Actor，这里把 const 还回去
	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AActor*>(Actor));
}

bool TDTagHelper::HasTag(const AActor* Actor, const FGameplayTag& Tag)
{
	if (!Tag.IsValid())
	{
		return false;
	}

	const UAbilitySystemComponent* AbilitySystem = FindAbilitySystem(Actor);
	return AbilitySystem && AbilitySystem->HasMatchingGameplayTag(Tag);
}

bool TDTagHelper::IsDead(const AActor* Actor)
{
	return HasTag(Actor, StatsTags::Ge_Stats_Dead);
}

bool TDTagHelper::AddLooseTag(AActor* Actor, const FGameplayTag& Tag)
{
	UAbilitySystemComponent* AbilitySystem = FindAbilitySystem(Actor);
	if (!AbilitySystem || !Tag.IsValid())
	{
		return false;
	}

	AbilitySystem->AddLooseGameplayTag(Tag);
	return true;
}

bool TDTagHelper::RemoveLooseTag(AActor* Actor, const FGameplayTag& Tag)
{
	UAbilitySystemComponent* AbilitySystem = FindAbilitySystem(Actor);
	if (!AbilitySystem || !Tag.IsValid())
	{
		return false;
	}

	AbilitySystem->RemoveLooseGameplayTag(Tag);
	return true;
}
