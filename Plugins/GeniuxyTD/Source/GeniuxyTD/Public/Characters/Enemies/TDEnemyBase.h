#pragma once

#include "CoreMinimal.h"
#include "Characters/TDCharacterBase.h"
#include "TDEnemyBase.generated.h"

class ATDPlayerStateBase;
class UStaticMeshComponent;
class UTDPathFollowComponent;

/**
 * 敌人根：沿路径走到终点，扣基地血后消失。
 * 血量 / 移速 / 赏金都写在属性集里，子类和蓝图只填初始数值。
 */
UCLASS()
class GENIUXYTD_API ATDEnemyBase : public ATDCharacterBase
{
	GENERATED_BODY()

public:
	ATDEnemyBase(const FObjectInitializer& ObjectInitializer);

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	/**********************************************************************/
	/*                          Assembly & Stats                          */
	/**********************************************************************/
protected:
	UPROPERTY(VisibleAnywhere, Category = "TD|Enemy")
	TObjectPtr<UTDPathFollowComponent> PathFollow;

	/** 占位体：C++ 里直接 Spawn 也看得见；蓝图配上骨骼网格后自动隐藏 */
	UPROPERTY(VisibleAnywhere, Category = "TD|Enemy")
	TObjectPtr<UStaticMeshComponent> PlaceholderMesh;

	/**********************************************************************/
	/*                             Appearance                             */
	/**********************************************************************/
protected:
	/** 按身份 tag 查 DT_Actor_Enemy 套网格 / 材质；没配就保留占位圆柱 */
	void ApplyEnemyAppearance();

	/**********************************************************************/
	/*                             Settlement                             */
	/**********************************************************************/
protected:
	/** 赏金归谁：顺击杀者找到「谁的家伙」→ 它的控制器 → PlayerState；找不到就是无归属 */
	ATDPlayerStateBase* ResolveKillerPlayerState(const AActor* Killer) const;

	/** 离场通知：被打死和走到终点都要调，不然波次永远清不了场 */
	void NotifyWaveRemoved();

	/**********************************************************************/
	/*                              Path End                              */
	/**********************************************************************/
protected:
	/** 到终点：扣基地血，然后消失 */
	void HandlePathFinished();

	/**********************************************************************/
	/*                               Death                                */
	/**********************************************************************/
protected:
	/** 血量归零：掉金币、通知波次、销毁——一局内的击杀结算只在这里做一次 */
	virtual void OnDeath(AActor* Killer) override;

	/**********************************************************************/
	/*                        Components & Tuning                         */
	/**********************************************************************/
protected:
	/** 走到终点扣多少基地血 */
	UPROPERTY(EditAnywhere, Category = "TD|Enemy", meta = (ClampMin = "0"))
	int32 BaseDamage = 1;
};
