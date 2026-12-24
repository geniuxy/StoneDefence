#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "GeAnimInstanceSimpleBase.generated.h"

class UAnimSequenceBase;

/**********************************************************************/
/*                          Evaluation Proxy                          */
/**********************************************************************/
/** 自建求值代理（定义在 .cpp）：没有动画蓝图图节点，Evaluate 直接按当前状态求序列 / 蒙太奇 pose */
struct FGeAnimInstanceSimpleProxy;

/** 一个动画状态：播哪段资产、循环还是播一次、进这个状态时过渡多久 */
struct FGeSimpleAnimState
{
	/** 状态名：切换条件 / NextState / 默认状态都用它引用 */
	FName StateName;

	/** 播的资产（AnimSequence / AnimComposite / AnimMontage；谁给状态谁负责加载好，基类不读盘） */
	UAnimSequenceBase* Animation = nullptr;

	/** true = 循环播；false = 播一次后停在末帧（等条件切走） */
	bool bLoop = true;

	/** 这个状态自己的播放速率倍率（乘在序列自带的 RateScale 上） */
	float PlayRate = 1.f;

	/** 进入这个状态时的过渡时长（秒）；<= 0 用 GetDefaultBlendTime() */
	float BlendTime = 0.f;
};

/** 状态切换条件：数组顺序就是优先级，第一个条件为 true 的生效（写在最前面的最优先） */
struct FGeSimpleAnimTransition
{
	/** 条件成立时切到的状态名 */
	FName TargetState;

	/** 切换条件：游戏线程每帧判（可以安全读 Actor / 属性）；不限定"从哪个状态来"，条件自己写清楚就行 */
	TFunction<bool()> Condition;
};

/**
 * 纯 C++ 实现的动画实例基类：**不建动画蓝图资产**也能跑一个状态机。
 *
 * 子类只填两张表：
 *   BuildAnimationStates      有哪些状态、每个状态播哪个 UAnimSequenceBase（序列 / 复合 / 蒙太奇）；
 *   BuildAnimationTransitions 按什么条件切到哪个状态（顺序即优先级）。
 * 状态机推进、切段过渡混合、序列求值、AnimNotify 派发都在基类里（自建 FAnimInstanceProxy 完成）。
 *
 * 线程约定（和整个动画插件一致）：
 *   NativeUpdateAnimation            游戏线程：先 UpdateStateInputs 缓存输入，再顺序判条件得到"想要的状态"；
 *   NativeThreadSafeUpdateAnimation  动画线程：按想要的状态切段 / 推进时间 / 收本帧跨过的 AnimNotify；
 *   代理 Evaluate                    动画线程：求 pose（当前段 + 0.x 秒过渡混合）；
 *   代理 Update                      动画线程：把跨过的 AnimNotify 塞进通知队列。
 */
UCLASS(Abstract)
class GENIUXYANIMATION_API UGeAnimInstanceSimpleBase : public UAnimInstance
{
	GENERATED_BODY()

	friend struct FGeAnimInstanceSimpleProxy;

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
	/*                            Subclass API                            */
	/**********************************************************************/
protected:
	/** 子类实现：填状态表（初始化时调一次）。传进来的动画必须保证已经加载好（Get() 非空）：
	 *  基类只在这里取一次状态表，指针为空就当没配这个状态，之后资产加载完了也不会补 */
	virtual void BuildAnimationStates(TArray<FGeSimpleAnimState>& OutStates) PURE_VIRTUAL(
		UGeAnimInstanceSimpleBase::BuildAnimationStates,
	);

	/** 子类实现：填切换条件表（初始化时调一次；条件本身每帧在游戏线程判） */
	virtual void BuildAnimationTransitions(TArray<FGeSimpleAnimTransition>& OutTransitions) PURE_VIRTUAL(
		UGeAnimInstanceSimpleBase::BuildAnimationTransitions,
	);

	/** 初始状态名：留空 = 状态表第一项 */
	virtual FName GetInitialStateName() const { return NAME_None; }

