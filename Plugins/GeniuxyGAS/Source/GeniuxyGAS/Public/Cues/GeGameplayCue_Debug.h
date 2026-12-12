// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Cues/GeGameplayCueNotify_Static.h"
#include "GeGameplayCue_Debug.generated.h"

/**
 * 调试用的占位表现：出膛 / 命中各画一记球（颜色、大小、时长在构造函数里给）。
 *
 * 挂在 `CueTags::Ge_Cue_Debug_*` 上，任何玩法都能直接发这两个 tag 看表现；
 * 12.24 换真美术时新写 Notify 换 tag，这两个留着当兜底和「表现到底有没有触发」的验证手段。
 */
UCLASS()
class GENIUXYGAS_API UGeGameplayCue_DebugShoot : public UGeGameplayCueNotify_Static
{
	GENERATED_BODY()

public:
	UGeGameplayCue_DebugShoot();
};

/** 命中：`RawMagnitude` 传了就当半径用（溅射弹传溅射半径，画成一圈） */
UCLASS()
class GENIUXYGAS_API UGeGameplayCue_DebugImpact : public UGeGameplayCueNotify_Static
{
	GENERATED_BODY()

public:
	UGeGameplayCue_DebugImpact();
};
