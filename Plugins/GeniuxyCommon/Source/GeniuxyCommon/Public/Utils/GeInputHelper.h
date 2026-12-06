#pragma once

#include "CoreMinimal.h"
#include "Types/GeEnums.h"

class APlayerController;

/**
 * 输入模式切换：一次把 SetInputMode 和 bShowMouseCursor 配对改掉，别在两个地方各改一半。
 * 只对本地控制器生效，Dedicated / 非本地玩家上调用是空操作。
 */
namespace GeInput
{
	/** 从世界上下文里取第一个本地控制器（单机、PIE 够用；多客户端请用下面那个） */
	GENIUXYCOMMON_API void SetMode(const UObject* WorldContextObject, ESdInputMode InMode, bool bResetMousePos = false);

	/** 已经拿到控制器时用这个，省一次世界查找 */
	GENIUXYCOMMON_API void SetModeOnController(APlayerController* PlayerController, ESdInputMode InMode, bool bResetMousePos = false);
}
