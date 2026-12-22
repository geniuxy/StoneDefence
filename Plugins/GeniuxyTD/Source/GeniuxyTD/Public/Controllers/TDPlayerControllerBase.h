// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Controllers/GePlayerControllerBase.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"
#include "Types/GeEnums.h"
#include "TDPlayerControllerBase.generated.h"

class ATDGameStateBase;
class ATDGridVolume;
class ATDPlayerStateBase;
class ATDTowerBase;
class SWidget;
class UMaterialInterface;
class UTDCardDeckComponent;
class UTDWidgetDebugPanel;
class UTDWidgetGameMain;
class UTDWidgetGameResult;
class UTDWidgetTowerDetail;

/** 选中塔变了（选中 / 取消选中 / 被选中的塔没了）：HUD 塔详情面板绑它 */
DECLARE_MULTICAST_DELEGATE(FOnTDTowerSelectionChanged);

/**
 * TD 的控制器：进 GameAndUI、接管放置流程（Ghost 预览 → 校验 → 扣钱 → 落格）。
 * 卡牌入口在 UTDCardDeckComponent，进放置模式由它调 StartTowerPlacement。
 */
UCLASS()
class GENIUXYTD_API ATDPlayerControllerBase : public AGePlayerControllerBase
{
	GENERATED_BODY()

public:
	ATDPlayerControllerBase();

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	/**********************************************************************/
	/*                              Card Deck                             */
	/**********************************************************************/
public:
	/** 手牌 / 费用 / 冷却都在组件里，数字键和 12.16 的建造入口都走它 */
	UTDCardDeckComponent* GetCardDeck() const { return CardDeck; }

private:
	UPROPERTY(VisibleAnywhere, Category = "TD|Card")
	TObjectPtr<UTDCardDeckComponent> CardDeck;

	/**********************************************************************/
	/*                             HUD Widget                             */
	/**********************************************************************/
public:
	/** 本机的 UMG HUD；只有本地玩家有，数据源由 HUD 自己绑 */
	UTDWidgetGameMain* GetGameWidget() const { return GameWidget; }

	/** 本机的塔详情面板；只有本地玩家有，跟着选中塔显隐 */
	UTDWidgetTowerDetail* GetTowerPanel() const { return TowerPanel; }

private:
	/** 本地玩家才建 HUD（UMG 控件，不走 AHUD） */
	void CreateGameWidget();

	/** 本地玩家才建塔详情面板（和 HUD 分开建，没选中塔时面板自己收起） */
	void CreateTowerPanel();

	/**********************************************************************/
	/*                            Game Result                             */
	/**********************************************************************/
public:
	/** 结算面板的「再来一局」：本地请求服务器重开一局 */
	void RequestRestart();

private:
	/** 本地玩家才建结算面板（胜负出来前自己收起） */
	void CreateGameResultPanel();

	/** 绑 GameState 的结果广播；GameState 晚到时由 PlayerTick 补绑 */
	void TryBindGameState();

	/** 本局结束：收起放置 / 选中，鼠标留给结算面板 */
	void HandleGameResultChanged();

	/** 服务器侧真正重开：清场 + 复位都走 GameMode::RestartMatch */
	UFUNCTION(Server, Reliable)
	void ServerRequestRestart();

	/** 本局是否已结束（GameState 的复制值，客户端也能看） */
	bool IsGameEnded() const;

	/**********************************************************************/
	/*                            Time Control                            */
	/**********************************************************************/
public:
	/** 服务器改了暂停 / 倍速后推给本机（Host 本机也会本地执行）：交给 HUD 刷速度文字 */
	UFUNCTION(Client, Reliable)
	void ClientSetTimeControl(bool bPaused, float Speed);

private:
	/** F9：本地请求服务器切换暂停（暂停时也要能按，绑定时放行暂停期输入） */
	void HandleTogglePause();

	/** F2：本地请求服务器在 1x / 倍速之间切换 */
	void HandleToggleGameSpeed();

	/** 服务器侧真正切暂停（走 GameMode 的权威入口，客户端靠复制跟着停） */
	UFUNCTION(Server, Reliable)
	void ServerTogglePause();

	UFUNCTION(Server, Reliable)
	void ServerToggleGameSpeed();

	/**********************************************************************/
	/*                        Base Damage Feedback                        */
	/**********************************************************************/
private:
	/** 基地掉血：本地发受击 cue（本机和每个客户端各播各的，不复制；镜头震屏由 TDGameplayCue_BaseHit 决定） */
	void HandleBaseDamaged(int32 Damage);

