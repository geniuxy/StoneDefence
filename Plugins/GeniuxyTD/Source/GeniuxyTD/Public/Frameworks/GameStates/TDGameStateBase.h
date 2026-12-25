// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DeveloperSettings/TDGameSettings.h"
#include "GameStates/GeGameStateBase.h"
#include "Types/TDWaveDef.h"
#include "TDGameStateBase.generated.h"

/** 基地血变化广播：HUD / 失败判定绑这个 */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnTDBaseHealthChanged, int32 /* NewBaseHealth */);

/** 基地受击广播（掉血时触发，参数是本次扣了多少）：HUD 闪红 / 相机震屏绑它 */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnTDBaseDamaged, int32 /* Damage */);

/** 波次镜像变化广播：HUD 绑它刷「第 3 / 10 波」，不用轮询 */
DECLARE_MULTICAST_DELEGATE(FOnTDWaveMirrorChanged);

/** 本局结果：None = 进行中；一局结束只写一次（判胜 / 判负都在服务器 GameMode） */
UENUM()
enum class ETDGameResult : uint8
{
	None UMETA(DisplayName = "进行中"),
	Victory UMETA(DisplayName = "胜利"),
	Defeat UMETA(DisplayName = "失败"),
};

/** 本局结果变化广播：结算面板 / 控制器绑它，不用轮询 */
DECLARE_MULTICAST_DELEGATE(FOnTDGameResultChanged);

/**
 * 
 */
UCLASS()
class GENIUXYTD_API ATDGameStateBase : public AGeGameStateBase
{
	GENERATED_BODY()

public:
	ATDGameStateBase();
	
protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	/**********************************************************************/
	/*                            Base Health                             */
	/**********************************************************************/
public:
	/** 设回满血并广播；重开一局时和 ServerResetGold 一起调。Server RPC */
	UFUNCTION(Server, Reliable)
	void ServerResetBaseHealth();

	/**
	 * 扣基地血的唯一入口。Server RPC：客户端调会发到服务器，服务器上调就直接执行实现；
	 * 判负在服务器（GameMode 客户端不存在）。
	 */
	UFUNCTION(Server, Reliable)
	void ServerApplyBaseDamage(int32 Amount);

	int32 GetBaseHealth() const { return BaseHealth; }

	/** 基地血上限在 UTDGameSettings（Project Settings → Game → TD Game） */
	int32 GetMaxBaseHealth() const { return GetDefault<UTDGameSettings>()->MaxBaseHealth; }

	/** 只在 C++ 里绑（AddUObject）；要给蓝图绑再换回 Dynamic + UFUNCTION */
	FOnTDBaseHealthChanged OnBaseHealthChanged;

	/** 只在掉血时触发（重开一局回满血不触发）：受击反馈绑它 */
	FOnTDBaseDamaged OnBaseDamaged;

protected:
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_BaseHealth, Category = "TD|Base")
	int32 BaseHealth = 0;

	/** 上一次的基地血：客户端 OnRep 里靠它算出这次掉了多少（服务器 SetBaseHealth 同步更新） */
	int32 LastBaseHealth = 0;

	/** 唯一的写入口：夹进 [0, MaxBaseHealth]，变化了才广播。只在服务器调 */
	void SetBaseHealth(int32 InBaseHealth);

	UFUNCTION()
	void OnRep_BaseHealth();

	/**********************************************************************/
	/*                            Wave Mirror                             */
	/**********************************************************************/
public:
	/** 波次子系统（服务器）把当前波号 / 状态同步过来；客户端只走复制，别调它 */
	void SyncWaveInfoOnServer(int32 InWaveIndex, ETDWaveState InState);

	int32 GetCurrentWaveIndex() const { return WaveInfo.WaveIndex; }

	ETDWaveState GetWaveState() const { return WaveInfo.State; }

	FOnTDWaveMirrorChanged OnWaveMirrorChanged;

protected:
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_WaveInfo, Category = "TD|Wave")
	FTDWaveInfo WaveInfo;

	UFUNCTION()
	void OnRep_WaveInfo();

	/** 波次镜像变成「新一波出兵中」时本机播一次开波音：服务器走 Sync、客户端走 OnRep，两端各自播 */
	void PlayWaveStartSoundIfNeeded();

	/** 上一波播过开波音的波号：同号不重复播，重开一局（波号回 0）时清掉 */
	int32 LastSoundedWaveIndex = 0;

	/**********************************************************************/
	/*                            Game Result                             */
	/**********************************************************************/
public:
	/** 本局已结束（胜或负）：金币收入、放塔、开波都不再推进 */
	bool IsGameEnded() const { return GameResult != ETDGameResult::None; }

	ETDGameResult GetGameResult() const { return GameResult; }

	/** 一局结束的唯一写入口（服务器调）：只认第一次，之后重复调用忽略 */
	void SetGameResultOnServer(ETDGameResult InResult);

	/** 重开一局：结果回到 None 并广播（服务器调） */
	void ResetGameResultOnServer();

	/** 只在 C++ 里绑（AddUObject）；要给蓝图绑再换回 Dynamic + UFUNCTION */
	FOnTDGameResultChanged OnGameResultChanged;

protected:
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_GameResult, Category = "TD|Game")
	ETDGameResult GameResult = ETDGameResult::None;

	UFUNCTION()
	void OnRep_GameResult();
};
