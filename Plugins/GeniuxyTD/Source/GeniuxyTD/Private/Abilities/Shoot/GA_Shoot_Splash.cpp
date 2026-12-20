#include "Abilities/Shoot/GA_Shoot_Splash.h"

#include "Actors/Projectile/TDSplashProjectile.h"
#include "Effects/Damage/GE_DamageStagger.h"

UGA_Shoot_Splash::UGA_Shoot_Splash()
{
	ProjectileClass = ATDSplashProjectile::StaticClass();

	// 命中带僵直（GE 的 OnApplicationGameplayEffects 里挂了 UGE_Stagger）；不想要就换回 UGE_Damage
	ProjectileHitEffect = UGE_DamageStagger::StaticClass();
}
