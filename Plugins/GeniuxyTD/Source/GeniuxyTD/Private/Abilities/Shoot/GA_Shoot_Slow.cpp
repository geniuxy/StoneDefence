#include "Abilities/Shoot/GA_Shoot_Slow.h"

#include "Actors/Projectile/TDProjectileBase.h"
#include "Effects/Damage/GE_DamageSlow.h"

UGA_Shoot_Slow::UGA_Shoot_Slow()
{
	// 子弹不需要特殊处理：减速挂在命中 GE 上
	ProjectileClass = ATDProjectileBase::StaticClass();
	ProjectileHitEffect = UGE_DamageSlow::StaticClass();
}
