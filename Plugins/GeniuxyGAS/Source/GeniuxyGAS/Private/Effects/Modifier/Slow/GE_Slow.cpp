#include "Effects/Modifier/Slow/GE_Slow.h"

#include "AttributeSets/GeAttributeSetBase.h"

namespace
{
	/** 减速倍率：0.5 = 速度砍半（乘算语义，见 UGE_AttributeModifier 的说明） */
	constexpr float SlowMultiplier = 0.5f;

	/** 减速持续时长（秒） */
	constexpr float SlowSeconds = 2.f;
}

UGE_Slow::UGE_Slow()
{
	// 撑一会就到期：减速是「短时压制」，不该像 buff 那样等人来摘
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(SlowSeconds));

	// 限 1 层 + 再挂就刷新时长：不加这个，连中两发会叠成 0.5 × 0.5 = 0.25 倍速。
	// 按目标聚合（不是按施法者）：多座减速塔打同一个敌人也只吃一层减速
	StackingType = EGameplayEffectStackingType::AggregateByTarget;
	StackLimitCount = 1;
	StackDurationRefreshPolicy = EGameplayEffectStackingDurationPolicy::RefreshOnSuccessfulApplication;
	StackPeriodResetPolicy = EGameplayEffectStackingPeriodPolicy::ResetOnSuccessfulApplication;

	AddMultiplicativeModifier(UGeAttributeSetBase::GetMoveSpeedAttribute(), SlowMultiplier);
}
