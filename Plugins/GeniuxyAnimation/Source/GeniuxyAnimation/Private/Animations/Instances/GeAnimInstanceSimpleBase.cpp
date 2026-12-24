#include "Animations/Instances/GeAnimInstanceSimpleBase.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimNotifyQueue.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AttributesRuntime.h"
#include "AnimationRuntime.h"
#include "Utils/GeDebugHelper.h"

namespace
{
	/**
	 * 求一段资产的 pose：序列 / 复合走 GetAnimationPose；蒙太奇在引擎里调这个 API 会 check(false)，
	 * 这里改成直接求它第一个 Slot 的 AnimTrack（单段简单蒙太奇够用，多 Section 分支的完整蒙太奇不支持）。
	 */
	void EvaluateAnimationPose(
		const UAnimSequenceBase* Animation, FAnimationPoseData& OutputData, const FAnimExtractContext& ExtractContext)
	{
		if (const UAnimMontage* Montage = Cast<UAnimMontage>(Animation))
		{
			if (Montage->SlotAnimTracks.Num() > 0)
			{
				Montage->SlotAnimTracks[0].AnimTrack.GetAnimationPose(OutputData, ExtractContext);
			}
			else
			{
				OutputData.GetPose().ResetToRefPose();
			}
			return;
		}

		Animation->GetAnimationPose(OutputData, ExtractContext);
	}
}

/**********************************************************************/
/*                          Evaluation Proxy                          */
/**********************************************************************/

struct FGeAnimInstanceSimpleProxy : public FAnimInstanceProxy
{
	explicit FGeAnimInstanceSimpleProxy(UAnimInstance* InInstance)
		: FAnimInstanceProxy(InInstance)
	{
	}

	/** 没有动画蓝图图节点，这里就是唯一的 pose 来源：当前段 + 过渡混合 */
	virtual bool Evaluate(FPoseContext& Output) override;

	/** 没有资产播放器节点引擎不会自己收通知：这里按本帧跨过的时间区间把 AnimNotify 塞进通知队列 */
	virtual void Update(float DeltaSeconds) override;
};

void FGeAnimInstanceSimpleProxy::Update(float DeltaSeconds)
{
	// 动画工作线程：NativeThreadSafeUpdateAnimation 里 AdvancePlayback 推进完 CurrentTime 之后才调到这里，本帧数据是最新的
	FAnimInstanceProxy::Update(DeltaSeconds);

	const UGeAnimInstanceSimpleBase* Instance = Cast<UGeAnimInstanceSimpleBase>(GetAnimInstanceObject());
	if (!Instance || !Instance->bPendingNotifyValid || !Instance->PendingNotifyAnimation)
	{
		return;
	}

	// 本类自己算 pose，没有序列播放器节点，引擎的 Sync 不会帮我们收 Notify；这里按本帧跨过的时间区间把
	// 序列里的 Notify 取出来塞进本代理的 NotifyQueue（bLooping 让循环动画绕回开头时也不漏）。
	// 只是入队：回到游戏线程后引擎 DispatchQueuedAnimEvents 逐个触发 UAnimNotify::Notify。
	FAnimTickRecord TickRecord;
	TickRecord.bLooping = Instance->bPendingNotifyLooping;
	FAnimNotifyContext NotifyContext(TickRecord);
	Instance->PendingNotifyAnimation->GetAnimNotifies(
		Instance->PendingNotifyStartTime, Instance->PendingNotifyDelta, NotifyContext);

	if (NotifyContext.ActiveNotifies.Num() > 0)
	{
		AddAnimNotifies(NotifyContext.ActiveNotifies, 1.f);
	}
}

