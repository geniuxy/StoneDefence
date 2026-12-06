// Some copyright should be here...

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "GeGameModeBase.generated.h"

/**
 * GameMode 公共根：项目与插件的 GameMode 都从这里派生。
 * 继承的是 AGameMode（不是 AGameModeBase），保留原 MatchState 流程，行为与改动前一致。
 */
UCLASS(Abstract)
class GENIUXYCOMMON_API AGeGameModeBase : public AGameMode
{
	GENERATED_BODY()
};
