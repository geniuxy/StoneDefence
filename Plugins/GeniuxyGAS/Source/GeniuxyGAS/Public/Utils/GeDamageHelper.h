// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class AActor;

/**
 * 伤害的统一入口。
 * 放 Utils 而不是 UGE_Damage 上：GE 只描述「伤害怎么算」（UMMC_Damage 那套），
 * 谁打、打谁、什么时候打是玩法层的事，别混进 GE 类。
 */
namespace GeDamage
{
	/**
	 * 由 Causer 对 Target 造成一次伤害：数值取 Causer 属性集的 AttackDamage，
	 * 经 UGE_Damage + UMMC_Damage（目标护甲减伤）结算。
	 * 任一方没有 ASC、或目标已挂 Ge.Stats.Dead 时返回 false。
	 * **必须在服务器调用**：客户端调只会改本地预测值。
	 */
	GENIUXYGAS_API bool Apply(AActor* Target, AActor* Causer);
}
