// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TDWaveSubsystem.generated.h"

/**
 * 波次调度：按配置生成敌人、清场进下一波、提前开波。
 * 用 WorldSubsystem 而不是 Actor——省掉摆进关卡和生命周期管理，换关卡自动重建。
 */
UCLASS()
class GENIUXYTD_API UTDWaveSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
};
