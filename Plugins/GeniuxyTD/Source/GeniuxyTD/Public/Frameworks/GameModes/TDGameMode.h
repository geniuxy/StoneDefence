// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Frameworks/GameStates/TDGameStateBase.h"
#include "GameModes/GeGameModeBase.h"
#include "TDGameMode.generated.h"

/**
 * TD 关卡的 GameMode：默认 Pawn 换成俯视相机。
 * 关卡 World Settings 里直接选它（或蓝图子类）即可，不用在关卡里再摆一个相机 Pawn 靠 Auto Possess 抢控制权。
 * 一局的胜负流程也挂在这里：基地血是 GameState 的，判负是这一局的规则。
 */
UCLASS()
class GENIUXYTD_API ATDGameMode : public AGeGameModeBase
{
	GENERATED_BODY()

public:
	ATDGameMode();

protected:
	virtual void BeginPlay() override;

	/**********************************************************************/
	/*                            Base Health                             */
	/**********************************************************************/
private:
	void HandleBaseHealthChanged(int32 NewBaseHealth);

	/**********************************************************************/
	/*                            Game Result                             */
	/**********************************************************************/
public:
	/** 基地被打空 / 最后一波清完后的本局结束标记：调试刷怪、后续波次出兵都要先看它 */
	bool IsGameOver() const { return bGameOver; }

	/** 一局结束（服务器）：只认第一次，写 GameState 的结果镜像并停掉波次推进 */
	void EndGame(ETDGameResult Result);

	/** 重开一局（服务器）：清场 + 复位金币 / 基地血 / 波次 / 卡牌冷却，不用重建关卡 */
	void RestartMatch();

private:
	/** 波次镜像转 Victory：判胜的唯一入口，波次子系统只管推进 */
	void HandleWaveMirrorChanged();

	bool bGameOver = false;
};
