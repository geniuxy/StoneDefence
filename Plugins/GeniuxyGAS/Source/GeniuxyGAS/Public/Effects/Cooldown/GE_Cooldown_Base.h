// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Effects/GrantTag/Core/GE_GrantTags.h"
#include "GE_Cooldown_Base.generated.h"

/**
 * 冷却 GE：**一个类服务所有能力**，不用一个能力建一个 GE。
 *
 * 两件事都靠调用方在 ApplyCooldown 里塞：
 * - 时长：`SetByCaller(Ge.Data.SetByCaller.Cooldown)`（数值来自 GA 配置表 / 属主 AttackInterval）；
 * - 冷却标签：`DynamicGrantedTags`（每个能力一个标签，写在 GA 配置表的 CooldownTags 里）。
 *
 * 所以本类**不挂任何标签**：挂死一个标签，所有共用它的能力会互相拦。
 * 真要给某个能力额外挂固定标签，就建个子类在构造函数里 AddGrantedTag。
 */
UCLASS()
class GENIUXYGAS_API UGE_Cooldown_Base : public UGE_GrantTags
{
	GENERATED_BODY()

public:
	UGE_Cooldown_Base();
};
