// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Controllers/GePlayerControllerBase.h"
#include "Types/GeEnums.h"
#include "TDPlayerControllerBase.generated.h"

/**
 * 
 */
UCLASS()
class GENIUXYTD_API ATDPlayerControllerBase : public AGePlayerControllerBase
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;

protected:
	/** 进 TD 关卡时的输入模式：默认 GameAndUI，鼠标常驻且点 HUD 不吞相机输入 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Input")
	ESdInputMode DefaultInputMode = ESdInputMode::GameAndUI;
};
