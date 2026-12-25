#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

class AActor;
class UAbilitySystemComponent;

/**
 * 读写 GameplayTag 的统一入口（跨玩法通用）：找 ASC 走引擎的 GetAbilitySystemComponent，
 * 索敌 / 判定这类只认 Tag 不认具体类的代码都经这里，别各处手写「问接口 + 找组件」。
 */
namespace GeTagHelper
{
	/** 取 Actor 的 ASC，内部走 UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent */
	GENIUXYGAS_API UAbilitySystemComponent* FindAbilitySystem(const AActor* Actor);

	GENIUXYGAS_API bool HasTag(const AActor* Actor, const FGameplayTag& Tag);

	GENIUXYGAS_API bool IsDead(const AActor* Actor);

	/** 挂 loose tag（只进标签计数、不生成 GE）；Actor 上没有 ASC 时返回 false */
	GENIUXYGAS_API bool AddLooseTag(AActor* Actor, const FGameplayTag& Tag);

	GENIUXYGAS_API bool RemoveLooseTag(AActor* Actor, const FGameplayTag& Tag);
}
