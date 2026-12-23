// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GeGameSettings.generated.h"

/**
 * 通用全局配置（Project Settings → Game → Ge Game）。
 * 存在 Config/DefaultGame.ini 的 `[/Script/GeniuxyCommon.GeGameSettings]` 段，改完重进 PIE 生效。
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Ge Game"))
class GENIUXYCOMMON_API UGeGameSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/**********************************************************************/
	/*                               Debug                                */
	/**********************************************************************/
	/** 是否可输出 Debug::Print；默认 false */
	UPROPERTY(Config, EditAnywhere, Category = "Debug")
	bool bEnableDebugPrint = false;
};
