// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/TimerHandle.h"
#include "GameplayTagContainer.h"
#include "TDWaveDef.generated.h"

// 前置声明必须放在命名空间外面：写在 namespace 里会新建一个同名的「不完整类型」
struct FTDWaveDef;

/** 波次状态：HUD 显示、12.21 的胜负流程都读它 */
UENUM()
enum class ETDWaveState : uint8
{
	/** 没在出兵：还没开波，或者这一波清完了在等下一波 */
	Idle UMETA(DisplayName = "空闲"),
	/** 正在按 `DT_Wave` 的组出兵 */
	Spawning UMETA(DisplayName = "出兵中"),
	/** 出完了，等场上清空 */
	Clearing UMETA(DisplayName = "清场中"),
	/** 最后一波也清完了 */
	Victory UMETA(DisplayName = "胜利"),
};

/** 给客户端的波次镜像：真源是 UTDWaveSubsystem（只在服务器推进），这里只复制 + 广播 */
USTRUCT()
struct FTDWaveInfo
{
	GENERATED_BODY()

	/** 当前波号；0 = 还没开过波 */
	UPROPERTY()
	int32 WaveIndex = 0;

	UPROPERTY()
	ETDWaveState State = ETDWaveState::Idle;
};

/** 服务器侧一条还在出兵中的波次状态（叠波时多条并存）：子系统按它推进分组，各自带一个定时器 */
struct FActiveWave
{
	int32 WaveIndex = 0;
	int32 GroupIndex = 0;
	int32 RemainingInGroup = 0;
	FTimerHandle SpawnTimer;
};

/** 数据表注册 ID：Project Settings → Ge Data Tables 里那一条的 TableId */
namespace TDWaveDefs
{
	inline const TCHAR* const TableId = TEXT("WaveDefs");

	/** 按波号（从 1 开始）查一行；表就十几行，直接扫 `WaveIndex` 列，不为它维护索引 */
	GENIUXYTD_API const FTDWaveDef* FindByIndex(int32 WaveIndex);

	/** 比 `AfterIndex` 大的下一个波号（容忍缺号）；没有下一波返回 nullptr，波次子系统靠它判胜利 */
	GENIUXYTD_API const FTDWaveDef* FindNext(int32 AfterIndex);

	/** 表里一共几行（HUD 的「第 3 / 10 波」用）；表没加载返回 0 */
	GENIUXYTD_API int32 GetWaveCount();
}

/** 一波里的一组：同一种敌人连出 `Count` 个 */
USTRUCT()
struct FTDSpawnGroup
{
	GENERATED_BODY()

	/** 出哪种敌人：填 `DT_EnemyDefs` 的 `EnemyTag`；查不到类就跳过这一组并打橙字 */
	UPROPERTY(EditAnywhere, meta = (Categories = "TD.Enemy"))
	FGameplayTag EnemyTag;

	/** 这一组出几个 */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "1"))
	int32 Count = 1;

	/** 组内两只之间隔几秒 */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float SpawnInterval = 1.f;

	/** 上一组出完，隔几秒再开始这一组；第一组就是「开波后等多久」 */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float DelayBeforeGroup = 0.f;
};

/**
 * 波次表（`DT_Wave`）的一行 = 一波。
 *
 * 顺序只认 `WaveIndex`，不认行名：行名按字符串排会 1、10、2，拿它当波号迟早出错。
 * 行名随便写（建议 `Wave_01` 便于肉眼找行），所以这张表登记时没有键列。
 */
USTRUCT()
struct FTDWaveDef : public FTableRowBase
{
	GENERATED_BODY()

	/** 第几波，从 1 开始升序推进；重复 / 缺号由波次子系统整理时报警 */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "1"))
	int32 WaveIndex = 1;

	/** 要出的所有组，按数组顺序出；空数组 = 这一波不出怪（等于跳波） */
	UPROPERTY(EditAnywhere)
	TArray<FTDSpawnGroup> SpawnGroups;
};
