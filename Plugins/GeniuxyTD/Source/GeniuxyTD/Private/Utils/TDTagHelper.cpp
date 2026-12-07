#include "Utils/TDTagHelper.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/Actor.h"

UAbilitySystemComponent* TDTagHelper::FindAbilitySystem(AActor* Actor)
{
	// 引擎这个函数已经覆盖了 IAbilitySystemInterface 和「身上找组件」两种情况，别再自己写一遍
	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Actor);
}

bool TDTagHelper::HasTag(AActor* Actor, const FGameplayTag& Tag)
{
	if (!Tag.IsValid())
	{
		return false;
	}

	const UAbilitySystemComponent* AbilitySystem = FindAbilitySystem(Actor);
	return AbilitySystem && AbilitySystem->HasMatchingGameplayTag(Tag);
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
