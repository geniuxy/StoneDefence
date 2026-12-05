// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/TDActorBase.h"
#include "TDTowerBase.generated.h"

/**
 * 塔的公共根：只负责索敌与开火流程。
 * 射程/射速/伤害走数据资产由子类给，别在这里堆一堆 UPROPERTY。
 */
UCLASS(Abstract)
class GENIUXYTD_API ATDTowerBase : public ATDActorBase
{
	GENERATED_BODY()

public:
	ATDTowerBase();
};
