// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "TDTowerDef.generated.h"

class ATDTowerBase;
class UAnimationAsset;
class UMaterialInterface;
class USkeletalMesh;
class UStaticMesh;

/** 索敌策略：射程内挑哪个打 */
UENUM()
enum class ETDTargetingStrategy : uint8
{
	/** 最近的那个：谁贴脸打谁 */
	Nearest UMETA(DisplayName = "最近"),
	/** 沿路径最靠前的（离基地最近）：先把领头的清掉 */
	FrontMost UMETA(DisplayName = "最前"),
};

// 前置声明必须放在命名空间外面：写在 namespace 里会新建一个同名的「不完整类型」
struct FTDTowerDef;

/** 数据表注册 ID：Project Settings → Ge Data Tables 里那一条的 TableId */
namespace TDTowerDefs
{
	inline const TCHAR* const TableId = TEXT("TowerDefs");

	/** 按 TowerTag 查一行；表没加载会先加载一次。没配 / 没这行返回 nullptr */
	GENIUXYTD_API const FTDTowerDef* Find(const FGameplayTag& TowerTag);
}

/**
 * 塔定义表（`DT_Actor_Tower`）的一行：一种塔的**全部装配 + 打法**都在这儿，塔类只剩一个身份 tag（`AGeActorBase::ActorTag`）。
 *
 * 匹配键是 `TowerTag`，行名建议也写成同一个 tag 名（`TD.Tower.Mage.Single`），查起来是 O(1)；
 * 行名没对齐只是退回扫键列，不影响正确性。数值不在这里：攻击力 / 射程 / 攻速 / 造价仍归
 * `DT_TowerBaseStats`（属性集那套，先按身份 tag、再退回按类），这里放「不该写死进代码的东西」。
 */
USTRUCT()
struct FTDTowerDef : public FTableRowBase
{
	GENERATED_BODY()

	/** 匹配键：这一行的身份 tag */
	UPROPERTY(EditAnywhere, meta = (Categories = "TD.Tower"))
	FGameplayTag TowerTag;

	/** 塔详情面板的显示名：留空就退回用身份 tag 当名字 */
	UPROPERTY(EditAnywhere)
	FText DisplayName;

	/** 生成用的塔类：调试快捷键 / 以后从卡牌建塔，都按 tag 找它 */
	UPROPERTY(EditAnywhere)
	TSubclassOf<ATDTowerBase> TowerClass;

	/** 塔身骨骼网格 */
	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<USkeletalMesh> BodyMesh;

	/** 武器网格（法师塔会挂到塔身的手部插槽） */
	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<UStaticMesh> WeaponMesh;

	/** 塔身材质：留空用网格自带的 */
	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<UMaterialInterface> BodyMaterial;

	/** 待机动画：留空就不播 */
	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<UAnimationAsset> IdleAnimation;

	/** 这塔有哪几个能力（填 `DT_AbilityDefs` 的 `AbilityTag`）：服务器生成时逐个授予 */
	UPROPERTY(EditAnywhere, meta = (Categories = "Ge.Ability"))
	FGameplayTagContainer BasicAbilityTags;

	/** 每次攻击要发的事件，一个能力一条（要和 GA 上的 `TriggerEventTag` 对得上）：可多个 = 一塔多能力 */
	UPROPERTY(EditAnywhere, meta = (Categories = "Ge.Event"))
	FGameplayTagContainer AttackAbilitiesEventTags;

	/** 索敌策略：塔防里先清领头的比先打贴脸的划算，默认「最前」 */
	UPROPERTY(EditAnywhere)
	ETDTargetingStrategy TargetingStrategy = ETDTargetingStrategy::FrontMost;

	/** 没有目标时的索敌间隔（秒）：每帧全量扫 Actor 太浪费 */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0.01"))
	float TargetScanInterval = 0.2f;

	/** 出膛点插槽名：只有投射物塔用；留空 / 插槽不存在就用武器网格位置 */
	UPROPERTY(EditAnywhere)
	FName MuzzleSocket = TEXT("Muzzle");
};
