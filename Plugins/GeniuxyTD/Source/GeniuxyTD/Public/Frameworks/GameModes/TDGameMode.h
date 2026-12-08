// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameModes/GeGameModeBase.h"
#include "TDGameMode.generated.h"

/**
 * TD 关卡的 GameMode：默认 Pawn 换成俯视相机。
 * 关卡 World Settings 里直接选它（或蓝图子类）即可，不用在关卡里再摆一个相机 Pawn 靠 Auto Possess 抢控制权。
 * 一局的胜负流程也挂在这里：基地血是 PlayerState 的，判负是这一局的规则。
 */
UCLASS()
class GENIUXYTD_API ATDGameMode : public AGeGameModeBase
{
	GENERATED_BODY()

public:
	ATDGameMode();

	/** PlayerState 要到登录后才有，绑定基地血委托只能放这里，不能放 BeginPlay */
	virtual void PostLogin(APlayerController* NewPlayer) override;

	/** 基地被打空后为 true：调试刷怪、后续波次出兵都要先看它 */
	UFUNCTION(BlueprintPure, Category = "TD|Game")
	bool IsGameOver() const { return bGameOver; }

	/**********************************************************************/
	/*                            Base Health                             */
	/**********************************************************************/
private:
	UFUNCTION()
	void HandleBaseHealthChanged(int32 NewBaseHealth);

	bool bGameOver = false;
};
