// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Controllers/GePlayerControllerBase.h"
#include "Templates/SubclassOf.h"
#include "Types/GeEnums.h"
#include "TDPlayerControllerBase.generated.h"

class ATDGridVolume;
class ATDEnemyBase;
class ATDPlayerStateBase;
class ATDTowerBase;
class UMaterialInterface;

/**
 * TD 的控制器：进 GameAndUI、接管放置流程（Ghost 预览 → 校验 → 扣钱 → 落格）。
 * 12.15 卡牌做好后由卡牌调 StartTowerPlacement，这里不用改。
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
	/*                           Placement Flow                           */
	/**********************************************************************/
public:
	/**
	 * 进放置模式：光标跟到哪一格，Ghost 就跟到哪，绿 = 可建、红 = 不可建。
	 * VisualTemplate 用来把装配抄给 Ghost —— 塔的网格配在关卡实例上（类默认值是空的）时必须给，
	 * 否则 Ghost 是隐形的。
	 */
	UFUNCTION(BlueprintCallable, Category = "TD|Build")
	bool StartTowerPlacement(TSubclassOf<ATDTowerBase> TowerClass, const ATDTowerBase* VisualTemplate = nullptr);

	UFUNCTION(BlueprintCallable, Category = "TD|Build")
	void CancelTowerPlacement();

	UFUNCTION(BlueprintPure, Category = "TD|Build")
	bool IsPlacingTower() const { return GhostTower != nullptr; }

	/**********************************************************************/
	/*                            Input & Tick                            */
	/**********************************************************************/
private:
	/** 每帧把 Ghost 吸到光标格并刷新红绿 */
	void UpdatePlacement();

	void HandleConfirmClicked();

	/** 调试入口：数字键 1/2/3 直接进放置模式，12.15 之后由卡牌取代 */
	void HandleDebugPlaceKey(int32 Index);
	void HandleDebugPlaceOne() { HandleDebugPlaceKey(0); }
	void HandleDebugPlaceTwo() { HandleDebugPlaceKey(1); }
	void HandleDebugPlaceThree() { HandleDebugPlaceKey(2); }

	void SetGhostPlaceable(bool bPlaceable, const FString& Message);

	/**********************************************************************/
	/*                         Dependency Lookup                          */
	/**********************************************************************/
private:
	ATDGridVolume* ResolveGrid();
	ATDPlayerStateBase* GetTDPlayerState() const;

	/** 关卡里已经摆好的一座真塔（拿来当调试放置的类和装配模板） */
	ATDTowerBase* FindPlacedTower() const;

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

	/** 数字键 5：打最近的敌人一发，验「伤害 → 死亡 → 掉钱」；12.11 有投射物后删 */
	void HandleDebugDamageEnemy();

	/** 数字键 6：直接扣基地血，验判负流程（刷满 20 只怪走完太慢） */
	void HandleDebugDamageBase();

protected:
	/** 调试刷怪用的敌人类；留空就直接 Spawn C++ 的 ATDEnemyBase */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Debug")
	TSubclassOf<ATDEnemyBase> DebugEnemyClass;

	UPROPERTY(EditDefaultsOnly, Category = "TD|Debug", meta = (ClampMin = "1.0"))
	float DebugDamageAmount = 25.f;

	UPROPERTY(EditDefaultsOnly, Category = "TD|Debug", meta = (ClampMin = "1"))
	int32 DebugBaseDamageAmount = 5;

	/**********************************************************************/
	/*                               Config                               */
	/**********************************************************************/
protected:
	/** 进 TD 关卡时的输入模式：默认 GameAndUI，鼠标常驻且点 HUD 不吞相机输入 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Input")
	ESdInputMode DefaultInputMode = ESdInputMode::GameAndUI;

	/** 调试用塔类，对应数字键 1/2/3 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Build")
	TArray<TSubclassOf<ATDTowerBase>> DebugTowerClasses;

	/** Ghost 预览材质：可建 / 不可建。默认指向项目里的 MI_BuildGhost_*（插件引用了项目资产，换项目要改） */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Build")
	TObjectPtr<UMaterialInterface> GhostMaterialValid;

	UPROPERTY(EditDefaultsOnly, Category = "TD|Build")
	TObjectPtr<UMaterialInterface> GhostMaterialInvalid;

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

	/** 上一次打屏的内容：每帧算一次，只有变了才打，免得把日志刷爆 */
	FString LastPlacementMessage;
};
