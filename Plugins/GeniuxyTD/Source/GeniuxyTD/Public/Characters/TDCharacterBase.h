// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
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
	virtual void BindGASChangeDelegates() override;
	virtual void UnBindGASChangeDelegates() override;
	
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
	bool ReceiveDamage(AActor* DamageCauser);

	bool IsDead() const;

protected:
	virtual void OnDeath();
	
	void DeathTagUpdated(FGameplayTag Tag, int NewCount);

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
