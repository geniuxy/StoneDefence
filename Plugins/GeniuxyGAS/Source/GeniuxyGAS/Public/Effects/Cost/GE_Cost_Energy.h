// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Effects/Cost/GE_Cost_Base.h"
#include "GE_Cost_Energy.generated.h"

/**
 * 扣 Energy 的消耗 GE：目前所有要花资源的能力都用它。
 * 要改成扣血 / 体力就照这个再写一个子类，换的只是 AddCostModifier 里的属性。
 */
UCLASS()
class GENIUXYGAS_API UGE_Cost_Energy : public UGE_Cost_Base
{
	GENERATED_BODY()

public:
	UGE_Cost_Energy();
};
