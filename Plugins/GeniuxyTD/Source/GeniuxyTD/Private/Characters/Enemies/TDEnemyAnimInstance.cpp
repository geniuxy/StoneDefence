#include "Characters/Enemies/TDEnemyAnimInstance.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimNotifyQueue.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AttributesRuntime.h"
#include "AnimationRuntime.h"
#include "Characters/Enemies/TDEnemyBase.h"
#include "Utils/GeDebugHelper.h"

namespace
{
	/**
	 * additive 序列求出来的是相对基准的偏移量（旋转≈单位、位移≈0），当全身动画播会把整只怪塌掉；
	 * 代码只认非 additive 的，遇到就打警告当没配（资产里把 Additive Anim Type 改成 No Additive 即可）。
	 */
	UAnimSequenceBase* RejectAdditive(UAnimSequenceBase* Animation)
	{
		if (!Animation || !Animation->IsValidAdditive())
		{
			return Animation;
		}

		Debug::Print(FString::Printf(TEXT("[EnemyAnim] %s 是 additive 动画，请把它的 Additive Anim Type 改成 No Additive"),
		                             *Animation->GetName()), TEXT("TD.EnemyAnim.Additive"), 5.f, FColor::Orange);
		return nullptr;
	}
}

/**********************************************************************/
/*                          Evaluation Proxy                          */
/**********************************************************************/

struct FTDEnemyAnimInstanceProxy : public FAnimInstanceProxy
{
	explicit FTDEnemyAnimInstanceProxy(UAnimInstance* InInstance)
		: FAnimInstanceProxy(InInstance)
	{
	}

	/** 没有动画蓝图图节点，这里就是唯一的 pose 来源：当前序列 + 过渡混合 */
	virtual bool Evaluate(FPoseContext& Output) override;

	/** 没有资产播放器节点引擎不会自己收通知：这里按本帧跨过的时间区间把 AnimNotify 塞进通知队列 */
	virtual void Update(float DeltaSeconds) override;
};

void FTDEnemyAnimInstanceProxy::Update(float DeltaSeconds)
{
	// 动画工作线程：UpdateAnimation 里 NativeThreadSafeUpdateAnimation 先跑完（AdvancePlayback 推进了 CurrentTime），
	// 紧接着才调到这里 —— 所以拿到的是本帧最新推进完的那一段状态
	FAnimInstanceProxy::Update(DeltaSeconds);

	const UTDEnemyAnimInstance* Instance = Cast<UTDEnemyAnimInstance>(GetAnimInstanceObject());
	if (!Instance || !Instance->bPendingNotifyValid || !Instance->PendingNotifyAnimation)
	{
		return;
	}

	// 本类是自己算 pose 的（Evaluate 直接取序列），没有序列播放器节点，引擎的 Sync 不会帮我们收 Notify；
	// 这里补这一步：按本帧从 StartTime 往前走了 Delta 的时间区间，把序列里跨过的那几个 Notify 取出来
	// （TickRecord.bLooping 告诉它循环动画要绕回开头，否则末尾那一段会漏），塞进本代理的 NotifyQueue。
	FAnimTickRecord TickRecord;
	TickRecord.bLooping = Instance->bPendingNotifyLooping;
	FAnimNotifyContext NotifyContext(TickRecord);
	Instance->PendingNotifyAnimation->GetAnimNotifies(
		Instance->PendingNotifyStartTime, Instance->PendingNotifyDelta, NotifyContext);

	if (NotifyContext.ActiveNotifies.Num() > 0)
	{
		// 只是入队：回到游戏线程后引擎会搬进 UAnimInstance::NotifyQueue 并在 DispatchQueuedAnimEvents 里
		// 逐个触发 UAnimNotify::Notify（攻击动画上的 AN_AttackBase 就是这么打到服务器扣血的）
		AddAnimNotifies(NotifyContext.ActiveNotifies, 1.f);
	}
}

