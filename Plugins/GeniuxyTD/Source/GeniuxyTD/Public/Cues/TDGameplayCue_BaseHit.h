// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Cues/GeGameplayCueNotify_Static.h"
#include "TDGameplayCue_BaseHit.generated.h"

/**
 * 基地受击的本地表现：给本地相机加一次震屏，幅度按这次扣血算。
 * 基地血没有 ASC，控制器用 GeGameplayCue::ExecuteLocal(相机 Pawn, ...) 直接发；12.24 换真美术时加特效 / 音效也改这里。
 */
UCLASS()
class GENIUXYTD_API UTDGameplayCue_BaseHit : public UGeGameplayCueNotify_Static
{
	GENERATED_BODY()

public:
	virtual bool OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const override;

	/**********************************************************************/
	/*                               Tuning                               */
	/**********************************************************************/
protected:
	/** 震屏幅度（cm）= BaseShakeStrength + 本次伤害 × ShakePerDamage，封顶 MaxShakeStrength */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Cue", meta = (ClampMin = "0.0"))
	float BaseShakeStrength = 8.f;

	UPROPERTY(EditDefaultsOnly, Category = "TD|Cue", meta = (ClampMin = "0.0"))
	float ShakePerDamage = 4.f;

	UPROPERTY(EditDefaultsOnly, Category = "TD|Cue", meta = (ClampMin = "0.0"))
	float MaxShakeStrength = 50.f;
};
