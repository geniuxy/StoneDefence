// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/GeActorBase.h"
#include "TDActorBase.generated.h"

/**
 * TD 层 Actor 根：塔、基地、投射物从这里派生。
 * TD 专属装配（组件、数据资产）都放这一层，不要写回 AGeActorBase。
 */
UCLASS(Abstract)
class GENIUXYTD_API ATDActorBase : public AGeActorBase
{
	GENERATED_BODY()

public:
	ATDActorBase();
};