bool FTDEnemyAnimInstanceProxy::Evaluate(FPoseContext& Output)
{
	const UTDEnemyAnimInstance* Instance = Cast<UTDEnemyAnimInstance>(GetAnimInstanceObject());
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
		// 非过渡阶段
		Instance->CurrentAnimation->GetAnimationPose(OutputData, ExtractContext);
		return true;
	}

	// 过渡阶段
	FCompactPose CurrentPose;
	CurrentPose.SetBoneContainer(&Output.Pose.GetBoneContainer());
	FBlendedCurve CurrentCurve;
	CurrentCurve.InitFrom(Output.Curve);
	UE::Anim::FStackAttributeContainer CurrentAttributes;
	FAnimationPoseData CurrentData(CurrentPose, CurrentCurve, CurrentAttributes);
	Instance->CurrentAnimation->GetAnimationPose(CurrentData, ExtractContext);

	FCompactPose PrevPose;
	PrevPose.SetBoneContainer(&Output.Pose.GetBoneContainer());
	FBlendedCurve PrevCurve;
	PrevCurve.InitFrom(Output.Curve);
	UE::Anim::FStackAttributeContainer PrevAttributes;
	FAnimationPoseData PrevData(PrevPose, PrevCurve, PrevAttributes);
	Instance->PrevAnimation->GetAnimationPose(PrevData,
		FAnimExtractContext(static_cast<double>(Instance->PrevTime), false, FDeltaTimeRecord(), false));

	const float BlendAlpha = FMath::Clamp(Instance->BlendElapsed / Instance->CurrentBlendDuration, 0.f, 1.f);
	FAnimationRuntime::BlendTwoPosesTogether(CurrentData, PrevData, BlendAlpha, OutputData);
	return true;
}

/**********************************************************************/
/*                             Lifecycle                              */
/**********************************************************************/

void UTDEnemyAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	OwnerEnemy = Cast<ATDEnemyBase>(TryGetPawnOwner());
}

void UTDEnemyAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!OwnerEnemy)
	{
		OwnerEnemy = Cast<ATDEnemyBase>(TryGetPawnOwner());
	}
	if (!OwnerEnemy)
	{
		return;
	}

	if (!bAnimationAssetsLoaded)
	{
		LoadAnimationAssets();
	}

	// 游戏线程写快照，动画线程只读这几个
	CachedMoveSpeed = OwnerEnemy->GetEffectiveMoveSpeed();
	CachedBaseMoveSpeed = OwnerEnemy->GetBaseMoveSpeed();
	CachedEnemyState = OwnerEnemy->GetEnemyState();
	bCachedAttackSwinging = OwnerEnemy->IsAttackSwinging();
	bCachedStaggered = OwnerEnemy->IsStaggered();
	// 客户端死亡标签是 GE 复制过来的，可能比状态慢；状态（Dead）是属性复制，两端都先到
	bCachedDead = OwnerEnemy->IsDead() || CachedEnemyState == ETDEnemyState::Dead;
}

void UTDEnemyAnimInstance::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);

	AdvancePlayback(DeltaSeconds);
}

FAnimInstanceProxy* UTDEnemyAnimInstance::CreateAnimInstanceProxy()
{
	return new FTDEnemyAnimInstanceProxy(this);
}

/**********************************************************************/
/*                          Animation Setup                           */
/**********************************************************************/

void UTDEnemyAnimInstance::LoadAnimationAssets()
{
	bAnimationAssetsLoaded = true;

	const FTDEnemyDef* EnemyDef = OwnerEnemy ? TDEnemyDefs::Find(OwnerEnemy->GetCharacterTag()) : nullptr;
	if (!EnemyDef)
	{
		return;
	}

	// 资产由属主敌人在 BeginPlay 里异步拉齐、回调里才挂本类，这里只认内存里的（Get 不读盘）
	IdleAnimation = RejectAdditive(EnemyDef->IdleAnimation.Get());
	MoveAnimation = RejectAdditive(EnemyDef->MoveAnimation.Get());
	AttackAnimation = RejectAdditive(EnemyDef->AttackAnimation.Get());
	HitAnimation = RejectAdditive(EnemyDef->HitAnimation.Get());
	DeathAnimation = RejectAdditive(EnemyDef->DeathAnimation.Get());
}

/**********************************************************************/
/*                          Playback State                            */
/**********************************************************************/

