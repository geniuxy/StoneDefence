// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffectTypes.h"
#include "GeniuxyGASType.h"
#include "Interfaces/GeStateProvider.h"
#include "GeAbilitySystemComponent.generated.h"

class UGameplayEffect;
class UInputAction;
class UInputMappingContext;
class UPA_AbilitySystemGenerics;

UCLASS(ClassGroup=(GAS), meta=(BlueprintSpawnableComponent))
class GENIUXYGAS_API UGeAbilitySystemComponent : public UAbilitySystemComponent, public IGeStateProvider
{
	GENERATED_BODY()

public:
	UGeAbilitySystemComponent();

	void ServerSideInit();

	/** 直接指定 PA：给不走蓝图配置的宿主用（例如塔/敌人在 C++ 构造函数里塞自己那份 PA 的 CDO） */
	void SetAbilitySystemGenerics(UPA_AbilitySystemGenerics* InGenerics);

	/** 属性拉满（Health = MaxHealth、Energy = MaxEnergy）；PA 没配 FullStatsEffect 时用内置的 UGE_FullStats */
	void ApplyFullStatsEffect();
	void ApplyDialogStatsEffect();

	/** 属性回读打屏（同 key 原地刷新）：全 0 说明 PA 或基础属性表没配对 */
	void DebugPrintAttributes(const FString& Label) const;

	void AuthApplyGameplayEffect(TSubclassOf<UGameplayEffect> GameplayEffect, int Level = 1);

	UInputMappingContext* GetInputMappingContext() const;
	const TArray<FGeAbilityInputEntry>& GetGameplayAbilityInputActions() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

private:
	void InitializeBaseAttributes();
	void InitializeBaseGameplayEffects();
	void GiveInitialAbilities();

	void HealthUpdated(const FOnAttributeChangeData& ChangeData);
	void EnergyUpdated(const FOnAttributeChangeData& ChangeData);

	UPROPERTY(EditDefaultsOnly, Category="Gameplay Ability",
		meta = (TitleProperty = "{InputID} | {AbilityClass} | {EditorComment}"))
	TArray<FGeAbilitySpecEntry> Abilities; // 可学习的Abilities（初始0级）

	UPROPERTY(EditDefaultsOnly, Category="Gameplay Ability",
		meta = (TitleProperty = "{InputID} | {AbilityClass} | {EditorComment}"))
	TArray<FGeAbilitySpecEntry> BasicAbilities; // 初始Abilities（初始1级）

	UPROPERTY(EditDefaultsOnly, Category="Gameplay Ability")
	UPA_AbilitySystemGenerics* AbilitySystemGenerics;

public:
	FORCEINLINE const TArray<FGeAbilitySpecEntry>& GetAbilities() const { return Abilities; }

	/**********************************************************************/
	/*                             Targeting                              */
	/**********************************************************************/
private:
	UPROPERTY(Replicated)
	TObjectPtr<AActor> LockTarget;

public:
	FORCEINLINE AActor* GetLockTarget() const { return LockTarget; }
	void SetLockTarget(AActor* NewLockTarget) { LockTarget = NewLockTarget; }

	/**********************************************************************/
	/*                         Ground Locomotion                          */
	/**********************************************************************/
public:
	UFUNCTION(BlueprintPure, Category = "GAS|Ground Locomotion")
	virtual bool IsGroundWalking() const override { return bGroundWalking; }

	UFUNCTION(BlueprintPure, Category = "GAS|Ground Locomotion")
	virtual bool IsGroundSprinting() const override { return bGroundSprinting; }

private:
	bool bGroundWalking = false;
	bool bGroundSprinting = false;

	FDelegateHandle GroundWalkingTagHandle;
	FDelegateHandle GroundSprintingTagHandle;

	void HandleGroundWalkingTagChanged(const FGameplayTag Tag, int32 NewCount);
	void HandleGroundSprintingTagChanged(const FGameplayTag Tag, int32 NewCount);

	/**********************************************************************/
	/*                               Combat                               */
	/**********************************************************************/
public:
	UFUNCTION(BlueprintPure, Category = "GAS|Combat")
	virtual bool IsInCombat() const override { return bInCombat; }

private:
	bool bInCombat = false;

	FDelegateHandle InCombatTagHandle;

	void HandleInCombatTagChanged(const FGameplayTag Tag, int32 NewCount);

	/**********************************************************************/
	/*                                Swim                                */
	/**********************************************************************/
	/**
	 * 游泳状态的统一收尾：Ge.Stats.Swimming 计数归零（出水）时，
	 * 取消整组游泳能力（AbilityTags::Ge_Ability_Group_Swim）
	 */
private:
	FDelegateHandle SwimmingTagHandle;

	void HandleSwimmingTagChanged(const FGameplayTag Tag, int32 NewCount);

	/**********************************************************************/
	/*                               Climb                                */
	/**********************************************************************/
private:
	FDelegateHandle ClimbingTagHandle;

	void HandleClimbingTagChanged(const FGameplayTag Tag, int32 NewCount);

	/**********************************************************************/
	/*                          Cached Animation                          */
	/**********************************************************************/
private:
	UPROPERTY()
	TMap<FGameplayTag, TSoftObjectPtr<UAnimMontage>> MontageMap;

	bool bMontagesLoaded = false;

public:
	void UpdateMontageMap(FGameplayTag InTag, const TSoftObjectPtr<UAnimMontage>& InMontage);
	void PreLoadMontages();
	void OnMontagesLoaded();

	FORCEINLINE const TMap<FGameplayTag, TSoftObjectPtr<UAnimMontage>>& GetMontageMap() const { return MontageMap; }
	FORCEINLINE bool AreMontagesLoaded() const { return bMontagesLoaded; }
};
