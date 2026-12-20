// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Effects/GrantTag/Core/GE_GrantTags.h"
#include "GE_Stagger.generated.h"

/**
 * 僵直：撑一小会儿的状态标签（`Ge.Stats.Staggered`），到期自己摘（和 UGE_Slow 一个路子）。
 *
 * 只负责「挂着这个标签」：停步 / 停攻击由宿主读标签决定；动画停住等表现留到后面再接。
 * 要不要挂到敌人身上由命中 GE 的 `OnApplicationGameplayEffects` 决定（见 UGE_DamageStagger），
 * 子弹和塔都不用写代码。眩晕（GE_Stun）是另一回事，以后再做。
 */
UCLASS()
class GENIUXYGAS_API UGE_Stagger : public UGE_GrantTags
{
	GENERATED_BODY()

public:
	UGE_Stagger();

	/** 僵直时长（秒）：受击闪红这类要跟僵直对齐的表现直接读这个，别另抄一份数 */
	static float GetStaggerSeconds();
};
