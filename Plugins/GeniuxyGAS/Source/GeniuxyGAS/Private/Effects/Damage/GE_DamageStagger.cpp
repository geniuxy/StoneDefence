#include "Effects/Damage/GE_DamageStagger.h"

#include "Effects/GrantTag/GE_Stagger.h"
#include "GameplayEffectComponents/AdditionalEffectsGameplayEffectComponent.h"
#include "Tags/CueTags.h"

UGE_DamageStagger::UGE_DamageStagger()
{
	// 「打中就僵直 / 闪红」写在命中 GE 里：子弹 / 塔不用知道僵直这回事
	UAdditionalEffectsGameplayEffectComponent* AdditionalEffects =
		CreateDefaultSubobject<UAdditionalEffectsGameplayEffectComponent>(TEXT("AdditionalEffects"));

	FConditionalGameplayEffect StaggerOnHit;
	StaggerOnHit.EffectClass = UGE_Stagger::StaticClass();
	AdditionalEffects->OnApplicationGameplayEffects.Add(StaggerOnHit);

	// 原生 GE 必须自己把组件登记进 GEComponents（引擎 PostInitProperties 会校验，漏了会 ensure 失败）
	GEComponents.Add(AdditionalEffects);

	// 受击闪红跟着 GE 走：Instant GE 应用完由 GAS 自动对目标两端播 Executed cue，子弹 / 敌人不用再手写一遍
	GameplayCues.Add(FGameplayEffectCue(CueTags::Ge_Cue_HitFlash, 1.f, 1.f));
}
