// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "AttributeSet.h"
#include "GeGameplayAbilityBase.generated.h"

class UGeAbilitySystemComponent;
class UGeAttributeSetBase;
struct FGeAbilityDef;

/**
 * 能力公共根：统一激活流程 + 冷却 / 消耗的数值与标签收口。
 *
 * 冷却 / 消耗的「数值和标签」都来自 GA 配置表（`FGeAbilityDef`，表由 GeniuxyGAS 模块登记，ID = `AbilityDefs`），
 * 所以**一个 CooldownGE 类就能服务所有能力**，不用一个能力建一个 GE。GE 资产上不挂冷却标签，
 * 标签是在 ApplyCooldown 时按数据打到 spec 上的（动态授予）。
 */
UCLASS()
class GENIUXYGAS_API UGeGameplayAbilityBase : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UGeGameplayAbilityBase();

	/** 能力身份（配置表行键）；ASC 授予时会用它按表重挂触发事件 */
	FORCEINLINE FGameplayTag GetAbilityDefTag() const { return AbilityDefTag; }

	/**
	 * 把 `TriggerEventTag` 接成事件触发。两个时机都要：
	 * - PostInitProperties：C++ 子类构造函数里设的属性，此时已就位；
	 * - PostLoad：蓝图资产里覆盖的属性是反序列化时才应用的，只能在这里补。
	 * 不能放构造函数：基类构造早于派生类构造，读到的还是旧值。
	 */
	virtual void PostInitProperties() override;
	virtual void PostLoad() override;

	/**********************************************************************/
	/*                          Activation Flow                           */
	/**********************************************************************/
protected:
	/**
	 * 重设「事件触发」：先摘掉已有的 GameplayEvent 触发再加一条，保证最终只有一条。
	 * 构造函数里调（子类覆盖父类的事件时靠这个）；必须在 CDO 构造期间完成 ——
	 * 引擎的 GiveAbility 是按能力类 CDO 的 AbilityTriggers 建「事件 → 能力」映射的。
	 */
	void SetEventTrigger(FGameplayTag EventTag);

	/**
	 * 统一激活流程，**子类不要再覆盖这个函数**（已加 final）：
	 *   1) 派发蓝图事件 K2_ActivateAbility / K2_ActivateAbilityFromEvent
	 *   2) PrepareActivation()：子类的前置准备
	 *   3) PreLoadMontage()：失败 → 结束能力，**并且不再往下走**
	 *   4) OnActivateAbility()：子类真正的激活逻辑
	 *
	 * 因为失败分支在这里就 return 了，子类里不需要再写 `if (!IsActive()) return;` 这种判活代码。
	 */
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData
	) override final;

	/**
	 * 前置准备：在 PreLoadMontage() 之前执行。
	 *
	 * 给「蒙太奇依赖前面算出来的状态」的能力用（例如闪避要先算方向，蒙太奇是按方向取的）。
	 * 返回 false 表示这次不激活，基类会结束能力。
	 */
	virtual bool PrepareActivation()
	{
		return true;
	}

	virtual bool PreLoadMontage() { return true; }

	/**
	 * 子类真正的激活逻辑：只有 PrepareActivation() 和 PreLoadMontage() 都成功才会被调到，
	 * 所以进来时能力一定是激活状态。
	 */
	virtual void OnActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData)
	{
	}

	/**********************************************************************/
	/*                              Data Access                           */
	/**********************************************************************/
protected:
	UGeAbilitySystemComponent* GetOwnerASC();

	/** 属主的属性集（塔和敌人都挂在 ASC 上）；没初始化好返回 nullptr */
	const UGeAttributeSetBase* GetOwnerAttributeSet() const;

	/** 本能力在 GA 配置表里的行；没配表 / 表里没这行返回 nullptr */
	const FGeAbilityDef* FindAbilityDef() const;

protected:
	/**
	 * 能力身份 = GA 配置表的行键（`FGeAbilityDef::AbilityTag`）。子类构造函数里指定一个，
	 * 查表、打 AbilityTags、写触发事件全靠它，不要从 AbilityTags 里反推（子类会继承父类的 tag，会串）。
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Ge|Data", meta = (Categories = "Ge.Ability"))
	FGameplayTag AbilityDefTag;

	UPROPERTY(EditDefaultsOnly, Category = "Ge|Data", meta = (Categories = "Ge.Event"))
	FGameplayTag TriggerEventTag;

private:
	/** 按 `TriggerEventTag` 重建事件触发；属性没填就保持原样（构造函数里手写的触发不被清掉） */
	void RefreshEventTriggerFromProperty();

	UPROPERTY()
	UGeAbilitySystemComponent* OwnerASC;

	/**********************************************************************/
	/*                              Animation                             */
	/**********************************************************************/
protected:
	TSoftObjectPtr<UAnimMontage> GetMontageByTag(FGameplayTag InTag);

	/**
	 * 按 Tag 从角色的蒙太奇表里取一个**确保已加载**的蒙太奇。
	 *
	 * 不要用 ASC 的 AreMontagesLoaded() 当保险
	 * 这里统一走 Get() -> 拿不到再 LoadSynchronous()。
	 *
	 * @return Tag 无效 / 表里没有 / 加载失败都返回 nullptr
	 */
	UAnimMontage* LoadMontageByTag(FGameplayTag InTag);

	/**********************************************************************/
	/*                          Cooldown & Cost                           */
	/**********************************************************************/
	/**
	 * 引擎默认的 ApplyCooldown / ApplyCost 走 ApplyGameplayEffectToOwner，塞不进 SetByCaller，
	 * 而且标签只能来自 GE 资产 —— 想让「一个 GE 类服务所有能力」就必须自己造 spec，所以这组全重写。
	 *
	 * 数据来源：GA 配置表（`FGeAbilityDef`）> 属主属性（AttackInterval）> 类上的兜底值。
	 */
protected:
	/** 冷却标签：表里配的 > GE 资产授予的 > 兜底 `Ge.Cooldown`；返回本能力的缓存容器 */
	virtual const FGameplayTagContainer* GetCooldownTags() const override;

	/** 本次冷却几秒：表里的 CooldownTime 优先，其次属主 AttackInterval；都没有就返回 0（ApplyCooldown 会夹下限并报警） */
	virtual float GetCooldownSeconds() const;

	/** 本次消耗多少：表里的 CostValue（按等级）；没配 = 0 = 不消耗 */
	virtual float GetCostValue() const;

	virtual bool CheckCooldown(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		FGameplayTagContainer* OptionalRelevantTags = nullptr
	) const override;

	virtual void ApplyCooldown(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo
	) const override;

	virtual bool CheckCost(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		FGameplayTagContainer* OptionalRelevantTags = nullptr
	) const override;

	virtual void ApplyCost(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo
	) const override;

	/** 消耗扣哪个属性：由 CostGE 的 Additive 修饰器决定（表里只给数值，避免两边各配一份） */
	FGameplayAttribute GetCostAttributeFromClass() const;

	/** GetCooldownTags() 要返回指针，这里存一份；每次调用重建（就几个 tag，不提前优化） */
	mutable FGameplayTagContainer CachedCooldownTags;
};
