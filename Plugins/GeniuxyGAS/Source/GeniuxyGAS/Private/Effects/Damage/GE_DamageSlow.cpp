#include "Effects/Damage/GE_DamageSlow.h"

#include "Effects/GrantTag/GE_Stagger.h"
#include "Effects/Modifier/Slow/GE_Slow.h"
#include "GameplayEffectComponents/AdditionalEffectsGameplayEffectComponent.h"

UGE_DamageSlow::UGE_DamageSlow()
{
	// 「伤害顺便挂减速 / 僵直」写在 GE 里：谁打谁那条链路（GA / 子弹 / 塔）完全不用知道减速这回事
	UAdditionalEffectsGameplayEffectComponent* AdditionalEffects =
		CreateDefaultSubobject<UAdditionalEffectsGameplayEffectComponent>(TEXT("AdditionalEffects"));

	FConditionalGameplayEffect SlowOnHit;
	SlowOnHit.EffectClass = UGE_Slow::StaticClass();
	AdditionalEffects->OnApplicationGameplayEffects.Add(SlowOnHit);

	FConditionalGameplayEffect StaggerOnHit;
	StaggerOnHit.EffectClass = UGE_Stagger::StaticClass();
	AdditionalEffects->OnApplicationGameplayEffects.Add(StaggerOnHit);

	// 原生 GE 必须自己把组件登记进 GEComponents（引擎 PostInitProperties 会校验，漏了会 ensure 失败）
	GEComponents.Add(AdditionalEffects);
}
