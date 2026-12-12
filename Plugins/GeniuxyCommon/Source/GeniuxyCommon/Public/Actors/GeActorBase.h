// Some copyright should be here...

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"
#include "Interfaces/GeActorIdentity.h"
#include "Types/GeniuxyCommonMacro.h"
#include "GeActorBase.generated.h"

/**
 * Actor 公共根：项目侧（SdActorBase）与插件侧（TDActorBase）都从这里派生。
 * 只往这里放「所有 Actor 都要、且不依赖任何组件」的能力，通用能力上提、专用能力下沉。
 */
UCLASS(Abstract)
class GENIUXYCOMMON_API AGeActorBase : public AActor, public IGeActorIdentity
{
	GENERATED_BODY()

public:
	AGeActorBase();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 身份 tag：属性表 / 塔表这类按 tag 认人的查询走接口拿，不关心具体类 */
	virtual FGameplayTag GetIdentityTag() const override { return ActorTag; }

protected:
	/**
	 * 要复制：生成方可能在 Spawn 时才按表定它，而客户端要靠同一个 tag 自己查同一行
	 * （网格这类资产本来就不复制，只能两端各自套）
	 */
	UPROPERTY(EditDefaultsOnly, Replicated)
	FGameplayTag ActorTag;

public:
	DATA_ACCESSOR(FGameplayTag, ActorTag)
};
