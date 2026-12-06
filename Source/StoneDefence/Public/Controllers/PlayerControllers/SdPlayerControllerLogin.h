// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Controllers/GePlayerControllerBase.h"
#include "SdPlayerControllerLogin.generated.h"

class USdWidgetLoginMain;
/**
 * 
 */
UCLASS()
class STONEDEFENCE_API ASdPlayerControllerLogin : public AGePlayerControllerBase
{
	GENERATED_BODY()

public:
	ASdPlayerControllerLogin();

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TSubclassOf<USdWidgetLoginMain> LoginMainClass;
	UPROPERTY()
	USdWidgetLoginMain* LoginMain = nullptr;
};
