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
class UBoxComponent;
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
 * 装配与打法（外观 / 开火事件 / 能力 / 索敌策略 / 炮口插槽）不写在类里：塔只认一个 `ActorTag`（基类上的身份 tag），
 * 生成方在 `FinishSpawning` 之前调 `SetupFromTowerDef` 去 `DT_Actor_Tower` 取行套用；客户端复制来的塔在 `BeginPlay` 补套一次。
 * 改表就能换外观和能力，不用编译、不用改蓝图。
 *
 * 开火是「发事件，让 GAS 判」：塔按表里的 `AttackEventTags` 逐个发（一塔可多能力），冷却由各 GA 的 CooldownGE 管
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

protected:
	/** 每次攻击发的事件（可多个 = 一塔多能力）：表里覆盖, 没配就不触发Fire */
	FGameplayTagContainer TriggerFireEventTags;

	/**********************************************************************/
	/*                              Tower Def                             */
	/**********************************************************************/
public:
	/**
	 * 生成方在 `FinishSpawning` 之前调：先认领身份 tag，再按 tag 把外观 / 开火事件 / 能力一次套好。
	 * 放生成阶段而不是 BeginPlay：套表要早于 GAS 初始化（属性表按 tag 认行），也要早于 Ghost 材质的覆盖。
	 */
	void SetupFromTowerDef(FGameplayTag InTowerTag);

protected:
	/** 子类接这一条来套用自己独有的字段（投射物塔才有的炮口插槽） */
	virtual void ApplyTowerDefValues(const FTDTowerDef& TowerDef);

	/** 表里的外观：网格 / 材质 / 待机动画（软引用，套用时同步加载，塔生成不频繁） */
	void ApplyTowerAppearance(const FTDTowerDef& TowerDef);

	/** 表里的 BasicGATags → 能力表的 AbilityClass → 现在就授予（只在服务器、非 Ghost） */
	void GrantTowerAbilities(const FTDTowerDef& TowerDef);

private:
	/** 按当前 ActorTag 取表并套用，只生效一次；取不到就保留下面的 C++ 默认值（表还没建也能进 PIE） */
	void ApplyTowerDef();

	/** 索敌策略：表里覆盖，默认「最前」 */
	ETDTargetingStrategy TargetingStrategy = ETDTargetingStrategy::FrontMost;

	/** 没有目标时的索敌间隔（秒）：表里覆盖；每帧全量扫 Actor 太浪费 */
	float TargetScanInterval = 0.2f;

	/**********************************************************************/
	/*                            Data Access                             */
	/**********************************************************************/
public:
	FORCEINLINE bool IsGhost() const { return bGhost; }
	FORCEINLINE AActor* GetCurrentTarget() const { return CurrentTarget.Get(); }
	FORCEINLINE FIntPoint GetPlacementCell() const { return PlacementCell; }

	/** 造这座塔的玩家：赏金按击杀者归属，以后升级/出售鉴权也能用（塔的 Owner 就是造它的控制器） */
	ATDPlayerStateBase* GetOwnerPlayerState() const;

	/** 造价读基础属性表的 `BaseGold`（先按身份 tag、再退回按类）：客户端也能算，不依赖 ASC 初始化。实塔还没生成时问 CDO */
	int32 GetCost(FGameplayTag InTowerTag) const;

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

	/**
	 * 只提供包围盒：塔身和武器都不开碰撞，而引擎的 `AbilitySystem.DebugAttribute` 这类 HUD 用
	 * `GetActorBounds(只算碰撞组件)` 定位，没有碰撞组件就把文字画到世界原点。
	 * 这个盒子 QueryOnly、所有通道 Ignore，只被 GetActorBounds 看见，不挡任何东西。
	 */
	UPROPERTY(VisibleAnywhere, Category = "TD|Tower")
	TObjectPtr<UBoxComponent> BoundsBox;

	/** 待机动画：塔不需要 AnimBP，播这一条就站着。EditAnywhere 才能在关卡实例上直接配，省掉建蓝图才能试 */
	UPROPERTY(EditAnywhere, Category = "TD|Tower")
	TObjectPtr<UAnimationAsset> IdleAnimation;

	UPROPERTY(EditInstanceOnly, Category = "TD|Tower")
	TObjectPtr<ATDGridVolume> Grid;

	/** 占的格子；NoneValue 表示还没落位，不吸附也不画射程 */
	UPROPERTY(Replicated, EditAnywhere, Category = "TD|Tower")
	FIntPoint PlacementCell = FIntPoint::NoneValue;

	UPROPERTY(EditAnywhere, Category = "TD|Debug")
	bool bDrawDebugRange = false;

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

	/** 表已经套过了：能力不能重复排进 BasicAbilities（GiveAbility 不去重），所以这条兼作幂等标记 */
	UPROPERTY(Transient)
	bool bTowerDefApplied = false;

	/** 距下次索敌还剩多久 */
	float ScanCooldown = 0.f;

	/** 「最前」用的路径：第一次索敌时找一次，之后复用（弱引用，路径没了会自己重找） */
	mutable TWeakObjectPtr<ATDPathSpline> TargetingPath;

	/** 高台在各自的 BeginPlay 里登记，第一次 Tick 时台面高度才齐 */
	bool bPendingSnap = false;
};
