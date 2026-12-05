// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TDCardDeckComponent.generated.h"

/**
 * 手牌 / 费用 / 冷却：挂在 PlayerController 上，建造入口从这里出。
 * 卡牌数据和塔的对应关系放数据资产，组件只管流程。
 */
UCLASS(ClassGroup = (TD), meta = (BlueprintSpawnableComponent))
class GENIUXYTD_API UTDCardDeckComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTDCardDeckComponent();
};
