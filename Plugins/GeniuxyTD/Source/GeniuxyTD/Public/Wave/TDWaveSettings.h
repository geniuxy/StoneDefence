// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "TDWaveSettings.generated.h"

/**
 * 波次子系统的启动 / 节奏配置（Project Settings → Game → TD Wave）。
 * 存在 Config/DefaultGame.ini 的 `[/Script/GeniuxyTD.TDWaveSettings]` 段，改完重进 PIE 生效。
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "TD Wave"))
class GENIUXYTD_API UTDWaveSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** 进关自动开第一波：关掉就等手动开波（数字键 6 / 以后的开波按钮） */
	UPROPERTY(Config, EditAnywhere, Category = "Wave")
	bool bAutoStartFirstWave = true;

	/** 进关到第一波的准备时间（秒） */
	UPROPERTY(Config, EditAnywhere, Category = "Wave", meta = (ClampMin = "0.0"))
	float FirstWaveDelay = 5.f;

	/** 两波之间的准备时间（秒） */
	UPROPERTY(Config, EditAnywhere, Category = "Wave", meta = (ClampMin = "0.0"))
	float BetweenWavesDelay = 5.f;
};
