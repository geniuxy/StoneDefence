// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "NativeGameplayTags.h"

/*
 * SetByCaller 的键：GE 的 Magnitude 走 SetByCaller 时，调用方按这些 tag 把数值传进去。
 * 放 Common 是因为 GE 在 GeniuxyGAS、调用方可能在任意玩法和模块，两边都依赖 Common 最省事。
 */
namespace DataTags
{
	/** 伤害：传负数（伤害 GE 对 Health 做加法，见 UGE_Damage） */
	GENIUXYCOMMON_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ge_Data_SetByCaller_Damage);

	/** 冷却时长（秒）：GA 的 ApplyCooldown 按这个键把本次冷却塞进 GE_Cooldown_Base */
	GENIUXYCOMMON_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ge_Data_SetByCaller_Cooldown);

	/** 消耗数值：GA 的 ApplyCost 按这个键塞进 GE_Cost_Base（传正数，GE 里取负再扣） */
	GENIUXYCOMMON_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ge_Data_SetByCaller_Cost);
}
