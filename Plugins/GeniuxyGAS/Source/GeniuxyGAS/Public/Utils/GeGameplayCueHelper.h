// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectTypes.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"

class UGameplayCueNotify_Static;

/**
 * 两个小工具，解决「不用蓝图资产也要用 GameplayCue」：
 *
 * - `RegisterNativeNotify`：把原生 Notify 类登记进 runtime cue set —— cue 默认只会从
 *   `GameplayCueNotifyPaths` 扫资产，原生类不在那里。挪到表初始化之前调用也安全，写不进去就先存着。
 * - `ExecuteLocal`：本地播一个 Executed cue，**不经 ASC**。塔 / 子弹没有 owning connection，
 *   `ASC->ExecuteGameplayCue` 的 NetMulticast 会被 `LogNet: No owning connection` 丢掉（见 AGENTS 那节）。
 */
namespace GeGameplayCue
{
	/** 原生 Notify 类 → cue tag；重复调用安全 */
	GENIUXYGAS_API void RegisterNativeNotify(
		const FGameplayTag& CueTag, TSubclassOf<UGameplayCueNotify_Static> NotifyClass);

	/** 拼参数：多数 cue 只关心「谁、在哪、多大」，Normal 只有命中类表现才要 */
	GENIUXYGAS_API FGameplayCueParameters MakeParams(
		AActor* Causer, const FVector& Location, float Magnitude = 0.f, const FVector& Normal = FVector::ZeroVector);

	/** 只在本机播，不复制的表现形式用这个（命中判定、炮口闪光这类「两端各自算」的表现） */
	GENIUXYGAS_API void ExecuteLocal(
		AActor* TargetActor, const FGameplayTag& CueTag, const FGameplayCueParameters& Parameters);
}
