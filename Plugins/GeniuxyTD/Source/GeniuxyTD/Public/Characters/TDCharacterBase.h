// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Characters/GeCharacterBase.h"
#include "TDCharacterBase.generated.h"

/**
 * TD 层 Character 根：敌人从这里派生。
 * 移动组件、ASC、属性集的装配在 TD 层的子类里做，别下沉到 AGeCharacterBase。
 */
UCLASS(Abstract)
class GENIUXYTD_API ATDCharacterBase : public AGeCharacterBase
{
	GENERATED_BODY()

public:
	ATDCharacterBase(const FObjectInitializer& ObjectInitializer);
};
