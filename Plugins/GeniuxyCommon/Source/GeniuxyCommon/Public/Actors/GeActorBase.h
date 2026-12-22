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

	/** 暂停状态复制的这一帧按当前暂停状态补拦（原因见 .cpp） */
	virtual void TickActor(float DeltaSeconds, ELevelTick TickType, FActorTickFunction& ThisTickFunction) override;

	/** 身份 tag：属性表 / 塔表这类按 tag 认人的查询走接口拿，不关心具体类 */
	virtual FGameplayTag GetIdentityTag() const override { return ActorTag; }

protected:
	/**
	 * 要复制：生成方可能在 Spawn 时才按表定它，而客户端要靠同一个 tag 自己查同一行
	 * （网格这类资产本来就不复制，只能两端各自套）
	 */
	UPROPERTY(EditDefaultsOnly, ReplicatedUsing = OnRep_ActorTag)
	FGameplayTag ActorTag;

public:
	DATA_ACCESSOR(FGameplayTag, ActorTag)

	/**********************************************************************/
	/*                          Identity Tag                              */
	/**********************************************************************/
protected:
	/** 身份 tag 变了（客户端收到复制）时重套跟身份绑定的内容 */
	UFUNCTION()
	void OnRep_ActorTag();

	/**
	 * 身份 tag 变了之后由宿主重套与身份绑定的数据（外观等）；默认什么都不做。
	 * 服务器自己改 tag 时（如塔升级换级）直接在改完后调它，不用等 OnRep。
	 */
	virtual void HandleActorTagChanged() {}
};
