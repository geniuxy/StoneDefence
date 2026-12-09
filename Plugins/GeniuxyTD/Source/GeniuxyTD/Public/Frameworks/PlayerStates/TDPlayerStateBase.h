// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PlayerStates/GePlayerStateBase.h"
#include "TDPlayerStateBase.generated.h"

/** 金币变化广播：HUD 绑这个，不用每帧轮询 */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnTDGoldChanged, int32 /* NewGold */);

/** 基地血变化广播：HUD / 失败判定绑这个 */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnTDBaseHealthChanged, int32 /* NewBaseHealth */);

/**
 * TD 的 PlayerState：一局内金币与基地血的权威所有者。
 * 两者都是普通 int32、不走 GAS 属性集——塔防的玩家不挂 ASC，见 AGENTS.md 的「权威边界」。
 *
 * 联机：值只有**服务器**能改（客户端调公开接口会自动转成 Server RPC），
 *      改完靠属性复制回各客户端，客户端用 OnRep 广播给 HUD。
 *      注意 GameMode 只在服务器存在，所以判负一定发生在服务器。
 */
UCLASS()
class GENIUXYTD_API ATDPlayerStateBase : public AGePlayerStateBase
{
	GENERATED_BODY()

public:
	ATDPlayerStateBase();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/**********************************************************************/
	/*                                Gold                                */
	/**********************************************************************/
public:
	/** 设回起始金币并广播；重开一局时调它，不用重建 PlayerState。只在服务器有效 */
	UFUNCTION(BlueprintCallable, Category = "TD|Economy")
	void ResetGold();

	/** 击杀掉落、开波奖励都走这个；客户端调会转 Server RPC，服务器才是真的加 */
	UFUNCTION(BlueprintCallable, Category = "TD|Economy")
	void AddGold(int32 Amount);

	/**
	 * 钱够才扣；返回 false 时一分不动，放置流程先问这个再落塔。
	 * **只在服务器有效**：客户端拿到 false（联机放置要走 Server RPC，见计划表 12.10 的联机要求）。
	 */
	UFUNCTION(BlueprintCallable, Category = "TD|Economy")
	bool TrySpendGold(int32 Amount);

	UFUNCTION(BlueprintPure, Category = "TD|Economy")
	bool CanAfford(int32 Amount) const;

	UFUNCTION(BlueprintPure, Category = "TD|Economy")
	int32 GetGold() const { return Gold; }

	/** 只在 C++ 里绑（AddUObject）；要给蓝图绑再换回 Dynamic + UFUNCTION */
	FOnTDGoldChanged OnGoldChanged;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "TD|Economy", meta = (ClampMin = "0"))
	int32 StartingGold = 200;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Gold, Category = "TD|Economy")
	int32 Gold = 0;

	/** 唯一的写入口：夹到非负，变化了才广播。只在服务器调 */
	void SetGold(int32 InGold);

	UFUNCTION()
	void OnRep_Gold();

	UFUNCTION(Server, Reliable)
	void ServerAddGold(int32 Amount);

	/**********************************************************************/
	/*                            Base Health                             */
	/**********************************************************************/
public:
	/** 设回满血并广播；重开一局时和 ResetGold 一起调。只在服务器有效 */
	UFUNCTION(BlueprintCallable, Category = "TD|Base")
	void ResetBaseHealth();

	/** 敌人走到终点、调试键都调这个；客户端调会转 Server RPC，判负在服务器完成 */
	UFUNCTION(BlueprintCallable, Category = "TD|Base")
	void ApplyBaseDamage(int32 Amount);

	UFUNCTION(BlueprintPure, Category = "TD|Base")
	int32 GetBaseHealth() const { return BaseHealth; }

	UFUNCTION(BlueprintPure, Category = "TD|Base")
	int32 GetMaxBaseHealth() const { return MaxBaseHealth; }

	UFUNCTION(BlueprintPure, Category = "TD|Base")
	bool IsBaseDestroyed() const { return BaseHealth <= 0; }

	/** 只在 C++ 里绑（AddUObject）；要给蓝图绑再换回 Dynamic + UFUNCTION */
	FOnTDBaseHealthChanged OnBaseHealthChanged;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "TD|Base", meta = (ClampMin = "1"))
	int32 MaxBaseHealth = 20;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_BaseHealth, Category = "TD|Base")
	int32 BaseHealth = 0;

	/** 唯一的写入口：夹进 [0, MaxBaseHealth]，变化了才广播。只在服务器调 */
	void SetBaseHealth(int32 InBaseHealth);

	UFUNCTION()
	void OnRep_BaseHealth();

	UFUNCTION(Server, Reliable)
	void ServerApplyBaseDamage(int32 Amount);
};
