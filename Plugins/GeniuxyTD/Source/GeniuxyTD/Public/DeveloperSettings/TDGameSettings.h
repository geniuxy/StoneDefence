// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Tags/TDTags.h"
#include "TDGameSettings.generated.h"

class USoundBase;

/**
 * TD 的全局数值配置（Project Settings → Game → TD Game）：波次节奏 + 经济（起始金币 / 被动收入 / 出售返还）+ 基地血上限 + 倍速 + 音效。
 * 存在 Config/DefaultGame.ini 的 `[/Script/GeniuxyTD.TDGameSettings]` 段，改完重进 PIE 生效。
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "TD Game"))
class GENIUXYTD_API UTDGameSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** CDO 构造：把 5 个占位音效的默认资产填进来 */
	UTDGameSettings();

	/**********************************************************************/
	/*                                Wave                                */
	/**********************************************************************/
	/** 进关自动开第一波：关掉就等手动开波（数字键 6 / 以后的开波按钮） */
	UPROPERTY(Config, EditAnywhere, Category = "Wave")
	bool bAutoStartFirstWave = true;

	/** 进关到第一波的准备时间（秒） */
	UPROPERTY(Config, EditAnywhere, Category = "Wave", meta = (ClampMin = "0.0"))
	float FirstWaveDelay = 5.f;

	/** 两波之间的准备时间（秒） */
	UPROPERTY(Config, EditAnywhere, Category = "Wave", meta = (ClampMin = "0.0"))
	float BetweenWavesDelay = 5.f;

	/** 提前开波奖励：每省下 1 秒等待奖励多少金币（发给所有玩家）；0 = 不给 */
	UPROPERTY(Config, EditAnywhere, Category = "Wave", meta = (ClampMin = "0.0"))
	float EarlyWaveGoldPerSecond = 2.f;

	/** 当前波还没打完（出兵 / 清场中）就抢开下一波的一次性金币奖励（发给所有玩家）；0 = 不给 */
	UPROPERTY(Config, EditAnywhere, Category = "Wave", meta = (ClampMin = "0"))
	int32 EarlyWaveInstantBonus = 10;

	/**********************************************************************/
	/*                              Economy                               */
	/**********************************************************************/
	/** 起始金币 */
	UPROPERTY(Config, EditAnywhere, Category = "Economy", meta = (ClampMin = "0"))
	int32 StartingGold = 100;

	/** 时间被动收入：每 PassiveIncomeInterval 秒加 PassiveIncomeAmount 金币；任一项 <= 0 就是关掉 */
	UPROPERTY(Config, EditAnywhere, Category = "Economy", meta = (ClampMin = "0.0"))
	float PassiveIncomeInterval = 5.f;

	UPROPERTY(Config, EditAnywhere, Category = "Economy", meta = (ClampMin = "0"))
	int32 PassiveIncomeAmount = 1;

	/** 出售返还比例：已投入金币 × 它（0.7 = 70%） */
	UPROPERTY(Config, EditAnywhere, Category = "Economy", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SellRefundRatio = 0.7f;

	/**********************************************************************/
	/*                               Defense                              */
	/**********************************************************************/
	/** 基地血上限 */
	UPROPERTY(Config, EditAnywhere, Category = "Defense", meta = (ClampMin = "1"))
	int32 MaxBaseHealth = 20;

	/**********************************************************************/
	/*                                Debug                               */
	/**********************************************************************/
	/** 调试刷怪刷哪一行：类从 `DT_Actor_Enemy` 按这个 tag 查，默认小兵 */
	UPROPERTY(Config, EditAnywhere, Category = "Debug", meta = (Categories = "TD.Enemy"))
	FGameplayTag DebugEnemyTag = TDTags::TD_Enemy_Minion;

	UPROPERTY(Config, EditAnywhere, Category = "Debug", meta = (ClampMin = "1"))
	int32 DebugBaseDamageAmount = 5;

	/**********************************************************************/
	/*                             Simulation                             */
	/**********************************************************************/
	/** F2 切换到的倍速（1 倍是正常速度，再按回 1 倍） */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation", meta = (ClampMin = "1.0"))
	float FastGameSpeedMultiplier = 2.f;

	/** 清场顿帧：时间膨胀压到多少（越小越像定格，0.05 = 世界慢 20 倍） */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation", meta = (ClampMin = "0.0001", ClampMax = "1.0"))
	float ClearHitStopTimeDilation = 0.05f;

	/** 清场顿帧持续多久（真实秒，不受当前倍速影响；0 = 关闭） */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation", meta = (ClampMin = "0.0"))
	float ClearHitStopSeconds = 1.f;

	/**********************************************************************/
	/*                                Audio                               */
	/**********************************************************************/
	// 5 个音效的硬引用（UObject 指针不能带 Config，所以不落 ini）：默认值在 .cpp 里填，
	// 指向 /Game/_Blueprints/Audio/TD/SW_TD_*；换音效同名覆盖资产，或改 .cpp 里的路径
	UPROPERTY()
	TObjectPtr<USoundBase> PlaceSound;

	UPROPERTY()
	TObjectPtr<USoundBase> ShootSound;

	UPROPERTY()
	TObjectPtr<USoundBase> HitSound;

	UPROPERTY()
	TObjectPtr<USoundBase> DeathSound;

	UPROPERTY()
	TObjectPtr<USoundBase> WaveStartSound;
};
