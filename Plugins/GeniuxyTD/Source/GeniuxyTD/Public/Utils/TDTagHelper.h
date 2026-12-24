#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

class AActor;
class UAbilitySystemComponent;

/**
 * TD 层读 GameplayTag 的统一入口。
 * 塔索敌只认 Tag 不认类，敌人换实现（调试假人 → ATDEnemyBase）时索敌代码不用动。
 */
namespace TDTagHelper
{
	/** 取 Actor 的 ASC，内部走 UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent */
	GENIUXYTD_API UAbilitySystemComponent* FindAbilitySystem(const AActor* Actor);

	GENIUXYTD_API bool HasTag(const AActor* Actor, const FGameplayTag& Tag);
	
	GENIUXYTD_API bool IsDead(const AActor* Actor);

	/** 挂 loose tag（只进标签计数、不生成 GE）；Actor 上没有 ASC 时返回 false */
	GENIUXYTD_API bool AddLooseTag(AActor* Actor, const FGameplayTag& Tag);

	GENIUXYTD_API bool RemoveLooseTag(AActor* Actor, const FGameplayTag& Tag);
}
