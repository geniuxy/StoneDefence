// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/Tower/TDTowerBase.h"
#include "Interfaces/GeProjectileSource.h"
#include "TDProjectileTower.generated.h"

/**
 * 投射物塔：比通用塔多出「从哪儿出膛」和「打什么子弹」两件事。
 * 地刺 / 光环 / 瞬时射线 / 近战守卫也有射程但不打飞行物，所以这层不能并进 ATDTowerBase。
 * 单体 / 溅射 / 减速**不是三个类**：它们是这一层的蓝图子类 + 攻击数据（子弹类、命中 GE、冷却）。
 */
UCLASS(Abstract)
class GENIUXYTD_API ATDProjectileTower : public ATDTowerBase, public IGeProjectileSource
{
	GENERATED_BODY()

	/**********************************************************************/
	/*                               Firing                               */
	/**********************************************************************/
public:
	/** 出膛点：武器网格上的 `MuzzleSocket`（留空 / 找不到就退回武器网格位置），GA 生投射物时用 */
	virtual FVector GetProjectileSpawnLocation() const override;

	/**********************************************************************/
	/*                              Tower Def                             */
	/**********************************************************************/
protected:
	/** 炮口插槽名 / 子弹类都从表里来（`FTDTowerDef::MuzzleSocket` / `ProjectileClass`） */
	virtual void ApplyTowerDefValues(const FTDTowerDef& TowerDef) override;

private:
	/** 出膛点插槽名：表里留空就继续用这个默认值 */
	FName MuzzleSocket = TEXT("Muzzle");
};
