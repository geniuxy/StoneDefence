// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Characters/GeCharacterBase.h"
#include "TDCharacterBase.generated.h"

class UGeAbilitySystemComponent;
class UGeAttributeSetBase;
struct FGameplayAttribute;
struct FGameplayEventData;

/**
 * TD 层 Character 根：敌人从这里派生。
 * 挂好 ASC + 属性集（血量 / 移速 / 赏金），子类只管把初始数值写进属性集，
 * 不要用 GeAbilitySystemComponent::ServerSideInit —— 那条路要配 PA 数据资产，塔防用不上。
 */
UCLASS(Abstract)
class GENIUXYTD_API ATDCharacterBase : public AGeCharacterBase
{
	GENERATED_BODY()

public:
	ATDCharacterBase(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;

	/**********************************************************************/
	/*                             GAS Setup                              */
	/**********************************************************************/
public:
	UGeAbilitySystemComponent* GetAbilitySystemComponent() const { return AbilitySystemComp; }

protected:
	virtual void BindGASChangeDelegates() override;
	virtual void UnBindGASChangeDelegates() override;

	/**
	 * GAS 事件的总入口：所有关心的 gameplay 事件共用一个 tag 过滤器 + 一个句柄，这里按 tag 分派。
	 * 加新事件只需要两步：过滤容器里加 tag、这个函数里补一个分支，不用再加句柄成员。
	 */
	void HandleGameplayEvent(FGameplayTag EventTag, const FGameplayEventData* Payload);

	/** 关心的 gameplay 事件 tag；想额外监听别的状态 tag，也在 Bind 里挂到这个容器（见 .cpp） */
	UPROPERTY(Transient)
	FGameplayTagContainer GameplayEventTagFilter;

	UPROPERTY(VisibleAnywhere, Category = "TD|GAS")
	TObjectPtr<UGeAbilitySystemComponent> AbilitySystemComp;

	/** 作为属主的子对象创建，ASC 的 InitializeComponent 会自动把它登记成 SpawnedAttribute */
	UPROPERTY(VisibleAnywhere, Category = "TD|GAS")
	TObjectPtr<UGeAttributeSetBase> AttributeSet;

private:
	FDelegateHandle GameplayEventHandle;

	/**********************************************************************/
	/*                               Death                                */
	/**********************************************************************/
public:
	bool IsDead() const;

	/** 僵直中：Ge.Stats.Staggered 由 UGE_Stagger 挂上，GE 到期自动摘 */
	bool IsStaggered() const;

protected:
	/** 血量归零时只会调一次；子类在这里结算（掉金币、通知波次、销毁） */
	virtual void OnDeath(AActor* Killer);

private:
	/** Ge.Event.Dead 的处理：事件带着这一发的 GE context，击杀者从里面取 */
	void HandleDeadEvent(const FGameplayEventData* Payload);

	/** 兜底：死亡事件理论上只发一次，但别让重复结算漏过去 */
	bool bDeathHandled = false;

	/**********************************************************************/
	/*                            Data Access                             */
	/**********************************************************************/
public:
	float GetHealth() const;
	float GetMaxHealth() const;
	float GetMoveSpeed() const;
	/** 移速的基础值（减速 GE 之前，属性表里那档）：动画实例用它算移动动作的播放速率 */
	float GetBaseMoveSpeed() const;
	float GetTurnSpeed() const;
	float GetAttackDamage() const;
	float GetAttackInterval() const;

	/** 实际移速：僵直这类临时状态在子类里压成 0；推进组件 / 飞行推进统一问这个，不直接读属性 */
	virtual float GetEffectiveMoveSpeed() const { return GetMoveSpeed(); }

	/** 赏金挂在属性集的 Gold 上：只表示「这只怪值多少钱」，玩家金币仍在 PlayerState */
	float GetBounty() const;
};
