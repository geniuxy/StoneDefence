// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameStates/GeGameStateBase.h"
#include "TDGameStateBase.generated.h"

/** 基地血变化广播：HUD / 失败判定绑这个 */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnTDBaseHealthChanged, int32 /* NewBaseHealth */);

/**
 * 
 */
UCLASS()
class GENIUXYTD_API ATDGameStateBase : public AGeGameStateBase
{
	GENERATED_BODY()

public:
	ATDGameStateBase();
	
protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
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
