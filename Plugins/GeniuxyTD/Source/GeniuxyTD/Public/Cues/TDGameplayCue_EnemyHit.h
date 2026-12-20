// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Cues/GeGameplayCueNotify_Static.h"
#include "TDGameplayCue_EnemyHit.generated.h"

class UMaterialInterface;

/**
 * 敌人受击闪红：给目标网格盖一层叠加材质，`FlashDuration` 后拿掉。
 * 挂在 `TDTags::TD_Cue_Enemy_Hit` 上，由敌人掉血时两端各自本地播；12.24 换真美术改这里即可。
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

	/** 闪多久（秒） */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Cue", meta = (ClampMin = "0.0"))
	float FlashDuration = 0.12f;
};
