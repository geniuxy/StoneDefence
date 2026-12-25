// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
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

	/** 一波清完（场上存活敌人清零、进波间等待）时顿一下帧：压 TimeDilation 一小段真实时间，客户端靠复制一起顿 */
	void PlayClearHitStopOnServer();

private:
	/** 写倍速并落到 WorldSettings（顿帧中只记倍速、不改当前膨胀） */
	void ApplyGameSpeedOnServer(float Speed);

	/** 把「该用的膨胀」写到 WorldSettings 并强制同步：顿帧中写 ClearHitStopTimeDilation，否则写 BaseGameSpeed */
	void ApplyTimeDilationOnServer();

	/** 顿帧到点：清标记并恢复 BaseGameSpeed */
	void EndClearHitStopOnServer();

	/** 一局结束 / 重开：解暂停、取消顿帧、倍速回 1x（服务器） */
	void ResetTimeControlOnServer();

	/** 玩家选的倍速（F2）：顿帧期间 TimeDilation 临时变小，恢复时不能用 WorldSettings 上那个值 */
	float BaseGameSpeed = 1.f;

	/** 顿帧是否进行中 */
	bool bClearHitStopActive = false;

	/** 挂着的顿帧恢复回调（核心 Ticker，按真实时间到点）：重新触发 / Reset 前要先摘掉，别让旧回调提前结束新顿帧 */
	FTSTicker::FDelegateHandle ClearHitStopTickerHandle;
};
