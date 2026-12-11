// Fill out your copyright notice in the Description page of Project Settings.


#include "Effects/Cooldown/GE_Cooldown_Base.h"

#include "Tags/DataTags.h"

UGE_Cooldown_Base::UGE_Cooldown_Base()
{
	// 基类（UGE_GrantTags）是 Infinite：状态标签「谁挂谁摘」；冷却要按时长自然结束
	DurationPolicy = EGameplayEffectDurationType::HasDuration;

	// 时长 = 调用方这次塞的 SetByCaller 值；没塞时引擎按 1s 兜底（见 AttemptCalculateDurationFromDef）
	FSetByCallerFloat SetByCallerDuration;
	SetByCallerDuration.DataTag = DataTags::Ge_Data_SetByCaller_Cooldown;
	DurationMagnitude = FGameplayEffectModifierMagnitude(SetByCallerDuration);
}
