// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Cues/GeGameplayCueNotify_Static.h"
#include "TDGameplayCue_EnemyHit.generated.h"

class UMaterialInterface;

/**
 * 敌人受击闪红：给目标网格盖一层叠加材质，时长是表现自己的参数（`FlashDuration`）。
 * 挂在 Common 的 `CueTags::Ge_Cue_HitFlash` 上：`UGE_DamageStagger` 的 GameplayCues 里挂了它，命中时
 * GAS 自动把 Executed cue 播到目标两端；12.24 换真美术改这里即可。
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

	/** 闪红时长（秒）：表现自己的参数，和 UGE_Stagger 的僵直时长默认对齐（0.2s） */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Cue", meta = (ClampMin = "0.0"))
	float FlashDuration = 0.2f;
};
