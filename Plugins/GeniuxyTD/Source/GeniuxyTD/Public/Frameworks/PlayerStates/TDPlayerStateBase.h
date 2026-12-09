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
	/** 设回起始金币并广播；重开一局时调它，不用重建 PlayerState。Server RPC */
	UFUNCTION(Server, Reliable)
	void ServerResetGold();

	/**
	 * 加金币的唯一入口。Server RPC：客户端调会发到服务器，服务器上调就直接执行实现。
	 * 击杀掉落、开波奖励都走这个，只在最靠近源头那处调一次。
	 */
	UFUNCTION(Server, Reliable)
	void ServerAddGold(int32 Amount);

	/**
	 * 扣金币的唯一入口。Server RPC：客户端调会发到服务器，服务器上直接执行。
	 * 没有返回值（RPC 传不回来），所以放置流程先用 `CanAfford` 在本地预判给即时反馈，
	 * **真正扣不扣以服务器再判一次为准**。
	 */
	UFUNCTION(Server, Reliable)
	void ServerTrySpendGold(int32 Amount);

	bool CanAfford(int32 Amount) const;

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

	/**********************************************************************/
	/*                            Base Health                             */
	/**********************************************************************/
public:
	/** 设回满血并广播；重开一局时和 ServerResetGold 一起调。Server RPC */
	UFUNCTION(Server, Reliable)
	void ServerResetBaseHealth();

	/**
	 * 扣基地血的唯一入口。Server RPC：客户端调会发到服务器，服务器上调就直接执行实现；
	 * 判负在服务器（GameMode 客户端不存在）。
	 */
	UFUNCTION(Server, Reliable)
	void ServerApplyBaseDamage(int32 Amount);

	int32 GetBaseHealth() const { return BaseHealth; }

	int32 GetMaxBaseHealth() const { return MaxBaseHealth; }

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
};
