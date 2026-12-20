#pragma once

#include "NativeGameplayTags.h"

/*
 * GameplayCue 用的 Tag（跨玩法复用，所以放 Common）。
 *
 * 引擎要求 cue tag 的根是 `GameplayCue.*`，所以这里不是 `Ge.*` 开头 —— 变量名仍按 `Ge_` 前缀。
 * 两个「调试占位」cue：出膛 / 命中各一个球；`Ge_Cue_HitFlash` 是受击闪红（挂在 UGE_Damage 的 GameplayCues 上）。
 */
namespace CueTags
{
	GENIUXYCOMMON_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ge_Cue_Debug_Shoot);
	GENIUXYCOMMON_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ge_Cue_Debug_Impact);
	GENIUXYCOMMON_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ge_Cue_HitFlash);
}
