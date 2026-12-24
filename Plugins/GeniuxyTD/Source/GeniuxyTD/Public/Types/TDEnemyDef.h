// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "TDEnemyDef.generated.h"

class ATDEnemyBase;
class UAnimSequenceBase;
class UMaterialInterface;
class USkeletalMesh;

// 前置声明必须放在命名空间外面：写在 namespace 里会新建一个同名的「不完整类型」
struct FTDEnemyDef;

/** 到终点后的行为：表里唯一的行为开关，走法差异（飞行走直线）仍由敌人类决定 */
UENUM()
enum class ETDEnemyArriveBehavior : uint8
{
	/** 停在终点周期性攻击基地，被打死才算离场 */
	AttackBase UMETA(DisplayName = "攻击基地"),
	/** 到点自爆：一次性造成伤害后消失 */
	Explode UMETA(DisplayName = "自爆"),
};

/** 敌人 AI 状态：沿路径走到终点，再按表里的到点行为打基地或自爆 */
UENUM()
enum class ETDEnemyState : uint8
{
	/** 沿路径推进（走路走样条、飞行走直线） */
	Moving,
	/** 到终点：原地周期性攻击基地 */
	Attacking,
	/** 到终点自爆：只存在一瞬，随后销毁 */
	Exploding,
	/** 已死：尸体停留播死亡动画，随后销毁（复制给客户端切死亡表现） */
	Dead,
};

/** 数据表注册 ID：Project Settings → Ge Data Tables 里那一条的 TableId */
namespace TDEnemyDefs
{
	inline const TCHAR* const TableId = TEXT("EnemyDefs");

	/** 按身份 tag 查一行（波次出兵 / 调试刷怪用）；表没加载会先加载一次。没配 / 没这行返回 nullptr */
	GENIUXYTD_API const FTDEnemyDef* Find(const FGameplayTag& EnemyTag);
}

/**
 * 敌人定义表（`DT_Actor_Enemy`）的一行：这一型敌人「叫什么、用哪个类生成、长什么样」。
 *
 * 数值不在这里：血量 / 移速 / 攻击力 / 攻击间隔 / 赏金都在 `DT_EnemyBaseStats`（属性集），按 `EnemyTag` 认行。
 * 行为只放一个「到终点干什么」（`ArriveBehavior`）；走法差异（飞行走直线）仍由敌人类决定。
 */
USTRUCT()
struct FTDEnemyDef : public FTableRowBase
{
	GENERATED_BODY()

	/** 匹配键：身份 tag（`TD.Enemy.Minion` / `.Fast` / `.Flying`），行名建议也写成它 */
	UPROPERTY(EditAnywhere, meta = (Categories = "TD.Enemy"))
	FGameplayTag EnemyTag;

	/** 出兵用的敌人类：快速 / 飞行要不同的走法时才单独给个类，纯数值差异直接共用基类 */
	UPROPERTY(EditAnywhere)
	TSubclassOf<ATDEnemyBase> EnemyClass;

	/** 备注 / 以后的敌人名（HUD、伤害飘字会用它）：目前没有代码读，填着给人和下个会话看 */
	UPROPERTY(EditAnywhere)
	FText DisplayName;

	/** 敌人骨骼网格：留空就还是占位圆柱 */
	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<USkeletalMesh> BodyMesh;

	/** 整身材质：留空用网格自带的（换色皮走这里） */
	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<UMaterialInterface> BodyMaterial;

	/** 移动循环动画（走 / 跑，必须是不带根运动的原地动画）：留空则移动时回落到待机 */
	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<UAnimSequenceBase> MoveAnimation;

	/** 待机循环（到点停下 / 没移速时播）：留空则回落到 MoveAnimation */
	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<UAnimSequenceBase> IdleAnimation;

	/** 攻击动作（打一发播一次，靠上面挂的 AN_AttackBase 扣血）：留空就只待机、不扣血 */
	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<UAnimSequenceBase> AttackAnimation;

	/** 受击（僵直期间播一次）：留空就不播受击动作 */
	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<UAnimSequenceBase> HitAnimation;

	/** 死亡（播一次并定在最后一帧，播完再销毁）：留空则死亡立即销毁 */
	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<UAnimSequenceBase> DeathAnimation;

	/** 死亡动画播完后尸体再停留多久（秒）：0 = 动画一播完就消失 */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0.0"))
	float DeathHoldTime = 2.f;

	/** 到终点后的行为：攻击基地（周期性）/ 自爆（一次性） */
	UPROPERTY(EditAnywhere)
	ETDEnemyArriveBehavior ArriveBehavior = ETDEnemyArriveBehavior::AttackBase;
};
