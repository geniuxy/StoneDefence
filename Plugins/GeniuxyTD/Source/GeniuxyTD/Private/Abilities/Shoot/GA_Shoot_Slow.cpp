#include "Abilities/Shoot/GA_Shoot_Slow.h"

#include "Actors/Projectile/TDProjectileBase.h"
#include "Effects/Damage/GE_DamageSlow.h"
#include "Tags/AbilityTags.h"
#include "Tags/EventTags.h"

UGA_Shoot_Slow::UGA_Shoot_Slow()
{
	AbilityDefTag = AbilityTags::Ge_Ability_Shoot_Slow;
	TriggerEventTag = EventTags::Ge_Event_Shoot_Slow;

	// 子弹不需要特殊处理：减速挂在命中 GE 上
	ProjectileClass = ATDProjectileBase::StaticClass();
	ProjectileHitEffect = UGE_DamageSlow::StaticClass();
}