	/**********************************************************************/
	/*                           Placement Flow                           */
	/**********************************************************************/
public:
	/** 按卡进放置模式：光标跟到哪一格，Ghost 就跟到哪，绿 = 可建、红 = 不可建 */
	bool StartTowerPlacement(const FGameplayTag& CardTag);

	void CancelTowerPlacement();

	bool IsPlacingTower() const { return GhostTower != nullptr; }

protected:
	/**
	 * 客户端点确认后唯一要做的事：把「用哪张卡 + 格子」交给服务器。
	 * 校验 / 扣钱 / 生成 / 起冷却全在服务器，客户端等塔和冷却复制回来；服务器上调用会直接本地执行。
	 */
	UFUNCTION(Server, Reliable)
	void ServerRequestPlaceTower(FGameplayTag CardTag, FIntPoint Cell);

private:
	/** 服务器侧真正落塔：生成 → 落格 → 占格；失败返回 nullptr，调用方别扣钱 */
	ATDTowerBase* SpawnTowerOnServer(FGameplayTag TowerTag, const FIntPoint& Cell);

	/**********************************************************************/
	/*                          Tower Selection                           */
	/**********************************************************************/
public:
	/** 当前选中的塔；没选中返回 nullptr */
	ATDTowerBase* GetSelectedTower() const { return SelectedTower.Get(); }

	/** 选中变化（选中 / 取消选中 / 被选中的塔没了）：HUD 塔详情面板绑它，不轮询 */
	FOnTDTowerSelectionChanged OnTowerSelectionChanged;

private:
	void SetSelectedTower(ATDTowerBase* NewTower);

	/** 光标射线打到包围盒的自己那座塔（最近的一个），找不到返回 nullptr */
	ATDTowerBase* FindTowerAtCursor();

	/** 没在放塔时：悬停在可选中塔上就换淡绿色光标，离开就换回系统默认 */
	void UpdateHoverCursor();

	void SetHoverCursorEnabled(bool bEnabled);

	/**********************************************************************/
	/*                            Input & Tick                            */
	/**********************************************************************/
private:
	/** 每帧把 Ghost 吸到光标格并刷新红绿 */
	void UpdatePlacement();

	/** 左键收口：在放塔就确认落塔，否则点自己的塔选中 / 点空处（含别人的塔）取消选中 */
	void HandleLeftClick();

	void HandleConfirmClicked();

	/** 右键 / Esc 收口：在放塔就取消放置，否则取消选中 */
	void HandleCancelInput();

	/** 数字键 1/2/3 = 选第 N 张卡进放置模式（HUD 卡牌栏以后也走同一个入口） */
	void HandleUseCardKey(int32 Index);
	void HandleUseCardOne() { HandleUseCardKey(0); }
	void HandleUseCardTwo() { HandleUseCardKey(1); }
	void HandleUseCardThree() { HandleUseCardKey(2); }

	void SetGhostPlaceable(bool bPlaceable, const FString& Message);

	/**********************************************************************/
	/*                         Dependency Lookup                          */
	/**********************************************************************/
private:
	ATDGridVolume* ResolveGrid();

	/**********************************************************************/
	/*                          Placement Rules                           */
	/**********************************************************************/
private:
	/** 能不能在 Cell 上放；不能就填 OutReason */
	bool EvaluatePlacement(const FIntPoint& Cell, FString& OutReason) const;

	/**********************************************************************/
	/*                         Placement Teardown                         */
	/**********************************************************************/
private:
	void DestroyGhost();

	/** 清放置状态、把网格的悬停高亮还回去；取消和确认落塔共用 */
	void EndPlacementSession();

	/**********************************************************************/
	/*                            Debug Spawn                             */
	/**********************************************************************/
private:
	/** 数字键 4：在路径起点刷一个敌人。12.14 波次系统接管后可以删 */
	void HandleDebugSpawnEnemy();

	/** 刷怪只能在服务器做（客户端 Spawn 的敌人别人看不见），控制器转一手 */
	UFUNCTION(Server, Reliable)
	void ServerSpawnDebugEnemy();

	/** 数字键 5：直接扣基地血，验判负流程（刷满 20 只怪走完太慢） */
	void HandleDebugDamageBase();

	/** 数字键 6：立刻开下一波（提前开波也走这条） */
	void HandleDebugStartWave();

	/** 开波要改的是本局共享状态，服务器才认，所以同样由控制器转一手 */
	UFUNCTION(Server, Reliable)
	void ServerRequestStartWave();

