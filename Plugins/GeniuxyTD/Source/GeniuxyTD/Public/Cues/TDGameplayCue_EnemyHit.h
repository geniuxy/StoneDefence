// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Cues/GeGameplayCueNotify_Static.h"
#include "TDGameplayCue_EnemyHit.generated.h"

class UMaterialInterface;

/**
 * 敌人受击闪红：给目标网格盖一层叠加材质，时长取 cue 的 `RawMagnitude`（子弹传过来的硬直时长）。
 * 挂在 `TDTags::TD_Cue_Enemy_Hit` 上，由敌人 `ApplyHitFeedback` 多播到各端；12.24 换真美术改这里即可。
 */
UCLASS()
class GENIUXYTD_API UTDGameplayCue_EnemyHit : public UGeGameplayCueNotify_Static
{
	GENERATED_BODY()

public:
	UTDGameplayCue_EnemyHit();

	virtual bool OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const override;

	/**********************************************************************/
	/*                               Tuning                               */
	/**********************************************************************/
protected:
	/** 叠加用的闪红材质：留空 / 目标没有骨骼网格时退回基类的红球占位 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Cue")
	TObjectPtr<UMaterialInterface> FlashMaterial;
};
