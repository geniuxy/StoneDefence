// Some copyright should be here...

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GePlayerControllerBase.generated.h"

/**
 * PlayerController 公共根：项目与插件的 PlayerController 都从这里派生。
 * 只是统一继承点，具体逻辑全在子类里。
 */
UCLASS(Abstract)
class GENIUXYCOMMON_API AGePlayerControllerBase : public APlayerController
{
	GENERATED_BODY()
};
