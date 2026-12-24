#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Types/TDEnemyDef.h"
#include "TDEnemyAnimInstance.generated.h"

class ATDEnemyBase;
class UAnimSequenceBase;

/**********************************************************************/
/*                          Evaluation Proxy                          */
/**********************************************************************/
/** 自建求值代理（定义在 .cpp）：没有动画蓝图图节点，Evaluate 直接按状态求序列 pose */
struct FTDEnemyAnimInstanceProxy;

/** 敌人在播哪一段：换段才做过渡，同段只推进时间 */
enum class ETDEnemyAnimPhase : uint8
{
	None,
	Idle,
	Move,
	Attack,
	Hit,
	Death,
};

/**
 * 敌人动画实例：待机 / 移动 / 攻击 / 受击 / 死亡的状态机和序列求值都在 C++ 里，不依赖动画蓝图资产。
 * 位移不走 CharacterMovement（速度读属性集、位置由推进组件摆），所以不走 UGeAnimInstanceBase 那条线；
 * 动画资产按属主敌人的身份 tag 从 DT_Actor_Enemy 查。
 */
UCLASS()
class GENIUXYTD_API UTDEnemyAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

	friend struct FTDEnemyAnimInstanceProxy;

	/**********************************************************************/
	/*                             Lifecycle                              */
	/**********************************************************************/
public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;

	/**********************************************************************/
	/*                          Animation Setup                           */
	/**********************************************************************/
private:
	/** 按属主的身份 tag 查一次 DT_Actor_Enemy，把各段动画资产加载进来 */
	void LoadAnimationAssets();

	/** 属主敌人：移速、AI 状态、僵直 / 死亡标签都从它读 */
	UPROPERTY(Transient)
	TObjectPtr<ATDEnemyBase> OwnerEnemy;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> MoveAnimation;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> AttackAnimation;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> HitAnimation;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> DeathAnimation;

	bool bAnimationAssetsLoaded = false;

	/**********************************************************************/
	/*                           State Snapshot                           */
	/**********************************************************************/
private:
	/** 游戏线程每帧写的输入快照，动画线程只读这几个 */
	float CachedMoveSpeed = 0.f;
	float CachedBaseMoveSpeed = 0.f;
	ETDEnemyState CachedEnemyState = ETDEnemyState::Moving;
	bool bCachedAttackSwinging = false;
	bool bCachedStaggered = false;
	bool bCachedDead = false;

	/**********************************************************************/
	/*                          Playback State                            */
	/**********************************************************************/
private:
	/** 按本帧快照选段 / 切段 / 推进时间（动画线程） */
	void AdvancePlayback(float DeltaSeconds);

	ETDEnemyAnimPhase CurrentPhase = ETDEnemyAnimPhase::None;
	UAnimSequenceBase* CurrentAnimation = nullptr;
	float CurrentTime = 0.f;
	float CurrentPlayRate = 1.f;
	bool bCurrentLooping = true;

	/** 过渡源：切段时把旧段冻结在那一帧，混完就清掉 */
	UAnimSequenceBase* PrevAnimation = nullptr;
	float PrevTime = 0.f;
	float BlendElapsed = 0.f;

	/** 上一帧是否僵直：再次中招要从头播受击 */
	bool bWasStaggered = false;

	/** 本帧推进的时间区间：代理 Update 按它把跨过的 AnimNotify 塞进通知队列（攻击动画靠 Notify 扣血） */
	UAnimSequenceBase* PendingNotifyAnimation = nullptr;
	float PendingNotifyStartTime = 0.f;
	float PendingNotifyDelta = 0.f;
	bool bPendingNotifyLooping = false;
	bool bPendingNotifyValid = false;

	/** 切段过渡时长：攻击 ↔ 待机之间放宽一点，其它（受击 / 死亡 / 移动）保持短过渡 */
	static constexpr float BlendDuration = 0.15f;
	static constexpr float AttackBlendDuration = 0.35f;
	float CurrentBlendDuration = BlendDuration;
};
