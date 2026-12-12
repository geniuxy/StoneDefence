// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/TDActorBase.h"
#include "GameplayTagContainer.h"
#include "Types/TDTowerDef.h"
#include "TDTowerBase.generated.h"

class ATDGridVolume;
class ATDPathSpline;
class ATDPlayerStateBase;
class UAnimationAsset;
class UGeAbilitySystemComponent;
class UGeAttributeSetBase;
class UMaterialInterface;
class USceneComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;

/**
 * 塔的公共根：塔身与武器装配、格子落位、索敌、转头、调试射程圈。
 * 会射投射物的塔从 `ATDProjectileTower` 派生（它多一个出膛点）；不打飞行物的塔（地刺 / 光环 / 瞬时射线 / 近战）直接挂这一层。
 *
 * 打法（索敌策略 / 开火事件 / 炮口插槽）不写在类里：塔只配一个 `TowerTag`，BeginPlay 时去
 * `DT_Actor_Tower` 里按 tag 取行套用（见 `ApplyTowerDef`），改数值不用编译、不用改蓝图。
 *
 * 开火是「发事件，让 GAS 判」：塔只发自己的 `AttackEventTag`（默认 `Ge.Event.Shoot`），冷却由 GA 的 CooldownGE 管
 * （时长 = 属性集的 AttackInterval）。塔里不另存一份开火计时器，两份必然对不上。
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

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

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
	 * 进 Ghost 预览：关碰撞、停索敌与转头、关复制。
	 * 真塔由服务器 Spawn，Ghost 只是本地预览、用完直接销毁，没有「转回真身」这条路。
	 */
	void EnterGhostMode();

	/** 换幽灵材质（可建 / 不可建两个实例由控制器切） */
	void SetGhostMaterial(UMaterialInterface* InMaterial);

	/**********************************************************************/
	/*                             Targeting                              */
	/**********************************************************************/
public:
	/** 扫一遍射程内的目标，按 TargetingStrategy 挑一个，找不到就清空；外部一般不用直接调 */
	void FindTarget();

	/** 目标被杀 / 走出射程就丢掉，并让下一次 Tick 立刻重扫 */
	void ValidateCurrentTarget();

	/** 目标还在不在射程内（连销毁一起判） */
	bool IsWithinRange(const AActor* Target) const;

	/** 整塔转 yaw 朝向目标，塔身和武器会一起转 */
	void FaceTarget(float DeltaSeconds);

private:
	/** 「最前」的度量：离终点还剩多少路程（cm），越小越靠前 */
	float GetRemainingPathDistance(const AActor* Candidate) const;

	/** 目标没挂路径组件（调试假人）时拿它估终点；单路径 demo 直接找关卡里那条 */
	ATDPathSpline* ResolveTargetingPath() const;

	/**********************************************************************/
	/*                               Firing                               */
	/**********************************************************************/
private:
	/** 发一次「该打了」：能不能真打出去交给 GA 的冷却，这里不判间隔 */
	void TryFire();

	/**********************************************************************/
	/*                              Tower Def                             */
	/**********************************************************************/
protected:
	/** 子类接这一条来套用自己独有的字段（投射物塔才有的炮口插槽） */
	virtual void ApplyTowerDefValues(const FTDTowerDef& TowerDef);

private:
	/** BeginPlay 里按 TowerTag 取表并套用；取不到就保留下面的 C++ 默认值（表还没建也能进 PIE） */
	void ApplyTowerDef();

	/** 索敌策略：表里覆盖，默认「最前」 */
	ETDTargetingStrategy TargetingStrategy = ETDTargetingStrategy::FrontMost;

	/** 没有目标时的索敌间隔（秒）：表里覆盖；每帧全量扫 Actor 太浪费 */
	float TargetScanInterval = 0.2f;

	/** 开火事件：表里覆盖，默认射击；「谁接」由 PA 授予的能力定，塔不认识 GA 类 */
	FGameplayTag AttackEventTag = EventTags::Ge_Event_Shoot;

	/**********************************************************************/
	/*                            Data Access                             */
	/**********************************************************************/
public:
	FORCEINLINE bool IsGhost() const { return bGhost; }
	FORCEINLINE AActor* GetCurrentTarget() const { return CurrentTarget.Get(); }
	FORCEINLINE FIntPoint GetPlacementCell() const { return PlacementCell; }

	/** 造这座塔的玩家：赏金按击杀者归属，以后升级/出售鉴权也能用（塔的 Owner 就是造它的控制器） */
	ATDPlayerStateBase* GetOwnerPlayerState() const;

	/** 造价读基础属性表的 `BaseGold`（按类精确匹配）：客户端也能算，不依赖 ASC 初始化。实塔还没生成时问 CDO */
	int32 GetCostOfClass() const;

	float GetAttackRange() const;
	float GetAttackInterval() const;
	float GetTurnSpeed() const;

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
	UPROPERTY(Replicated, EditAnywhere, Category = "TD|Tower")
	FIntPoint PlacementCell = FIntPoint::NoneValue;

	/** 塔的身份：`DT_Actor_Tower` 的行键。塔类只配这一个，其余打法全在表里 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Tower", meta = (Categories = "TD.Tower"))
	FGameplayTag TowerTag;

	UPROPERTY(EditAnywhere, Category = "TD|Debug")
	bool bDrawDebugRange = true;

	/**********************************************************************/
	/*                           Runtime State                            */
	/**********************************************************************/
private:
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> CurrentTarget;

	UPROPERTY(Transient)
	bool bGhost = false;

	UPROPERTY(Transient)
	bool bOccupationRegistered = false;

	/** 距下次索敌还剩多久 */
	float ScanCooldown = 0.f;

	/** 「最前」用的路径：第一次索敌时找一次，之后复用（弱引用，路径没了会自己重找） */
	mutable TWeakObjectPtr<ATDPathSpline> TargetingPath;

	/** 高台在各自的 BeginPlay 里登记，第一次 Tick 时台面高度才齐 */
	bool bPendingSnap = false;
};
