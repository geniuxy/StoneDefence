// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Shoot/GA_Shoot.h"
#include "GA_Shoot_Single.generated.h"

/**
 * 单体射击（塔用）：把子弹换成 TD 的普通弹、命中 GE 换成伤害 + 僵直 + 闪红（`UGE_DamageStagger`），
 * 其余（身份 / 事件）继承 GA_Shoot。
 *
 * 子弹类是 TD 的，所以这类「指定玩法子弹」的子类都落在 GeniuxyTD，GAS 那层保持通用。
 */
UCLASS()
class GENIUXYTD_API UGA_Shoot_Single : public UGA_Shoot
{
	GENERATED_BODY()

public:
	UGA_Shoot_Single();
};
