#include "Actors/Tower/TDProjectileTower.h"

#include "Components/StaticMeshComponent.h"

/**********************************************************************/
/*                               Firing                               */
/**********************************************************************/

FVector ATDProjectileTower::GetProjectileSpawnLocation() const
{
	if (!WeaponMesh)
	{
		return GetActorLocation();
	}

	// 法杖上的炮口插槽；没配插槽名 / 插槽不存在就退回武器网格位置，别让子弹从脚底飞出来
	if (!MuzzleSocket.IsNone() && WeaponMesh->DoesSocketExist(MuzzleSocket))
	{
		return WeaponMesh->GetSocketLocation(MuzzleSocket);
	}

	return WeaponMesh->GetComponentLocation();
}

/**********************************************************************/
/*                              Tower Def                             */
/**********************************************************************/

void ATDProjectileTower::ApplyTowerDefValues(const FTDTowerDef& TowerDef)
{
	Super::ApplyTowerDefValues(TowerDef);

	// 表里留空就继续用 C++ 默认的 Muzzle
	if (!TowerDef.MuzzleSocket.IsNone())
	{
		MuzzleSocket = TowerDef.MuzzleSocket;
	}
}
