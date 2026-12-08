// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Characters/GeCharacterBase.h"
#include "TDCharacterBase.generated.h"

class UGeAbilitySystemComponent;
class UGeAttributeSetBase;
struct FGameplayAttribute;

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
	/** 子类在这里写初始数值；调用时 ActorInfo 已就绪，属性集一定能取到 */
	virtual void InitializeAttributes();

	/** SetNumericAttributeBase 的薄包装，属性集没就绪时是空操作 */
	void SetBaseAttribute(const FGameplayAttribute& Attribute, float Value);

	UPROPERTY(VisibleAnywhere, Category = "TD|GAS")
	TObjectPtr<UGeAbilitySystemComponent> AbilitySystemComp;

	/** 作为属主的子对象创建，ASC 的 InitializeComponent 会自动把它登记成 SpawnedAttribute */
	UPROPERTY(VisibleAnywhere, Category = "TD|GAS")
	TObjectPtr<UGeAttributeSetBase> AttributeSet;

	/**********************************************************************/
	/*                               Damage                               */
	/**********************************************************************/
public:
	/**
	 * 唯一伤害入口：塔、投射物、调试键都走这里，内部套 UGE_Damage 改属性集。
	 * 返回 true = 这一下把目标打死了；以后换算法只改这个函数体。
	 */
	bool ApplyTDamage(float Amount, AActor* DamageCauser);

	FORCEINLINE bool IsDead() const { return bDead; }

protected:
	/** 血量归零时只会调一次；子类在这里结算（掉金币、通知波次、销毁） */
	virtual void OnDeath(AActor* DamageCauser);

private:
	/** 判血调死；ApplyTDamage 内部已经调过，外部不用再调 */
	void CheckDeath(AActor* DamageCauser);

	bool bDead = false;

	/**********************************************************************/
	/*                            Data Access                             */
	/**********************************************************************/
public:
	float GetHealth() const;
	float GetMaxHealth() const;
	float GetMoveSpeed() const;

	/** 赏金挂在属性集的 Gold 上：只表示「这只怪值多少钱」，玩家金币仍在 PlayerState */
	float GetBounty() const;
};
