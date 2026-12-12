#include "Abilities/Shoot/GA_Shoot_Splash.h"

#include "Actors/Projectile/TDSplashProjectile.h"
#include "Tags/AbilityTags.h"
#include "Tags/EventTags.h"

UGA_Shoot_Splash::UGA_Shoot_Splash()
{
	// 自己有独立的事件和配置行（冷却 / 消耗仍然去表里按这个 tag 查）
	AbilityDefTag = AbilityTags::Ge_Ability_Shoot_Splash;
	TriggerEventTag = EventTags::Ge_Event_Shoot_Splash;

	ProjectileClass = ATDSplashProjectile::StaticClass();
}
