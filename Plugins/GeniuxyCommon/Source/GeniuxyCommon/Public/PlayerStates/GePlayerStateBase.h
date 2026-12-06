// Some copyright should be here...

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "GePlayerStateBase.generated.h"

/**
 * PlayerState 公共根：项目与插件的 PlayerState 都从这里派生。
 * 只是统一继承点，具体逻辑全在子类里。
 */
UCLASS(Abstract)
class GENIUXYCOMMON_API AGePlayerStateBase : public APlayerState
{
	GENERATED_BODY()
};
