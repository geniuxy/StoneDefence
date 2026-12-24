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

	/* 敌人身份（也是 DT_EnemyBaseStats 的行键）：一型一个，塔 / 敌人共用 TD.Enemy 做索敌 */
	GENIUXYTD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TD_Enemy_Minion);
	GENIUXYTD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TD_Enemy_Fast);
	GENIUXYTD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TD_Enemy_Flying);

	/* 塔的身份：DT_Actor_Tower 的行键。塔类只配这一个 Tag，索敌策略 / 开火事件 / 炮口全在表里 */
	GENIUXYTD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TD_Tower_Mage_Single);
	GENIUXYTD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TD_Tower_Mage_Splash);
	GENIUXYTD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TD_Tower_Mage_Slow);

	/* 卡牌身份：DT_Card 的行键（一张卡对应一座塔） */
	GENIUXYTD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TD_Card_Mage_Single);
	GENIUXYTD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TD_Card_Mage_Splash);
	GENIUXYTD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TD_Card_Mage_Slow);

	/* 基地受击的本地表现（根必须是 GameplayCue.*）：控制器 ExecuteLocal 发到本地相机，见 TDGameplayCue_BaseHit */
	GENIUXYTD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TD_Cue_BaseHit);

	/* 战斗特效（根是 GameplayCue.*）：炮口 / 命中 / 溅射 / 死亡 / 自爆，见 Cues/TDGameplayCue_Combat */
	GENIUXYTD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TD_Cue_Shoot);
	GENIUXYTD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TD_Cue_Impact);
	GENIUXYTD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TD_Cue_Splash);
	GENIUXYTD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TD_Cue_Death);
	GENIUXYTD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TD_Cue_Explode);
}
