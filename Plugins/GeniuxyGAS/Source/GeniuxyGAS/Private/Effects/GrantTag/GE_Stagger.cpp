#include "Effects/GrantTag/GE_Stagger.h"

#include "Tags/StatsTags.h"

namespace
{
	/** 僵直时长（秒）：先和 UGE_Slow 一样写死，要按子弹调就做 GE 子类覆盖 */
	constexpr float StaggerSeconds = 0.2f;
}

UGE_Stagger::UGE_Stagger()
{
	// 和 GE_Slow 同款：Duration + 按目标限 1 层、再中刷新时长（连打不会叠）
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(StaggerSeconds));

	StackingType = EGameplayEffectStackingType::AggregateByTarget;
	StackLimitCount = 1;
	StackDurationRefreshPolicy = EGameplayEffectStackingDurationPolicy::RefreshOnSuccessfulApplication;
	StackPeriodResetPolicy = EGameplayEffectStackingPeriodPolicy::ResetOnSuccessfulApplication;

	AddGrantedTag(StatsTags::Ge_Stats_Staggered);
}

float UGE_Stagger::GetStaggerSeconds()
{
	return StaggerSeconds;
}
