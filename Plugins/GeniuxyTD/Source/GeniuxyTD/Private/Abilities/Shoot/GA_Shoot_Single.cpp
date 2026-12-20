#include "Abilities/Shoot/GA_Shoot_Single.h"

#include "Actors/Projectile/TDProjectileBase.h"
#include "Effects/Damage/GE_DamageStagger.h"

UGA_Shoot_Single::UGA_Shoot_Single()
{
	// 只打 TD.Enemy 的普通弹；身份 / 开火事件沿用父类的 Ge.Ability.Shoot / Ge.Event.Shoot
	ProjectileClass = ATDProjectileBase::StaticClass();

	// 命中带僵直（GE 的 OnApplicationGameplayEffects 里挂了 UGE_Stagger）；不想要就换回 UGE_Damage
	ProjectileHitEffect = UGE_DamageStagger::StaticClass();
}
