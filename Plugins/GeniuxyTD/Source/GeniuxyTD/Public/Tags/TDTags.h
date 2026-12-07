#pragma once

#include "NativeGameplayTags.h"

/*
 * Tips:
 * 1. 控制台输入 AbilitySystem.DebugAbilityTags 可以看到视野中的单位所携带的tag
 *
 * 只放塔防独有的 Tag（TD_ 前缀 / "TD.*" 根）；通用能力、状态这类跨玩法复用的走 GeniuxyCommon/Tags。
 */
namespace TDTags
{
	/* 敌人：塔索敌、波次计数都认这个 Tag，不认具体类；调试假人和 ATDEnemyBase 都打它 */
	GENIUXYTD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TD_Enemy);
}
