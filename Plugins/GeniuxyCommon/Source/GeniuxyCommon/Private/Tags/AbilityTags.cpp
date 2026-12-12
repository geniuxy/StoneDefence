// Fill out your copyright notice in the Description page of Project Settings.


#include "Tags/AbilityTags.h"

namespace AbilityTags
{
	/* 能力分组：标在 GA 的 AbilityTags 上，表示「我属于哪个运动状态」 */
	UE_DEFINE_GAMEPLAY_TAG(Ge_Ability_Group_Ground, "Ge.Ability.Group.Ground");
	UE_DEFINE_GAMEPLAY_TAG(Ge_Ability_Group_Fly, "Ge.Ability.Group.Fly");
	UE_DEFINE_GAMEPLAY_TAG(Ge_Ability_Group_Swim, "Ge.Ability.Group.Swim");
	UE_DEFINE_GAMEPLAY_TAG(Ge_Ability_Group_Climb, "Ge.Ability.Group.Climb");

	UE_DEFINE_GAMEPLAY_TAG(Ge_Ability_Climb_Start, "Ge.Ability.Climb.Start");
	UE_DEFINE_GAMEPLAY_TAG(Ge_Ability_Climb_End, "Ge.Ability.Climb.End");
	UE_DEFINE_GAMEPLAY_TAG(Ge_Ability_Climb_ToTop, "Ge.Ability.Climb.ToTop");
	UE_DEFINE_GAMEPLAY_TAG(Ge_Ability_Climb_LedgeDrop, "Ge.Ability.Climb.LedgeDrop");
	UE_DEFINE_GAMEPLAY_TAG(Ge_Ability_Climb_Vaulting, "Ge.Ability.Climb.Vaulting");

	UE_DEFINE_GAMEPLAY_TAG(Ge_Ability_Shoot, "Ge.Ability.Shoot");
	UE_DEFINE_GAMEPLAY_TAG(Ge_Ability_Shoot_Single, "Ge.Ability.Shoot.Single");
	UE_DEFINE_GAMEPLAY_TAG(Ge_Ability_Shoot_Splash, "Ge.Ability.Shoot.Splash");
	UE_DEFINE_GAMEPLAY_TAG(Ge_Ability_Shoot_Slow, "Ge.Ability.Shoot.Slow");
}