#include "Abilities/Shoot/GA_Shoot_Splash.h"

#include "Actors/Projectile/TDSplashProjectile.h"

UGA_Shoot_Splash::UGA_Shoot_Splash()
{
	ProjectileClass = ATDSplashProjectile::StaticClass();
}
