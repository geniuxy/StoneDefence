// Some copyright should be here...

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GeActorBase.generated.h"

/**
 * Actor 公共根：项目侧（SdActorBase）与插件侧（TDActorBase）都从这里派生。
 * 只往这里放「所有 Actor 都要、且不依赖任何组件」的能力，通用能力上提、专用能力下沉。
 */
UCLASS(Abstract)
class GENIUXYCOMMON_API AGeActorBase : public AActor
{
	GENERATED_BODY()

public:
	AGeActorBase();
};
