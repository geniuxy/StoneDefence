#pragma once

#include "CoreMinimal.h"

/** 世界状态相关的小工具：传任意带 World 的 UObject（Actor / 组件 / 控件都行） */
namespace GeWorld
{
	/** 本局是否处于引擎的 Game Pause（UWorld::IsPaused） */
	GENIUXYCOMMON_API bool IsPaused(const UObject* WorldContextObject);
}
