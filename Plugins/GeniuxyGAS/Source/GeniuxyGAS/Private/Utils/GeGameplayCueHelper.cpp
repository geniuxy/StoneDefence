// Copyright Epic Games, Inc. All Rights Reserved.

#include "Utils/GeGameplayCueHelper.h"

#include "AbilitySystemGlobals.h"
#include "GameplayCueManager.h"
#include "GameplayCueNotify_Static.h"
#include "GameplayCueSet.h"

namespace
{
	/** tag → 原生 Notify 类：模块 StartupModule 里就登记了，那时 cue set 可能还没建，先存这儿 */
	TMap<FGameplayTag, TSubclassOf<UGameplayCueNotify_Static>> NativeNotifies;

	/** 把 cue set 里还缺的补上；cue set 还没初始化就留到下次 */
	void FlushNativeNotifies()
	{
		if (NativeNotifies.IsEmpty())
		{
			return;
		}

		UGameplayCueManager* CueManager = UAbilitySystemGlobals::Get().GetGameplayCueManager();
		UGameplayCueSet* CueSet = CueManager ? CueManager->GetRuntimeCueSet() : nullptr;
		if (!CueSet)
		{
			return;
		}

		// cue set 会被 RefreshObjectLibraries 清空重扫，所以每次都要看缺不缺，不能只做一次
		TArray<FGameplayCueReferencePair> CuesToAdd;
		for (const TPair<FGameplayTag, TSubclassOf<UGameplayCueNotify_Static>>& Pair : NativeNotifies)
		{
			if (Pair.Value && !CueSet->GameplayCueDataMap.Contains(Pair.Key))
			{
				CuesToAdd.Emplace(Pair.Key, FSoftObjectPath(Pair.Value.Get()));
			}
		}

		if (CuesToAdd.Num() > 0)
		{
			CueSet->AddCues(CuesToAdd);
		}
	}
}

void GeGameplayCue::RegisterNativeNotify(
	const FGameplayTag& CueTag, TSubclassOf<UGameplayCueNotify_Static> NotifyClass)
{
	if (!CueTag.IsValid() || !NotifyClass)
	{
		return;
	}

	NativeNotifies.Add(CueTag, NotifyClass);
}

FGameplayCueParameters GeGameplayCue::MakeParams(
	AActor* Causer, const FVector& Location, float Magnitude, const FVector& Normal)
{
	FGameplayCueParameters Parameters;
	Parameters.Location = Location;
	Parameters.Normal = Normal;
	Parameters.RawMagnitude = Magnitude;
	Parameters.Instigator = Causer;
	Parameters.EffectCauser = Causer;
	return Parameters;
}

void GeGameplayCue::ExecuteLocal(
	AActor* TargetActor, const FGameplayTag& CueTag, const FGameplayCueParameters& Parameters)
{
	// cue 对空目标会直接警告并丢掉，先挡掉
	if (!IsValid(TargetActor) || !CueTag.IsValid())
	{
		return;
	}

	FlushNativeNotifies();

	if (UGameplayCueManager* CueManager = UAbilitySystemGlobals::Get().GetGameplayCueManager())
	{
		CueManager->HandleGameplayCue(TargetActor, CueTag, EGameplayCueEvent::Executed, Parameters);
	}
}
