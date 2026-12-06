// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameModes/GeGameModeBase.h"
#include "TDGameMode.generated.h"

/**
 * TD 关卡的 GameMode：默认 Pawn 换成俯视相机。
 * 关卡 World Settings 里直接选它（或蓝图子类）即可，不用在关卡里再摆一个相机 Pawn 靠 Auto Possess 抢控制权。
 */
UCLASS()
class GENIUXYTD_API ATDGameMode : public AGeGameModeBase
{
	GENERATED_BODY()

public:
	ATDGameMode();
};
