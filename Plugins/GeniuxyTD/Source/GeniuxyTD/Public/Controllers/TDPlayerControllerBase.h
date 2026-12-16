// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Controllers/GePlayerControllerBase.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"
#include "Types/GeEnums.h"
#include "TDPlayerControllerBase.generated.h"

class ATDGridVolume;
class ATDPlayerStateBase;
class ATDTowerBase;
class UMaterialInterface;
class UTDCardDeckComponent;
class UTDWidgetGameMain;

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

private:
	/** 本地玩家才建 HUD（UMG 控件，不走 AHUD） */
	void CreateGameWidget();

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
	/*                            Input & Tick                            */
	/**********************************************************************/
private:
	/** 每帧把 Ghost 吸到光标格并刷新红绿 */
	void UpdatePlacement();

	void HandleConfirmClicked();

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

	/** 数字键 6：立刻开下一波（12.20 的「提前开波」将来也走这条） */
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
	/*                               Config                               */
	/**********************************************************************/
protected:
	/** 进 TD 关卡时的输入模式：默认 GameAndUI，鼠标常驻且点 HUD 不吞相机输入 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Input")
	ESdInputMode DefaultInputMode = ESdInputMode::GameAndUI;

	/** Ghost 预览材质：可建 / 不可建。默认指向项目里的 MI_BuildGhost_*（插件引用了项目资产，换项目要改） */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Build")
	TObjectPtr<UMaterialInterface> GhostMaterialValid;

	UPROPERTY(EditDefaultsOnly, Category = "TD|Build")
	TObjectPtr<UMaterialInterface> GhostMaterialInvalid;

	/** HUD 控件类：默认纯 C++ 的 UTDWidgetGameMain，以后要换 WBP 子类在蓝图里指过来 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|UI")
	TSubclassOf<UTDWidgetGameMain> GameWidgetClass;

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
};