void UTDEnemyAnimInstance::AdvancePlayback(float DeltaSeconds)
{
	// 优先级：死亡 > 受击 > 攻击状态 > 移动 > 待机
	const bool bStaggerStarted = bCachedStaggered && !bWasStaggered;
	bWasStaggered = bCachedStaggered;

	if (bCachedDead && !DeathAnimation)
	{
		// 没配死亡动画：停在当前帧，别继续做待机 / 攻击
		CurrentPlayRate = 0.f;
		bCurrentLooping = false;
		return;
	}

	ETDEnemyAnimPhase WantPhase = CurrentPhase;
	UAnimSequenceBase* WantAnimation = CurrentAnimation;
	float WantPlayRate = 1.f;
	bool bWantLooping = true;
	bool bRestart = false;

	if (bCachedDead)
	{
		WantPhase = ETDEnemyAnimPhase::Death;
		WantAnimation = DeathAnimation;
		bWantLooping = false;
	}
	else if (bCachedStaggered && HitAnimation)
	{
		WantPhase = ETDEnemyAnimPhase::Hit;
		WantAnimation = HitAnimation;
		bWantLooping = false;
		// 僵直期间又中一发：GE 刷新了时长，受击从头再播
		bRestart = bStaggerStarted;
	}
	else if (CachedEnemyState == ETDEnemyState::Attacking)
	{
		if (bCachedAttackSwinging && AttackAnimation)
		{
			// 服务器判定「正在攻击」：进攻击段播一次（服务器清掉攻击状态就回待机）
			WantPhase = ETDEnemyAnimPhase::Attack;
			WantAnimation = AttackAnimation;
			bWantLooping = false;
		}
		else
		{
			// 没在攻击（两发之间，或没配攻击动画）：播待机
			WantPhase = ETDEnemyAnimPhase::Idle;
			WantAnimation = IdleAnimation ? IdleAnimation.Get() : MoveAnimation.Get();
			WantPlayRate = IdleAnimation ? 1.f : 0.f;
		}
	}
	else if (CachedMoveSpeed > KINDA_SMALL_NUMBER && MoveAnimation)
	{
		WantPhase = ETDEnemyAnimPhase::Move;
		WantAnimation = MoveAnimation;
		// 实际移速 / 基础移速（属性表的 BaseMoveSpeed）：减速时步频跟着慢，不滑步；动画本身要调快慢就调序列的 RateScale
		WantPlayRate = (CachedBaseMoveSpeed > KINDA_SMALL_NUMBER && CachedMoveSpeed > KINDA_SMALL_NUMBER)
			? FMath::Clamp(CachedMoveSpeed / CachedBaseMoveSpeed, 0.1f, 3.f)
			: 1.f;
	}
	else
	{
		WantPhase = ETDEnemyAnimPhase::Idle;
		WantAnimation = IdleAnimation ? IdleAnimation.Get() : MoveAnimation.Get();
		WantPlayRate = IdleAnimation ? 1.f : 0.f;
	}

	const bool bSwitch = bRestart || WantPhase != CurrentPhase || WantAnimation != CurrentAnimation;
	if (bSwitch)
	{
		// 旧段冻结在切走那一帧当过渡源，新段从 0 开始；攻击 ↔ 待机之间过渡放长一点
		PrevAnimation = CurrentAnimation != WantAnimation ? CurrentAnimation : nullptr;
		PrevTime = CurrentTime;
		BlendElapsed = 0.f;
		CurrentBlendDuration = (WantPhase == ETDEnemyAnimPhase::Attack || CurrentPhase == ETDEnemyAnimPhase::Attack)
			? AttackBlendDuration : BlendDuration;

		CurrentPhase = WantPhase;
		CurrentAnimation = WantAnimation;
		CurrentTime = 0.f;
	}

	CurrentPlayRate = WantPlayRate;
	bCurrentLooping = bWantLooping;

	if (PrevAnimation)
	{
		BlendElapsed += DeltaSeconds;
		if (BlendElapsed >= CurrentBlendDuration)
		{
			PrevAnimation = nullptr;
		}
	}

	// 本帧推进量 = 时间 × 段播放速率 × 序列自带的 RateScale（在动画资产里调 Play Rate 就生效）
	const float AdvanceDelta = CurrentAnimation
		? DeltaSeconds * CurrentPlayRate * CurrentAnimation->RateScale
		: 0.f;

	// 本帧推进区间记下来：代理 Update 里按它把跨过的 AnimNotify 塞进通知队列（攻击扣血靠它）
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
		// 不循环的（受击 / 死亡 / 攻击）走到末尾由 AdvanceTime 夹在最后一帧停住
		FAnimationRuntime::AdvanceTime(bCurrentLooping, AdvanceDelta, CurrentTime, CurrentAnimation->GetPlayLength());
	}
}
