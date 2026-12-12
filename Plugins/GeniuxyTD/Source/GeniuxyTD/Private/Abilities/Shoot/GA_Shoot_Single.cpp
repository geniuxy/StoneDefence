#include "Abilities/Shoot/GA_Shoot_Single.h"

#include "Actors/Projectile/TDProjectileBase.h"
#include "Tags/AbilityTags.h"
#include "Tags/EventTags.h"

UGA_Shoot_Single::UGA_Shoot_Single()
{
	AbilityDefTag = AbilityTags::Ge_Ability_Shoot_Single;
	TriggerEventTag = EventTags::Ge_Event_Shoot_Single;

	// 只打 TD.Enemy 的普通弹；身份 / 开火事件沿用父类的 Ge.Ability.Shoot / Ge.Event.Shoot
	ProjectileClass = ATDProjectileBase::StaticClass();
}
