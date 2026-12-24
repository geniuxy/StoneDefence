#pragma once

#include "CoreMinimal.h"
#include "Animations/Instances/GeAnimInstanceSimpleBase.h"
#include "Types/TDEnemyDef.h"
#include "TDEnemyAnimInstance.generated.h"

class ATDEnemyBase;

/**
 * 敌人动画实例：只声明「待机 / 移动 / 攻击 / 受击 / 死亡」五个状态和切换条件，
 * 状态机推进、切段混合、序列求值、AnimNotify 派发都交给 UGeAnimInstanceSimpleBase（不用建 ABP）。
 * 动画资产来自 DT_Actor_Enemy 同一行（按属主敌人的身份 tag 查，由属主异步拉齐后再挂本类）。
 */
UCLASS()
class GENIUXYTD_API UTDEnemyAnimInstance : public UGeAnimInstanceSimpleBase
{
	GENERATED_BODY()

	/**********************************************************************/
	/*                          State Definition                          */
	/**********************************************************************/
protected:
	virtual void BuildAnimationStates(TArray<FGeSimpleAnimState>& OutStates) override;
	virtual void BuildAnimationTransitions(TArray<FGeSimpleAnimTransition>& OutTransitions) override;

	/**********************************************************************/
	/*                            State Inputs                            */
	/**********************************************************************/
protected:
	virtual void UpdateStateInputs(float DeltaSeconds) override;
	virtual bool ShouldRestartCurrentState() const override;
	virtual float GetStatePlayRate(const FName StateName) const override;

	/** 属主敌人（UpdateStateInputs 里取）：移速、AI 状态、僵直 / 死亡标签都从它读 */
	UPROPERTY(Transient)
	TObjectPtr<ATDEnemyBase> OwnerEnemy;

	/** 本帧输入快照（游戏线程写，切换条件 / GetStatePlayRate 读） */
	ETDEnemyState CachedEnemyState = ETDEnemyState::Moving;
	float CachedMoveSpeed = 0.f;
	float CachedBaseMoveSpeed = 0.f;
	bool bCachedStaggered = false;
	bool bCachedDead = false;
	bool bCachedAttackSwinging = false;

	/** 上一帧是否僵直 & 本帧是否刚中僵直（受击要重头播） */
	bool bWasStaggered = false;
	bool bStaggerStartedThisFrame = false;
};
