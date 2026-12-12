// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "NativeGameplayTags.h"

/*
 * 冷却期间挂在**施法者自己**身上的状态标签（根 "Ge.Cooldown.*"）。
 *
 * 冷却标签是「能力的身份」：GAS 按标签判冷却，所以一个能力一个标签，否则会出现
 * 「A 还在冷却，B 也放不出来」。具体配哪个由 GA 配置表（FGeAbilityDef::CooldownTags）给，
 * 这里只把常用的几个声明成 native tag，表里能选到；不够用就往这里加，或写进 DefaultGameplayTags.ini。
 *
 * 控制台 AbilitySystem.DebugAbilityTags 能看到冷却中的单位身上挂着哪个。
 */
namespace CooldownTags
{
	/** 兜底标签：能力的行里没配 CooldownTags、GE 上也没授予标签时用它（一个 ASC 只有一条冷却时才安全） */
	GENIUXYCOMMON_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ge_Cooldown);

	/** 射击冷却（GA_Shoot 那一行配的就是它） */
	GENIUXYCOMMON_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ge_Cooldown_Shoot);
	GENIUXYCOMMON_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ge_Cooldown_Shoot_Single);
	GENIUXYCOMMON_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ge_Cooldown_Shoot_Splash);
	GENIUXYCOMMON_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ge_Cooldown_Shoot_Slow);
}
