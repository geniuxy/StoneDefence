// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "GeGameStateBase.generated.h"

/**
 * GameState 公共根：项目与插件的 GameState 都从这里派生。
 * 继承的是 AGameState（不是 AGameStateBase），和 AGeGameModeBase 派生 AGameMode 配对：
 * AGameMode 只把 MatchState 推给 AGameState 的子类，混用 AGameStateBase 引擎会直接报不兼容。
 */
UCLASS(Abstract)
class GENIUXYCOMMON_API AGeGameStateBase : public AGameState
{
	GENERATED_BODY()
};
