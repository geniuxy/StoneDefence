// Some copyright should be here...

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Character.h"
#include "Interfaces/GeActorIdentity.h"
#include "Types/GeniuxyCommonMacro.h"
#include "GeCharacterBase.generated.h"

/**
 * Character 公共根：项目侧（SdCharacterBase）与插件侧（TDCharacterBase）都从这里派生。
 * 不创建任何组件——Common 不能依赖 Animation/GAS，装配留在各自宿主层。
 */
UCLASS(Abstract)
class GENIUXYCOMMON_API AGeCharacterBase : public ACharacter, public IGeActorIdentity
{
	GENERATED_BODY()

public:
	AGeCharacterBase(const FObjectInitializer& ObjectInitializer);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 暂停状态复制的这一帧按当前暂停状态补拦（同 AGeActorBase::TickActor） */
	virtual void TickActor(float DeltaSeconds, ELevelTick TickType, FActorTickFunction& ThisTickFunction) override;

	/** 身份 tag：属性表这类按 tag 认人的查询走接口拿 */
	virtual FGameplayTag GetIdentityTag() const override { return CharacterTag; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void ServerSideInit();
	virtual void ClientSideInit();

	/**
	 * 要复制：服务器可以在 Spawn 时改它（换英雄就是这么干的），而客户端 `BeginPlay` 的
	 * `InitCharacterDef` 也拿它查定义资源 —— 不复制的话客户端拿到的是蓝图默认值
	 */
	UPROPERTY(EditDefaultsOnly, Replicated)
	FGameplayTag CharacterTag;

public:
	DATA_ACCESSOR(FGameplayTag, CharacterTag)
	
	/**********************************************************************/
	/*                               GAS                                  */
	/**********************************************************************/
protected:
	virtual void BindGASChangeDelegates();
	virtual void UnBindGASChangeDelegates();

	/**********************************************************************/
	/*                             Network                                */
	/**********************************************************************/
protected:
	UPROPERTY(EditDefaultsOnly, Category="Net")
	bool bDebugNetworkInfo = false;

	virtual void GetNetworkDebugInfo();
};
