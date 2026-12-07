// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PlayerStates/GePlayerStateBase.h"
#include "TDPlayerStateBase.generated.h"

/** 金币变化广播：HUD 绑这个，不用每帧轮询 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTDGoldChanged, int32, NewGold);

/**
 * TD 的 PlayerState：一局内金币的权威所有者。
 * 金币是普通 int32、不走 GAS 属性集——塔防的玩家不挂 ASC，见 AGENTS.md 的「权威边界」。
 */
UCLASS()
class GENIUXYTD_API ATDPlayerStateBase : public AGePlayerStateBase
{
	GENERATED_BODY()

public:
	ATDPlayerStateBase();

	virtual void BeginPlay() override;

	/**********************************************************************/
	/*                               Gold                                 */
	/**********************************************************************/
public:
	/** 设回起始金币并广播；重开一局时调它，不用重建 PlayerState */
	UFUNCTION(BlueprintCallable, Category = "TD|Economy")
	void ResetGold();

	/** 击杀掉落、开波奖励都走这个；只在最靠近源头那处调一次，别重复加 */
	UFUNCTION(BlueprintCallable, Category = "TD|Economy")
	void AddGold(int32 Amount);

	/** 钱够才扣；返回 false 时一分不动，放置流程先问这个再落塔 */
	UFUNCTION(BlueprintCallable, Category = "TD|Economy")
	bool TrySpendGold(int32 Amount);

	UFUNCTION(BlueprintPure, Category = "TD|Economy")
	bool CanAfford(int32 Amount) const;

	UFUNCTION(BlueprintPure, Category = "TD|Economy")
	int32 GetGold() const { return Gold; }

	UPROPERTY(BlueprintAssignable, Category = "TD|Economy")
	FOnTDGoldChanged OnGoldChanged;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "TD|Economy", meta = (ClampMin = "0"))
	int32 StartingGold = 200;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Economy")
	int32 Gold = 0;

	/** 唯一的写入口：夹到非负，变化了才广播 */
	void SetGold(int32 InGold);
};
