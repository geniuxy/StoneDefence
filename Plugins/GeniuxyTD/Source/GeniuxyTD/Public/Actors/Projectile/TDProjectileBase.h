// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Actors/GeProjectileBase.h"
#include "TDProjectileBase.generated.h"

/**
 * 塔的子弹：在 GeProjectileBase 的「飞 + 撞」之上，加了塔攻打敌人这一层（只打 `TD.Enemy`、按目标追人）。
 *
 * 三种子弹就是三种配置，不用各建一个类：
 * - **追踪单体**：出膛带 Target，`bHitOthersOnTheWay = false`
 * - **追踪 + 途中也打**：带 Target，`bHitOthersOnTheWay = true`（路上撞到的敌人也结算，子弹继续奔向目标）
 * - **沿方向直飞**：不带 Target，方向由出膛时给（`bHitOthersOnTheWay` 无所谓，撞到谁算谁）
 */
UCLASS()
class GENIUXYTD_API ATDProjectileBase : public AGeProjectileBase
{
	GENERATED_BODY()

public:
	ATDProjectileBase();

	/** 出生点就是炮口，两端各播一次炮口闪光（initial Transform 是复制的，位置一致） */
	virtual void BeginPlay() override;

	/** 记下追踪目标并把初始方向掰向它（没给目标就按传进来的方向飞） */
	virtual void InitProjectile(const FGeProjectileParams& Params) override;

protected:
	/** 打中：先按基类结算伤害，再播命中 cue（命中判定本来也只在服务器） */
	virtual void HandleHit(AActor* HitActor) override;

	virtual bool CanHit(const AActor* Other) const override;

	/**
	 * 只看「是不是能吃伤害的敌人」，不套「只打锁定目标」那条限制。
	 * 溅射 / 穿透这类「顺带打路人」的逻辑用这个判据，别再自己拼一遍 ASC + 标签。
	 */
	bool IsDamageableEnemy(const AActor* Other) const;

	/** 打到锁定的目标才停；途中撞到的路人继续飞 */
	virtual bool ShouldStopOnHit(const AActor* Other) const override;

	/** 有目标就每帧把方向追过去 */
	virtual void UpdateDirection(float DeltaSeconds) override;

	/**********************************************************************/
	/*                             Presentation                           */
	/**********************************************************************/
protected:
	/** 命中表现的半径：0 = 用 Notify 默认值；溅射弹覆写成溅射半径，让命中球和范围圈一次画完 */
	virtual float GetImpactCueMagnitude() const;

private:
	void PlayImpactCue(AActor* HitActor);

	/**********************************************************************/
	/*                            Hit Feedback                            */
	/**********************************************************************/
protected:
	/** 命中后触发目标的受击闪红；僵直不在这里，由命中 GE 的 OnApplicationGameplayEffects 决定 */
	void ApplyHitFlashTo(AActor* Victim);

	/**********************************************************************/
	/*                              Tuning                                */
	/**********************************************************************/
protected:
	/** 途中撞到的其他敌人也结算？false = 只打锁定的目标，从别人身上穿过去 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Projectile")
	bool bHitOthersOnTheWay = false;

	/**********************************************************************/
	/*                           Runtime State                            */
	/**********************************************************************/
private:
	/** 只在服务器用；客户端靠复制来的 MoveDir 飞，不需要知道目标是谁 */
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> Target;
};