bool FGeAnimInstanceSimpleProxy::Evaluate(FPoseContext& Output)
{
	const UGeAnimInstanceSimpleBase* Instance = Cast<UGeAnimInstanceSimpleBase>(GetAnimInstanceObject());
	if (!Instance || !Instance->CurrentAnimation)
	{
		Output.ResetToRefPose();
		return true;
	}

	const FAnimExtractContext ExtractContext(
		static_cast<double>(Instance->CurrentTime), false, FDeltaTimeRecord(), Instance->bCurrentLooping);
	FAnimationPoseData OutputData(Output);

	const bool bBlending = Instance->PrevAnimation
		&& Instance->CurrentBlendDuration > KINDA_SMALL_NUMBER
		&& Instance->BlendElapsed < Instance->CurrentBlendDuration;
	if (!bBlending)
	{
		EvaluateAnimationPose(Instance->CurrentAnimation, OutputData, ExtractContext);
		return true;
	}

	FCompactPose CurrentPose;
	CurrentPose.SetBoneContainer(&Output.Pose.GetBoneContainer());
	FBlendedCurve CurrentCurve;
	CurrentCurve.InitFrom(Output.Curve);
	UE::Anim::FStackAttributeContainer CurrentAttributes;
	FAnimationPoseData CurrentData(CurrentPose, CurrentCurve, CurrentAttributes);
	EvaluateAnimationPose(Instance->CurrentAnimation, CurrentData, ExtractContext);

	FCompactPose PrevPose;
	PrevPose.SetBoneContainer(&Output.Pose.GetBoneContainer());
	FBlendedCurve PrevCurve;
	PrevCurve.InitFrom(Output.Curve);
	UE::Anim::FStackAttributeContainer PrevAttributes;
	FAnimationPoseData PrevData(PrevPose, PrevCurve, PrevAttributes);
	EvaluateAnimationPose(
		Instance->PrevAnimation,
		PrevData,
		FAnimExtractContext(static_cast<double>(Instance->PrevTime))
	);

	const float BlendAlpha = FMath::Clamp(Instance->BlendElapsed / Instance->CurrentBlendDuration, 0.f, 1.f);
	FAnimationRuntime::BlendTwoPosesTogether(CurrentData, PrevData, BlendAlpha, OutputData);
	return true;
}

/**********************************************************************/
/*                             Lifecycle                              */
/**********************************************************************/

void UGeAnimInstanceSimpleBase::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	BuildAnimationStates(States);
	BuildAnimationTransitions(Transitions);
	CachedDefaultBlendTime = GetDefaultBlendTime();

	// additive 序列的 pose 是相对基准的偏移量（旋转≈单位、位移≈0），当全身动画播会把角色塌掉：统一挡掉当没配
	for (FGeSimpleAnimState& State : States)
	{
		if (State.Animation && State.Animation->IsValidAdditive())
		{
			Debug::Print(FString::Printf(TEXT("[AnimSimple] %s 是 additive 动画，请把它的 Additive Anim Type 改成 No Additive"),
			                             *State.Animation->GetName()), TEXT("AnimSimple.Additive"), 5.f,
			             FColor::Orange);
			State.Animation = nullptr;
		}
		if (State.BlendTime <= 0.f)
		{
			State.BlendTime = CachedDefaultBlendTime;
		}
	}

	FName Initial = GetInitialStateName();
	if (Initial.IsNone() && States.Num() > 0)
	{
		Initial = States[0].StateName;
	}
	RequestedStateName = Initial;

	if (const FGeSimpleAnimState* InitialState = FindState(Initial))
	{
		CurrentStateName = Initial;
		CurrentAnimation = InitialState->Animation;
		CurrentTime = 0.f;
		bCurrentLooping = InitialState->bLoop;
		CurrentPlayRate = InitialState->PlayRate;
		CurrentBlendDuration = InitialState->BlendTime;
	}
}

void UGeAnimInstanceSimpleBase::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	UpdateStateInputs(DeltaSeconds);

	// 条件顺序就是优先级：第一个成立的生效；一个都不成立的保持上一次想要的状态
	FName NextRequested = RequestedStateName;
	for (const FGeSimpleAnimTransition& Transition : Transitions)
	{
		if (Transition.Condition && Transition.Condition())
		{
			NextRequested = Transition.TargetState;
			break;
		}
	}

	// 目标状态没建出来（表里没配资产）就忽略，维持当前状态
	if (!NextRequested.IsNone() && FindState(NextRequested))
	{
		RequestedStateName = NextRequested;
	}

	RequestedStatePlayRate = GetStatePlayRate(RequestedStateName);
	bPendingRestart = ShouldRestartCurrentState();
}

void UGeAnimInstanceSimpleBase::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);

	AdvancePlayback(DeltaSeconds);
}

FAnimInstanceProxy* UGeAnimInstanceSimpleBase::CreateAnimInstanceProxy()
{
	return new FGeAnimInstanceSimpleProxy(this);
}

/**********************************************************************/
/*                            Subclass API                            */
/**********************************************************************/