	/** 每帧判切换条件之前调用（游戏线程）：子类在这里把本帧要用的输入缓存成纯数据 */
	virtual void UpdateStateInputs(float DeltaSeconds)
	{
	}

	/** 本帧是否要求把当前状态从头重播（例如受击又中一发）：只返回 true 的那一帧生效，无过渡 */
	virtual bool ShouldRestartCurrentState() const { return false; }

	/** 某状态的动态播放速率倍率（游戏线程每帧取一次，用来按运行时数据调速，如按移速缩放步频）；默认 1 */
	virtual float GetStatePlayRate(const FName StateName) const { return 1.f; }

	/** 状态没单独配 BlendTime 时的默认过渡时长（秒） */
	virtual float GetDefaultBlendTime() const { return 0.15f; }

	/** 这个状态有没有建出来（表里没配资产的状态不会进状态表，条件里先判一下再切） */
	bool HasAnimationState(const FName& StateName) const { return FindState(StateName) != nullptr; }

	/** 当前"想要的状态"（游戏线程上最近一次判条件的结果） */
	FName GetRequestedStateName() const { return RequestedStateName; }

	/** 往状态表加一个状态：Animation 必须已经加载好（为空不加，表里没配资产的状态不建），返回加进去的那条（没加返回 nullptr） */
	static FGeSimpleAnimState* AddState(
		TArray<FGeSimpleAnimState>& OutStates, const FName& StateName, UAnimSequenceBase* Animation,
		bool bLoop = true, float PlayRate = 1.f, float BlendTime = 0.f
	);

	/** 往条件表加一条切换（数组顺序即优先级）；Condition 为空不加 */
	static FGeSimpleAnimTransition* AddTransition(
		TArray<FGeSimpleAnimTransition>& OutTransitions, const FName& TargetState, TFunction<bool()> Condition
	);

	/**********************************************************************/
	/*                          Animation Data                            */
	/**********************************************************************/
private:
	/** 按状态名查状态定义（找不到返回 nullptr） */
	const FGeSimpleAnimState* FindState(const FName& StateName) const;

	/** 状态表 / 条件表：初始化时由子类填一次，之后只读 */
	TArray<FGeSimpleAnimState> States;
	TArray<FGeSimpleAnimTransition> Transitions;

	/** 子类默认过渡时长（初始化时取一次，动画线程不再调 UObject 虚函数） */
	float CachedDefaultBlendTime = 0.15f;

	/**********************************************************************/
	/*                           State Snapshot                           */
	/**********************************************************************/
private:
	/** 游戏线程每帧写过条件的快照，动画线程只读这几个 */
	FName RequestedStateName;
	float RequestedStatePlayRate = 1.f;
	bool bPendingRestart = false;

	/**********************************************************************/
	/*                          Playback State                            */
	/**********************************************************************/
private:
	/** 动画线程：按快照切段 / 推进时间（重播 / 过渡混合 / RateScale / 本帧通知区间都在这） */
	void AdvancePlayback(float DeltaSeconds);

	FName CurrentStateName;
	UAnimSequenceBase* CurrentAnimation = nullptr;
	float CurrentTime = 0.f;
	float CurrentPlayRate = 1.f;
	bool bCurrentLooping = true;

	/** 过渡源：切段时把旧段冻结在切走那一刻，混完就清掉 */
	UAnimSequenceBase* PrevAnimation = nullptr;
	float PrevTime = 0.f;
	float BlendElapsed = 0.f;
	float CurrentBlendDuration = 0.15f;

	/** 本帧推进的时间区间：代理 Update 按它把跨过的 AnimNotify 塞进通知队列 */
	UAnimSequenceBase* PendingNotifyAnimation = nullptr;
	float PendingNotifyStartTime = 0.f;
	float PendingNotifyDelta = 0.f;
	bool bPendingNotifyLooping = false;
	bool bPendingNotifyValid = false;
};
