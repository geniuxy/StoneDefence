#pragma once

#include "CoreMinimal.h"
#include "Characters/TDCharacterBase.h"
#include "Types/TDEnemyDef.h"
#include "TDEnemyBase.generated.h"

class ATDPlayerStateBase;
class UStaticMeshComponent;
class UTDPathFollowComponent;
struct FOnAttributeChangeData;

/**
 * 敌人根：沿路径走到终点，按表里的到点行为攻击基地或自爆。
 * 血量 / 移速 / 攻击力 / 攻速 / 赏金都写在属性集里（DT_EnemyBaseStats）。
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
	/*                             GAS Setup                              */
	/**********************************************************************/
protected:
	virtual void BindGASChangeDelegates() override;
	virtual void UnBindGASChangeDelegates() override;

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

	/** 五段动画都是软引用：没加载就交给 StreamableManager 异步拉，加载完再挂 AnimInstance */
	void RequestEnemyAnimationLoad(const FTDEnemyDef& EnemyDef);

	/** 挂上 UTDEnemyAnimInstance 并恢复网格显示 */
	void ApplyEnemyAnimInstance();

	/**********************************************************************/
	/*                             AI State                               */
	/**********************************************************************/
protected:
	/** 状态切换唯一入口 */
	void SetEnemyState(ETDEnemyState NewState);

	/** 到终点：按 DT_Actor_Enemy 的 ArriveBehavior 分「攻击基地 / 自爆」 */
	void HandleArrived();

public:
	/** 对基地打一下（攻击动画上的 AN_AttackBase / 自爆共用）：伤害读属性集的 AttackDamage */
	void ApplyBaseDamageOnce();

protected:
	/** 服务器改、客户端收复制值（留给以后客户端按状态切表现用） */
	UPROPERTY(Replicated)
	ETDEnemyState EnemyState = ETDEnemyState::Moving;

	/** 正在做攻击动作：服务器每打出一发置真、按攻击动画时长到期置假；客户端据此切攻击段 / 待机段 */
	UPROPERTY(Replicated)
	bool bAttackSwinging = false;

	/** 本次攻击动作还剩多久（服务器） */
	float AttackSwingRemaining = 0.f;

	/** 下一次攻击基地的倒计时（服务器） */
	float BaseAttackCooldown = 0.f;

	/**********************************************************************/
	/*                             Settlement                             */
	/**********************************************************************/
protected:
	/** 赏金归谁：顺击杀者找到「谁的家伙」→ 它的控制器 → PlayerState；找不到就是无归属 */
	ATDPlayerStateBase* ResolveKillerPlayerState(const AActor* Killer) const;

	/** 离场通知：被打死、自爆都要调，不然波次永远清不了场 */
	void NotifyWaveRemoved();

	/**********************************************************************/
	/*                          Damage Feedback                           */
	/**********************************************************************/
protected:
	/** 血量掉了就在头顶飘一个伤害数字（本地表现，各端按属性复制各自弹、不发 RPC） */
	void HandleHealthChanged(const FOnAttributeChangeData& Data);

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
	/** 死亡动画播完要多久就留尸体多久；没配死亡动画返回 0（立刻销毁） */
	float ResolveDeathDuration() const;

	/** 血量归零：掉金币、通知波次、销毁——一局内的击杀结算只在这里做一次 */
	virtual void OnDeath(AActor* Killer) override;

	/**********************************************************************/
	/*                            Data Access                             */
	/**********************************************************************/
public:
	/** 僵直 / 死亡期间实际移速按 0 算，推进组件 / 飞行推进据此停步 */
	virtual float GetEffectiveMoveSpeed() const override { return (IsDead() || IsStaggered()) ? 0.f : GetMoveSpeed(); }

	/** 当前 AI 状态：动画实例按它切待机 / 攻击段 */
	ETDEnemyState GetEnemyState() const { return EnemyState; }

	/** 是否正在做攻击动作：动画实例据此在攻击段 / 待机段间切换（状态而已，不是事件计数） */
	bool IsAttackSwinging() const { return bAttackSwinging; }
};