FGeSimpleAnimState* UGeAnimInstanceSimpleBase::AddState(
	TArray<FGeSimpleAnimState>& OutStates, const FName& StateName, UAnimSequenceBase* Animation,
	bool bLoop, float PlayRate, float BlendTime)
{
	if (!Animation)
	{
		return nullptr;
	}

	FGeSimpleAnimState& State = OutStates.AddDefaulted_GetRef();
	State.StateName = StateName;
	State.Animation = Animation;
	State.bLoop = bLoop;
	State.PlayRate = PlayRate;
	State.BlendTime = BlendTime;
	return &State;
}

FGeSimpleAnimTransition* UGeAnimInstanceSimpleBase::AddTransition(
	TArray<FGeSimpleAnimTransition>& OutTransitions, const FName& TargetState, TFunction<bool()> Condition)
{
	if (!Condition)
	{
		return nullptr;
	}

	FGeSimpleAnimTransition& Transition = OutTransitions.AddDefaulted_GetRef();
	Transition.TargetState = TargetState;
	Transition.Condition = MoveTemp(Condition);
	return &Transition;
}

/**********************************************************************/
/*                          Animation Data                            */
/**********************************************************************/

const FGeSimpleAnimState* UGeAnimInstanceSimpleBase::FindState(const FName& StateName) const
{
	for (const FGeSimpleAnimState& State : States)
	{
		if (State.StateName == StateName)
		{
			return &State;
		}
	}

	return nullptr;
}

/**********************************************************************/
/*                          Playback State                            */
/**********************************************************************/

void UGeAnimInstanceSimpleBase::AdvancePlayback(float DeltaSeconds)
{
	if (States.IsEmpty())
	{
		return;
	}

	const FName WantState = RequestedStateName.IsNone() ? CurrentStateName : RequestedStateName;
	const FGeSimpleAnimState* Want = FindState(WantState);

	// 重播当前状态（例如受击再中一发）：从头来，不做过渡
	if (bPendingRestart)
	{
		CurrentTime = 0.f;
		PrevAnimation = nullptr;
		BlendElapsed = 0.f;
	}

	if (Want && WantState != CurrentStateName)
	{
		// 切段：旧段冻结在切走那一刻当过渡源，新段从 0 开始
		PrevAnimation = CurrentAnimation != Want->Animation ? CurrentAnimation : nullptr;
		PrevTime = CurrentTime;
		BlendElapsed = 0.f;
		CurrentBlendDuration = Want->BlendTime;

		CurrentStateName = WantState;
		CurrentAnimation = Want->Animation;
		CurrentTime = 0.f;
		bCurrentLooping = Want->bLoop;
		CurrentPlayRate = Want->PlayRate * RequestedStatePlayRate;
	}
	else if (const FGeSimpleAnimState* Cur = FindState(CurrentStateName))
	{
		// 同段推进：状态自己的倍率 × 每帧的动态倍率（如按移速缩放步频）
		CurrentPlayRate = Cur->PlayRate * RequestedStatePlayRate;
	}

	if (PrevAnimation)
	{
		BlendElapsed += DeltaSeconds;
		if (BlendElapsed >= CurrentBlendDuration)
		{
			PrevAnimation = nullptr;
		}
	}

	// 本帧推进量 = 时间 × 段播放速率 × 序列自带的 RateScale（在动画资产里调 Play Rate 就生效）
	const float AdvanceDelta = CurrentAnimation ? DeltaSeconds * CurrentPlayRate * CurrentAnimation->RateScale : 0.f;

	// 本帧推进区间记下来：代理 Update 里按它把跨过的 AnimNotify 塞进通知队列
	bPendingNotifyValid = false;
	if (CurrentAnimation && AdvanceDelta > 0.f)
	{
		PendingNotifyAnimation = CurrentAnimation;
		PendingNotifyStartTime = CurrentTime;
		PendingNotifyDelta = AdvanceDelta;
		bPendingNotifyLooping = bCurrentLooping;
		bPendingNotifyValid = true;
	}

	if (CurrentAnimation)
	{
		// 不循环的（播一次）走到末尾由 AdvanceTime 夹在最后一帧停住
		FAnimationRuntime::AdvanceTime(bCurrentLooping, AdvanceDelta, CurrentTime, CurrentAnimation->GetPlayLength());
	}
}
