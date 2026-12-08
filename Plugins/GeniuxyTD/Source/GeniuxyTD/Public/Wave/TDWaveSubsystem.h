// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TDWaveSubsystem.generated.h"

/**
 * 波次调度：按配置生成敌人、清场进下一波、提前开波。
 * 用 WorldSubsystem 而不是 Actor——省掉摆进关卡和生命周期管理，换关卡自动重建。
 * 存活计数的唯一所有者：怪出场 / 离场都只经这里加减，别处不要自己数。
 */
UCLASS()
class GENIUXYTD_API UTDWaveSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/**********************************************************************/
	/*                           Alive Enemies                            */
	/**********************************************************************/
public:
	/** 出场 +1：调试刷怪和 12.14 的波次出兵都要调 */
	UFUNCTION(BlueprintCallable, Category = "TD|Wave")
	void NotifyEnemySpawned(AActor* Enemy);

	/** 离场 -1：被打死、走到终点都算离场 */
	UFUNCTION(BlueprintCallable, Category = "TD|Wave")
	void NotifyEnemyRemoved(AActor* Enemy);

	UFUNCTION(BlueprintPure, Category = "TD|Wave")
	int32 GetAliveCount() const { return AliveCount; }

private:
	void PrintAliveCount(const FString& Action, const AActor* Enemy) const;

	/** 存活数：波次状态机 12.14 靠它判清场 */
	UPROPERTY(VisibleAnywhere, Category = "TD|Wave")
	int32 AliveCount = 0;
};
