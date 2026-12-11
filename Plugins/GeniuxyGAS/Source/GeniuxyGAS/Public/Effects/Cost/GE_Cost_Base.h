// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_Cost_Base.generated.h"

/**
 * 消耗 GE 的公共根：只管「瞬时、扣一次」，扣哪个属性由子类加修饰器决定（见 UGE_Cost_Energy）。
 *
 * 数值不写死在 GE 上，而是 SetByCaller（`Ge.Data.SetByCaller.Cost`，负数）：
 * GA 的 ApplyCost 按配置表里的 CostValue 塞进来，所以一个子类就能服务所有扣同一属性的能力。
 */
UCLASS(Abstract)
class GENIUXYGAS_API UGE_Cost_Base : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_Cost_Base();

protected:
	/**
	 * 给子类用：加一条「Attribute += 消耗值」的修饰器，值来自 SetByCaller。
	 * 在子类构造函数里调用，一个子类一般只调一次。
	 */
	void AddCostModifier(const FGameplayAttribute& Attribute);
};