	/**
	 * 扣基地血必须由这个控制器转一手：GameState 没有 owning connection，
	 * 客户端直接对它发 Server RPC 会被丢掉（LogNet: No owning connection）。
	 */
	UFUNCTION(Server, Reliable)
	void ServerDebugDamageBase();

protected:
	/** 调试刷怪刷哪一行：类从 `DT_Actor_Enemy` 按这个 tag 查，默认小兵 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Debug", meta = (Categories = "TD.Enemy"))
	FGameplayTag DebugEnemyTag;

	UPROPERTY(EditDefaultsOnly, Category = "TD|Debug", meta = (ClampMin = "1"))
	int32 DebugBaseDamageAmount = 5;

	/**********************************************************************/
	/*                            Debug Panel                             */
	/**********************************************************************/
private:
	/** 本地玩家才建调试总表面板（F1 开关，默认收起） */
	void CreateDebugPanel();

	/** F1：开关调试总表；打开时重读一次表 */
	void HandleToggleDebugPanel();

protected:
	/** 调试总表面板类：默认纯 C++ 的 UTDWidgetDebugPanel，换 WBP 子类在蓝图里指过来 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Debug")
	TSubclassOf<UTDWidgetDebugPanel> DebugPanelClass;

private:
	/** 本机的调试总表面板（只有本地玩家建） */
	UPROPERTY(Transient)
	TObjectPtr<UTDWidgetDebugPanel> DebugPanel;

	/**********************************************************************/
	/*                               Config                               */
	/**********************************************************************/
protected:
	/** 进 TD 关卡时的输入模式：默认 GameAndUI，鼠标常驻且点 HUD 不吞相机输入 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Input")
	EGeInputMode DefaultInputMode = EGeInputMode::GameAndUI;

	/** Ghost 预览材质：可建 / 不可建。默认指向项目里的 MI_BuildGhost_*（插件引用了项目资产，换项目要改） */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Build")
	TObjectPtr<UMaterialInterface> GhostMaterialValid;

	UPROPERTY(EditDefaultsOnly, Category = "TD|Build")
	TObjectPtr<UMaterialInterface> GhostMaterialInvalid;

	/** HUD 控件类：默认纯 C++ 的 UTDWidgetGameMain，以后要换 WBP 子类在蓝图里指过来 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|UI")
	TSubclassOf<UTDWidgetGameMain> GameWidgetClass;

	/** 塔详情面板类：默认纯 C++ 的 UTDWidgetTowerDetail，换 WBP 子类在蓝图里指过来 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|UI")
	TSubclassOf<UTDWidgetTowerDetail> TowerPanelClass;

	/** 结算面板类：默认纯 C++ 的 UTDWidgetGameResult，蓝图里把 GameResultWidgetClass 指到 BP_Widget_GameResult */
	UPROPERTY(EditDefaultsOnly, Category = "TD|UI")
	TSubclassOf<UTDWidgetGameResult> GameResultWidgetClass;

	/**********************************************************************/
	/*                           Runtime State                            */
	/**********************************************************************/
private:
	UPROPERTY(Transient)
	TObjectPtr<ATDTowerBase> GhostTower;

	UPROPERTY(Transient)
	TObjectPtr<ATDGridVolume> CachedGrid;

	UPROPERTY(Transient)
	FIntPoint GhostCell = FIntPoint::NoneValue;

	UPROPERTY(Transient)
	bool bGhostPlaceable = false;

	/** 当前这次放置是哪张卡开的：确认时按它校验并起冷却，取消时一起清掉 */
	UPROPERTY(Transient)
	FGameplayTag PlacingCardTag;

	/** 上一次打屏的内容：每帧算一次，只有变了才打，免得把日志刷爆 */
	FString LastPlacementMessage;

	/** 本机的 HUD 控件（只有本地玩家建） */
	UPROPERTY(Transient)
	TObjectPtr<UTDWidgetGameMain> GameWidget;

	/** 本机的塔详情面板（只有本地玩家建） */
	UPROPERTY(Transient)
	TObjectPtr<UTDWidgetTowerDetail> TowerPanel;

	/** 本机的结算面板（只有本地玩家建） */
	UPROPERTY(Transient)
	TObjectPtr<UTDWidgetGameResult> GameResultPanel;

	/** 绑了结果广播的那份 GameState：晚到 / 换了就重绑 */
	TWeakObjectPtr<ATDGameStateBase> BoundGameState;

	/** 当前选中的塔：点塔选中，点空处 / 右键 / Esc / 开建造都清掉 */
	UPROPERTY(Transient)
	TWeakObjectPtr<ATDTowerBase> SelectedTower;

	/** 悬停可选中塔时的淡绿色光标（Slate 控件，第一次用时建） */
	TSharedPtr<SWidget> HoverCursorWidget;

	bool bHoveringSelectableTower = false;
};
