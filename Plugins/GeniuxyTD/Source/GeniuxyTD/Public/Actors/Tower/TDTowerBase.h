// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/TDActorBase.h"
#include "TDTowerBase.generated.h"

class ATDGridVolume;
class UAnimationAsset;
class UGeAbilitySystemComponent;
class UGeAttributeSetBase;
class UMaterialInterface;
class USceneComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;

/**
 * 塔的公共根：塔身与武器装配、格子落位、索敌、转头、调试射程圈。
 * 哪种塔靠子类和蓝图数据区分（法师塔只是把武器换成握在手里）。
 */
UCLASS(Abstract)
class GENIUXYTD_API ATDTowerBase : public ATDActorBase
{
	GENERATED_BODY()

public:
	ATDTowerBase();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	/**********************************************************************/
	/*                             Placement                              */
	/**********************************************************************/
public:
	/** 吸附到某一格的格中心 + 台面高度，顺带记下自己是哪一格 */
	void SnapToCell(const FIntPoint& InCell);

	/** 真塔占格；Ghost 和还没落位的塔调用都是空操作。EndPlay 里会自动释放 */
	void RegisterOccupation();
	void ReleaseOccupation();

	/** 取网格：没手填就自己找关卡里那一个，找不到返回 nullptr */
	ATDGridVolume* ResolveGrid();

	/**********************************************************************/
	/*                           Ghost Preview                            */
	/**********************************************************************/
public:
	/**
	 * Ghost 预览：关碰撞、停索敌与转头、换成幽灵材质。
	 * 放置确认时切回 false 就是真塔，不用销毁重 Spawn，视觉上也不会闪一下。
	 */
	void SetGhostMode(bool bInGhost);

	/** 换幽灵材质（可建 / 不可建两个实例由控制器切）；传 nullptr 就是还原真身 */
	void SetGhostMaterial(UMaterialInterface* InMaterial);

	/**
	 * 从另一座塔抄视觉装配（塔身 / 武器 / 待机动画）。
	 * Ghost 要用：手工摆进关卡的塔是把网格配在实例上的，光靠类默认值复现不出来。
	 */
	void CopyVisualAssemblyFrom(const ATDTowerBase* Source);

	/**********************************************************************/
	/*                             Targeting                              */
	/**********************************************************************/
public:
	/** 扫一遍射程内最近的可索敌目标，找不到就清空；外部一般不用直接调 */
	UFUNCTION(BlueprintCallable, Category = "TD|Tower")
	void FindTarget();

	/** 目标被杀 / 走出射程就丢掉，并让下一次 Tick 立刻重扫 */
	void ValidateCurrentTarget();

	/** 目标还在不在射程内（连销毁一起判） */
	bool IsWithinRange(const AActor* Target) const;

	/** 整塔转 yaw 朝向目标，塔身和武器会一起转 */
	void FaceTarget(float DeltaSeconds);

	/**********************************************************************/
	/*                               Firing                               */
	/**********************************************************************/
private:
	/** 临时直伤：冷却到了直接扣目标血。12.11 换成生成投射物时整段删掉 */
	void TryFire(float DeltaSeconds);

	/**********************************************************************/
	/*                            Data Access                             */
	/**********************************************************************/
public:
	FORCEINLINE bool IsGhost() const { return bGhost; }
	FORCEINLINE AActor* GetCurrentTarget() const { return CurrentTarget.Get(); }
	FORCEINLINE FIntPoint GetPlacementCell() const { return PlacementCell; }
	FORCEINLINE int32 GetCost() const { return Cost; }
	FORCEINLINE float GetRange() const { return Range; }

	/**********************************************************************/
	/*                            Presentation                            */
	/**********************************************************************/
private:
	/** 塔不需要 AnimBP，单节点循环播一条 Idle 就不会 T-Pose */
	void StartIdleAnimation();

	void DrawDebugRange() const;

