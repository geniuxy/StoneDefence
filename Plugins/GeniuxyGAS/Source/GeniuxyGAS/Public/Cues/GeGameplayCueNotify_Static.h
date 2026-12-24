// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayCueNotify_Static.h"
#include "GeGameplayCueNotify_Static.generated.h"

/**
 * GameplayCue 的「占位表现」基类：在 cue 带上来的位置画一个短命的球。
 *
 * 为什么需要它：cue 默认只从 `GameplayCueNotifyPaths` 扫**资产**，而本工程 `Content/` 不进版本库；
 * 所以 Notify 写成原生 C++ 类，由 `GeGameplayCue::RegisterNativeNotify` 登记进 runtime cue set。
 * 12.24 换真美术时重写子类的 `OnExecute_Implementation`（播 Niagara / 音效）即可，玩法代码不用改。
 */
UCLASS(Abstract)
class GENIUXYGAS_API UGeGameplayCueNotify_Static : public UGameplayCueNotify_Static
{
	GENERATED_BODY()

public:
	/** 位置优先用 `Parameters.Location`；没给就用目标 Actor 的位置 */
	virtual bool OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const override;

	/**********************************************************************/
	/*                               Tuning                               */
	/**********************************************************************/
protected:
	UPROPERTY(EditDefaultsOnly, Category = "Ge|Cue")
	FColor Color = FColor::White;

	/** 半径（cm）：`bRadiusFromMagnitude` 打开时改用 `Parameters.RawMagnitude`（溅射半径就这么传） */
	UPROPERTY(EditDefaultsOnly, Category = "Ge|Cue", meta = (ClampMin = "1"))
	float Radius = 20.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ge|Cue")
	bool bRadiusFromMagnitude = false;

	/** 画多久（秒） */
	UPROPERTY(EditDefaultsOnly, Category = "Ge|Cue", meta = (ClampMin = "0"))
	float Duration = 0.15f;

	/** 调试：画基类的调试球（默认关；控制台 `Ge.CueDebugDraw 1` 可一次性把所有 cue 的调试球打开） */
	UPROPERTY(EditDefaultsOnly, Category = "Ge|Cue")
	bool bDrawDebugShape = false;
};
