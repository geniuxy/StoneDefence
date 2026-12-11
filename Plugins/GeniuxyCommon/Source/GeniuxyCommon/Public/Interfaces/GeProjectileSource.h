// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "GeProjectileSource.generated.h"

/**
 * 会射投射物的 Actor：只约定一件事 —— 从哪儿出膛。
 * GA 生成投射物时拿它当出生点，这样射手是塔（法杖 / 炮管插槽）还是角色（枪口）都不用改 GA。
 */
UINTERFACE(MinimalAPI)
class UGeProjectileSource : public UInterface
{
	GENERATED_BODY()
};

class GENIUXYCOMMON_API IGeProjectileSource
{
	GENERATED_BODY()

public:
	/** 世界坐标的出膛点 */
	virtual FVector GetProjectileSpawnLocation() const = 0;
};