	/**********************************************************************/
	/*                              GAS Setup                             */
	/**********************************************************************/
protected:
	/**
	 * 塔也挂 ASC：伤害 GE 必须由**来源**的 ASC 造 spec，MMC 才抓得到塔的 AttackDamage。
	 * 塔不是 Character，所以 ActorInfo 的 owner / avatar 都是自己。
	 */
	UPROPERTY(VisibleAnywhere, Category = "TD|GAS")
	TObjectPtr<UGeAbilitySystemComponent> AbilitySystemComp;

	UPROPERTY(VisibleAnywhere, Category = "TD|GAS")
	TObjectPtr<UGeAttributeSetBase> AttributeSet;

	/**********************************************************************/
	/*                        Components & Tuning                         */
	/**********************************************************************/
protected:
	/** 子类构造要往这里挂东西，所以是 protected 不是 private */
	UPROPERTY(VisibleAnywhere, Category = "TD|Tower")
	TObjectPtr<USceneComponent> Root;

	/** 塔身：巫师骨骼网格（UE4 Mannequin 骨架） */
	UPROPERTY(VisibleAnywhere, Category = "TD|Tower")
	TObjectPtr<USkeletalMeshComponent> BodyMesh;

	/** 武器 / 炮管：默认焊在塔身上，法师塔会改挂到 body 的手部插槽 */
	UPROPERTY(VisibleAnywhere, Category = "TD|Tower")
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

	/** 待机动画：塔不需要 AnimBP，播这一条就站着。EditAnywhere 才能在关卡实例上直接配，省掉建蓝图才能试 */
	UPROPERTY(EditAnywhere, Category = "TD|Tower")
	TObjectPtr<UAnimationAsset> IdleAnimation;

	UPROPERTY(EditInstanceOnly, Category = "TD|Tower")
	TObjectPtr<ATDGridVolume> Grid;

	/** 占的格子；NoneValue 表示还没落位，不吸附也不画射程 */
	UPROPERTY(EditAnywhere, Category = "TD|Tower")
	FIntPoint PlacementCell = FIntPoint::NoneValue;

	UPROPERTY(EditAnywhere, Category = "TD|Tower", meta = (ClampMin = "0"))
	int32 Cost = 50;

	UPROPERTY(EditAnywhere, Category = "TD|Tower", meta = (ClampMin = "0.0"))
	float Range = 600.f;

	UPROPERTY(EditAnywhere, Category = "TD|Tower", meta = (ClampMin = "0.01"))
	float FireInterval = 1.f;

	UPROPERTY(EditAnywhere, Category = "TD|Tower", meta = (ClampMin = "0.0"))
	float Damage = 10.f;

	/** 转头速度（度/秒） */
	UPROPERTY(EditAnywhere, Category = "TD|Tower", meta = (ClampMin = "0.0"))
	float TurnSpeed = 360.f;

	/** 没有目标时的索敌间隔（秒）：每帧全量扫 Actor 太浪费 */
	UPROPERTY(EditAnywhere, Category = "TD|Tower", meta = (ClampMin = "0.01"))
	float TargetScanInterval = 0.2f;

	UPROPERTY(EditAnywhere, Category = "TD|Debug")
	bool bDrawDebugRange = true;

	/**********************************************************************/
	/*                           Runtime State                            */
	/**********************************************************************/
private:
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> CurrentTarget;

	/** Ghost 材质换上去之前的原材质，切回真身时还原 */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInterface>> SavedBodyMaterials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInterface>> SavedWeaponMaterials;

	UPROPERTY(Transient)
	bool bGhost = false;

	UPROPERTY(Transient)
	bool bOccupationRegistered = false;

	/** 距下次索敌还剩多久 */
	float ScanCooldown = 0.f;

	/** 距下次开火还剩多久（12.11 接投射物后跟着投掷物走） */
	float FireCooldown = 0.f;

	/** 高台在各自的 BeginPlay 里登记，第一次 Tick 时台面高度才齐 */
	bool bPendingSnap = false;
};
