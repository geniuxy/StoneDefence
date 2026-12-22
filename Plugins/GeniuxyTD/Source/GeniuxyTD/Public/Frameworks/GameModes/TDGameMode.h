// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Frameworks/GameStates/TDGameStateBase.h"
#include "GameModes/GeGameModeBase.h"
#include "TDGameMode.generated.h"

class APlayerController;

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
	/** 一局结束（服务器）：只认第一次，写 GameState 的结果镜像并停掉波次推进 */
	void EndGame(ETDGameResult Result);

	/** 重开一局（服务器）：清场 + 复位金币 / 基地血 / 波次 / 卡牌冷却，不用重建关卡 */
	void RestartMatch();

private:
	/** 波次镜像转 Victory：判胜的唯一入口，波次子系统只管推进 */
	void HandleWaveMirrorChanged();

	/**********************************************************************/
	/*                            Time Control                            */
	/**********************************************************************/
public:
	/** F9 切换暂停（服务器，客户端经自家控制器 RPC 过来）：暂停走引擎的 PauserPlayerState，客户端靠复制暂停 */
	void TogglePauseOnServer(APlayerController* Requester);

	/** F2 在 1x 和配置里的倍速之间切换（服务器，写 WorldSettings 的 TimeDilation，客户端靠复制生效） */
	void ToggleGameSpeedOnServer();

private:
	/** 写 WorldSettings 的时间膨胀并强制同步（TimeDilation 是复制属性） */
	void ApplyGameSpeedOnServer(float Speed);

	/** 一局结束 / 重开：解暂停、倍速回 1x（服务器） */
	void ResetTimeControlOnServer();

	/** 把 WorldSettings 上当前的暂停 / 倍速推给每个控制器（HUD 刷速度文字用，不靠客户端轮询） */
	void NotifyTimeControlChangedOnServer();
};
