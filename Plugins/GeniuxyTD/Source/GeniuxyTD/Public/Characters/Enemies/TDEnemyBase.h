#pragma once

#include "CoreMinimal.h"
#include "Characters/TDCharacterBase.h"
#include "Types/TDEnemyDef.h"
#include "TDEnemyBase.generated.h"

class ATDPlayerStateBase;
class UStaticMeshComponent;
class UTDPathFollowComponent;

/**
 * 敌人根：沿路径走到终点，按表里的到点行为攻击基地或自爆。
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
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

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
	/** 按身份 tag 查 DT_Actor_Enemy 套网格 / 材质 / 移动动画；没配就保留占位圆柱 */
	void ApplyEnemyAppearance();

	/**********************************************************************/
	/*                             AI State                               */
	/**********************************************************************/
protected:
	/** 状态切换唯一入口：改复制值 + 打屏（客户端由 OnRep 打） */
	void SetEnemyState(ETDEnemyState NewState);

	/** 到终点：按 DT_Actor_Enemy 的 ArriveBehavior 分「攻击基地 / 自爆」 */
	void HandleArrived();

	/** 对基地打一下（到点第一下、周期攻击、自爆共用）：伤害读属性集的 AttackDamage */
	void ApplyBaseDamageOnce();

	UFUNCTION()
	void OnRep_EnemyState();

	/** 服务器改、客户端收复制值 */
	UPROPERTY(ReplicatedUsing = OnRep_EnemyState)
	ETDEnemyState EnemyState = ETDEnemyState::Moving;

	/** 下一次攻击基地的倒计时（服务器） */
	float BaseAttackCooldown = 0.f;

	/**********************************************************************/
	/*                            Hit Feedback                            */
	/**********************************************************************/
public:
	/** 被子弹打中：受击闪红（时长跟 UGE_Stagger 走，服务器调；闪红用敌人自己的 ASC 多播到各端） */
	void ApplyHitFlash();

	/**********************************************************************/
	/*                             Settlement                             */
	/**********************************************************************/
protected:
	/** 赏金归谁：顺击杀者找到「谁的家伙」→ 它的控制器 → PlayerState；找不到就是无归属 */
	ATDPlayerStateBase* ResolveKillerPlayerState(const AActor* Killer) const;

	/** 离场通知：被打死、自爆都要调，不然波次永远清不了场 */
	void NotifyWaveRemoved();

	/**********************************************************************/
	/*                              Path End                              */
	/**********************************************************************/
protected:
	/** 到终点：交给状态机（自爆 / 停下来打基地） */
	void HandlePathFinished();

	/**********************************************************************/
	/*                               Death                                */
	/**********************************************************************/
protected:
	/** 血量归零：掉金币、通知波次、销毁——一局内的击杀结算只在这里做一次 */
	virtual void OnDeath(AActor* Killer) override;

	/**********************************************************************/
	/*                            Data Access                             */
	/**********************************************************************/
public:
	/** 僵直期间实际移速按 0 算，推进组件 / 飞行推进据此停步 */
	virtual float GetEffectiveMoveSpeed() const override { return IsStaggered() ? 0.f : GetMoveSpeed(); }
};
