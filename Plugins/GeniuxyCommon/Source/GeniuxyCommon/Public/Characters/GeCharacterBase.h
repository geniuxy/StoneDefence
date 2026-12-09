// Some copyright should be here...

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GeCharacterBase.generated.h"

/**
 * Character 公共根：项目侧（SdCharacterBase）与插件侧（TDCharacterBase）都从这里派生。
 * 不创建任何组件——Common 不能依赖 Animation/GAS，装配留在各自宿主层。
 */
UCLASS(Abstract)
class GENIUXYCOMMON_API AGeCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	AGeCharacterBase(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void ServerSideInit();
	virtual void ClientSideInit();
	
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
