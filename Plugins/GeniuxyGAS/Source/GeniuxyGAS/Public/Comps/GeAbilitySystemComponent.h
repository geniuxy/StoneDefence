// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffectTypes.h"
#include "GeniuxyGASType.h"
#include "Interfaces/GeStateProvider.h"
#include "GeAbilitySystemComponent.generated.h"

class UDataTable;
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

	/**
	 * 身份 tag 换了（例如塔升级换级）之后按新身份重读基础属性表：只写基础值，不填当前血量。
	 * 返回有没有找到属性行（找不到时属性保持原值）；只在服务器有效，客户端靠属性复制。
	 */
	bool ReinitializeBaseAttributes();

	/** 直接指定 PA：给不走蓝图配置的宿主用（例如塔/敌人在 C++ 构造函数里塞自己那份 PA 的 CDO） */
	void SetAbilitySystemGenerics(UPA_AbilitySystemGenerics* InGenerics);

	/** 追加一条初始能力：C++ 塔 / 敌人类在构造函数里用它指定自己的攻击能力，不用建蓝图 */
	void AddBasicAbility(
		TSubclassOf<UGameplayAbility> AbilityClass, int32 Level = 1, EAbilityInputID InInputID = EAbilityInputID::None
	);

	/**
	 * 运行时授予一条能力：和初始能力走同一条路（授予前先按 DT_AbilityDefs 刷一次触发事件）。
	 * 给「换身份后能力也换」的宿主用（例如塔升级换级），只在服务器有效；返回句柄，失败返回空句柄。
	 */
	FGameplayAbilitySpecHandle GrantAbilityByClass(
		TSubclassOf<UGameplayAbility> AbilityClass, int32 Level = 1, EAbilityInputID InInputID = EAbilityInputID::None
	);

	void ApplyFullStatsEffect();
	void ApplyDialogStatsEffect();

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

	/**
	 * 授予前把能力 CDO 按 `DT_AbilityDefs` 刷一遍：CDO 是模块加载时建的，那时表还没加载，
	 * 触发事件会漏接。引擎只在 `GiveAbility` 里按 `AbilityTriggers` 建「事件 → 能力」映射，授予后就补不了。
	 */
	void SyncAbilityTriggersBeforeGrant(const UClass* AbilityClass);

	/** 找自己那一行：行键只有身份 tag（`IGeActorIdentity` 报上来的那个），没设 tag 就是找不到 */
	const FBaseStats* FindBaseStatRow(const UDataTable* Table, const FGameplayTag& InActorTag) const;

	/** 宿主当前的身份 tag（`IGeActorIdentity` 报上来的那个） */
	FGameplayTag ResolveIdentityTag() const;

	/** 把某个身份 tag 的属性行写进属性集的基础值；找不到行返回 false（不动属性） */
	bool ApplyBaseStatRow(const FGameplayTag& IdentityTag);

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

	/**********************************************************************/
	/*                            Presentation                            */
	/**********************************************************************/
public:
	/**
	 * 多端同步的表现：服务器调一次，本地先播、再广播给所有看得到这个 ASC 的客户端。
	 * 塔 / 敌人都不带连接，走 `ExecuteGameplayCue` 的 owner-only 广播发不到别人那里。
	 * Normal 是表现朝向（enemy 身后 / 子弹飞行方向之类），零向量 = 不转。
	 */
	UFUNCTION(NetMulticast, Unreliable)
	void NetMulticast_PlayLocalCue(FGameplayTag CueTag, FVector Location, float Magnitude, FVector Normal);
};
