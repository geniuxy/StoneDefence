#include "Characters/Enemies/TDEnemyAnimInstance.h"

#include "Animation/AnimSequenceBase.h"
#include "Characters/Enemies/TDEnemyBase.h"

/**********************************************************************/
/*                          State Definition                          */
/**********************************************************************/

void UTDEnemyAnimInstance::BuildAnimationStates(TArray<FGeSimpleAnimState>& OutStates)
{
	ATDEnemyBase* Enemy = Cast<ATDEnemyBase>(GetOwningActor());
	const FTDEnemyDef* EnemyDef = Enemy ? TDEnemyDefs::Find(Enemy->GetCharacterTag()) : nullptr;
	if (!EnemyDef)
	{
		return;
	}

	// 表里没配资产的状态不建（切换条件里用 HasAnimationState 先判）；攻击 / 受击 / 死亡是播一次，其余循环
	AddState(OutStates, TEXT("Idle"), EnemyDef->IdleAnimation.Get(), true, 1.f, 0.35f);
	AddState(OutStates, TEXT("Move"), EnemyDef->MoveAnimation.Get(), true, 1.f, 0.15f);
	AddState(OutStates, TEXT("Attack"), EnemyDef->AttackAnimation.Get(), false, 1.f, 0.35f);
	AddState(OutStates, TEXT("Hit"), EnemyDef->HitAnimation.Get(), false, 1.f, 0.15f);
	AddState(OutStates, TEXT("Death"), EnemyDef->DeathAnimation.Get(), false, 1.f, 0.15f);
}

void UTDEnemyAnimInstance::BuildAnimationTransitions(TArray<FGeSimpleAnimTransition>& OutTransitions)
{
	// 顺序即优先级：死亡 > 受击 > 攻击 > 移动（仅 Moving）> 待机（到点不打 / 两发之间都落这）
	AddTransition(OutTransitions, TEXT("Death"), [this]()
	{
		return bCachedDead && HasAnimationState(TEXT("Death"));
	});
	AddTransition(OutTransitions, TEXT("Hit"), [this]()
	{
		return bCachedStaggered && HasAnimationState(TEXT("Hit"));
	});
	AddTransition(OutTransitions, TEXT("Attack"), [this]()
	{
		return CachedEnemyState == ETDEnemyState::Attacking && bCachedAttackSwinging &&
			HasAnimationState(TEXT("Attack"));
	});
	AddTransition(OutTransitions, TEXT("Move"), [this]()
	{
		// 必须限定在 Moving：到点后 EnemyState 变成 Attacking / Exploding，但属性集里的移速还是 300
		return CachedEnemyState == ETDEnemyState::Moving && CachedMoveSpeed > KINDA_SMALL_NUMBER &&
			HasAnimationState(TEXT("Move"));
	});
	AddTransition(OutTransitions, TEXT("Idle"), [this]()
	{
		return HasAnimationState(TEXT("Idle"));
	});
}

/**********************************************************************/
/*                            State Inputs                            */
/**********************************************************************/

void UTDEnemyAnimInstance::UpdateStateInputs(float DeltaSeconds)
{
	if (!OwnerEnemy)
	{
		OwnerEnemy = Cast<ATDEnemyBase>(GetOwningActor());
	}
	if (!OwnerEnemy)
	{
		return;
	}

	CachedEnemyState = OwnerEnemy->GetEnemyState();
	CachedMoveSpeed = OwnerEnemy->GetEffectiveMoveSpeed();
	CachedBaseMoveSpeed = OwnerEnemy->GetBaseMoveSpeed();
	bCachedAttackSwinging = OwnerEnemy->IsAttackSwinging();
	bCachedStaggered = OwnerEnemy->IsStaggered();
	// 客户端死亡标签是 GE 复制过来的，可能比状态慢；状态（Dead）是属性复制，两端都先到
	bCachedDead = OwnerEnemy->IsDead() || CachedEnemyState == ETDEnemyState::Dead;

	bStaggerStartedThisFrame = bCachedStaggered && !bWasStaggered;
	bWasStaggered = bCachedStaggered;
}

bool UTDEnemyAnimInstance::ShouldRestartCurrentState() const
{
	// 僵直期间又中一发（GE 刷新了时长）：受击从头再播
	return bStaggerStartedThisFrame && bCachedStaggered && HasAnimationState(TEXT("Hit"));
}

float UTDEnemyAnimInstance::GetStatePlayRate(const FName StateName) const
{
	// 移动段按实际移速 / 基础移速缩放步频：减速塔下脚步跟着慢，不滑步；动画本身要调快慢就调序列的 RateScale
	if (StateName == TEXT("Move") && CachedBaseMoveSpeed > KINDA_SMALL_NUMBER && CachedMoveSpeed > KINDA_SMALL_NUMBER)
	{
		return FMath::Clamp(CachedMoveSpeed / CachedBaseMoveSpeed, 0.1f, 3.f);
	}

	return 1.f;
}
