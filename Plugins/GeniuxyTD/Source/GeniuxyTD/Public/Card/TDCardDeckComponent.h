// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "TDCardDeckComponent.generated.h"

class ATDPlayerStateBase;

/** 卡牌状态变化广播（起冷却 / 冷却结束）：HUD 绑这个，不用轮询 */
DECLARE_MULTICAST_DELEGATE(FOnTDCardDeckChanged);

/** 一张卡的复制状态：只在起冷却 / 冷却结束时改，不每帧复制 */
USTRUCT()
struct FTDCardCooldown
{
	GENERATED_BODY()

	UPROPERTY()
	FGameplayTag CardTag;

	/** 起冷却那一刻的剩余秒数（客户端从这里本地倒数）；清 0 = 冷却结束 */
	UPROPERTY()
	float Remaining = 0.f;

	/** 每用一次 +1：客户端靠它分辨「新的一次冷却」，别的卡更新顺带复制过来的旧值不重算 */
	UPROPERTY()
	int32 UseSerial = 0;
};

/**
 * 手牌 / 费用 / 冷却：挂在 PlayerController 上，建造入口从这里出。
 * 手牌固定（不做抽卡池 / 弃牌堆），费用读塔表的 BaseGold，冷却服务器权威、复制给客户端。
 */
UCLASS(ClassGroup = (TD), meta = (BlueprintSpawnableComponent))
class GENIUXYTD_API UTDCardDeckComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTDCardDeckComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/**********************************************************************/
	/*                            Hand & Query                            */
	/**********************************************************************/
public:
	/** 手牌：每项是一张卡的 tag（`DT_Card` 行键），顺序对应数字键 1/2/3 */
	const TArray<FGameplayTag>& GetHand() const { return HandCards; }

	/** 这张卡造哪种塔（卡表没这行返回空 tag） */
	FGameplayTag GetTowerTag(const FGameplayTag& CardTag) const;

	/** 造价：读 `DT_TowerBaseStats` 的 BaseGold（客户端也能读，不依赖 ASC 复制） */
	int32 GetCost(const FGameplayTag& CardTag) const;

	/** 卡表有行且冷却结束；不能就填 OutReason。只看卡本身，不看钱 */
	bool IsCardReady(const FGameplayTag& CardTag, FString* OutReason = nullptr) const;

	/** 能不能用第 HandIndex 张卡：在 IsCardReady 之上再判金币够不够 */
	bool CanUseCard(int32 HandIndex, FString* OutReason = nullptr) const;

	/** 按卡牌 tag 判能不能用：先确认卡在手牌里，其余同 CanUseCard（服务器校验 / HUD 用） */
	bool CanUseCardByTag(const FGameplayTag& CardTag, FString* OutReason = nullptr) const;

	/** 冷却还剩几秒，0 = 可用（两端各自本地倒数） */
	float GetCooldownRemaining(const FGameplayTag& CardTag) const;

	/** 卡牌状态变化（起冷却 / 冷却结束）：HUD 用 AddUObject 绑，不用 Dynamic */
	FOnTDCardDeckChanged OnDeckChanged;

	/**********************************************************************/
	/*                              Use Card                              */
	/**********************************************************************/
public:
	/** 选第 HandIndex 张卡：先本地预判（不行就红字说原因），通过就让控制器进放置模式 */
	void RequestUseCard(int32 HandIndex);

	/** 服务器侧进冷却：落塔成功后由控制器调，钱由放置流程扣，这里别再扣 */
	void BeginCooldownOnServer(const FGameplayTag& CardTag);

	/**********************************************************************/
	/*                              Cooldown                              */
	/**********************************************************************/
public:
	/** 重开一局：清掉所有卡的冷却（服务器调，客户端靠复制清掉本地倒数） */
	void ResetCooldownsOnServer();

private:
	float GetCardCooldownSeconds(const FGameplayTag& CardTag) const;

	FTDCardCooldown* FindCooldown(const FGameplayTag& CardTag);

	/** 服务器清掉复制项（Remaining = 0）→ 客户端跟着清 */
	void ClearReplicatedCooldown(const FGameplayTag& CardTag);

	void StartCooldown(const FGameplayTag& CardTag);

	UFUNCTION()
	void OnRep_Cooldowns();

	/**********************************************************************/
	/*                         Dependency Lookup                          */
	/**********************************************************************/
private:
	ATDPlayerStateBase* GetTDPlayerState() const;

	/**********************************************************************/
	/*                               Config                               */
	/**********************************************************************/
protected:
	/** 手牌：默认三座塔各一张（顺序 = 数字键 1/2/3），蓝图可改 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Card", meta = (Categories = "TD.Card"))
	TArray<FGameplayTag> HandCards;

	/**********************************************************************/
	/*                           Runtime State                            */
	/**********************************************************************/
private:
	/** 复制给客户端的冷却状态：只在起冷却 / 结束时改，不是每帧复制 */
	UPROPERTY(ReplicatedUsing = OnRep_Cooldowns, Transient)
	TArray<FTDCardCooldown> Cooldowns;

	/** 本端倒计时用的状态（不复制）：进冷却时 / 收到 OnRep 时写，到点由 Tick 清 */
	struct FLocalCooldown
	{
		float EndTime = 0.f;
		int32 UseSerial = 0;
	};

	TMap<FGameplayTag, FLocalCooldown> LocalCooldowns;
};
