// Some copyright should be here...

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "GePlayerStateBase.generated.h"

/**
 * PlayerState 公共根：项目与插件的 PlayerState 都从这里派生。
 * 具体逻辑全在子类里，这里只统一处理暂停。
 */
UCLASS(Abstract)
class GENIUXYCOMMON_API AGePlayerStateBase : public APlayerState
{
	GENERATED_BODY()

public:
	/** 暂停状态复制的这一帧按当前暂停状态补拦（同 AGeActorBase::TickActor） */
	virtual void TickActor(float DeltaSeconds, ELevelTick TickType, FActorTickFunction& ThisTickFunction) override;
};
