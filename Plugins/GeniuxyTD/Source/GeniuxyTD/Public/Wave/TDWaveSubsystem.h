#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "TDWaveSubsystem.generated.h"

class ATDEnemyBase;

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

/** 波次状态变了（开波 / 清场 / 胜利）：HUD 绑它刷「第 3 / 10 波」，具体是哪种看参数 */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnTDWaveChanged, ETDWaveState /*NewState*/);

/**
 * 波次调度：按 `DT_Wave` 出兵、清场进下一波。
 * 用 WorldSubsystem 而不是 Actor——省掉摆进关卡和生命周期管理，换关卡自动重建。
 *
 * 只跑在服务器：客户端既不出兵也不推进状态，靠复制下来的敌人和（以后的）HUD 复制值看进度。
 * **存活计数的唯一所有者**：怪出场 / 离场都只经 `NotifyEnemySpawned` / `NotifyEnemyRemoved` 加减，
 * 别处不要自己数——调试刷怪也要走这里，不然清场永远判不掉。
 */
UCLASS()
class GENIUXYTD_API UTDWaveSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** 默认连编辑器世界也会建子系统；波次只该在真正跑起来的世界里存在 */
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/**********************************************************************/
	/*                            Wave Control                            */
	/**********************************************************************/
public:
	/** 开下一波（服务器）：没有下一波就判胜；正在出兵 / 清场时拒绝 */
	bool StartNextWave();

	/** 当前波号；0 = 还没开过波 */
	int32 GetCurrentWaveIndex() const { return CurrentWaveIndex; }

	/** 波次表里一共几波（HUD 的「3 / 10」用） */
	int32 GetTotalWaveCount() const;

	ETDWaveState GetWaveState() const { return State; }

	/** 出兵中或等清场：HUD 用它区分「这波还没打完」 */
	bool IsWaveInProgress() const { return State == ETDWaveState::Spawning || State == ETDWaveState::Clearing; }

	FOnTDWaveChanged OnWaveChanged;

	/**********************************************************************/
	/*                            Enemy Spawn                             */
	/**********************************************************************/
public:
	/**
	 * 按身份 tag 从 `DT_Actor_Enemy` 取类并生成一只（只在服务器）：波次出兵和调试刷怪共用这一条，
	 * 生成位置、身份 tag 的写入顺序、存活计数都别在别处再抄一遍。失败返回 nullptr 并打屏。
	 */
	ATDEnemyBase* SpawnEnemyOnServer(const FGameplayTag& EnemyTag);

	/**********************************************************************/
	/*                           Alive Enemies                            */
	/**********************************************************************/
public:
	/** 出场 +1：波次出兵和调试刷怪都要调 */
	void NotifyEnemySpawned(AActor* Enemy);

	/** 离场 -1：被打死、走到终点都算离场；清场判定也在这里触发 */
	void NotifyEnemyRemoved(AActor* Enemy);

	int32 GetAliveCount() const { return AliveCount; }

private:
	void PrintAliveCount(const FString& Action, const AActor* Enemy) const;

	/** 存活数：唯一来源，别处不要自己数 */
	UPROPERTY(VisibleAnywhere, Category = "TD|Wave")
	int32 AliveCount = 0;

	/**********************************************************************/
	/*                            Spawn Flow                              */
	/**********************************************************************/
private:
	/** 真正开一波：记波号、从头开始按组出兵 */
	void StartWave(int32 WaveIndex);

	/** 排下一组的定时器（组间延迟就在这次等待里） */
	void StartNextGroup();

	/** 定时器回调：出一只，然后排下一只 / 下一组 */
	void SpawnOneEnemy();

	/** 所有组都出完了：转「清场中」 */
	void HandleAllGroupsSpawned();

	/** 清场判定：清场中且存活为 0 才算这一波过了 */
	void TryFinishWave();

	/** 一波过了：广播 + 判胜利 / 排下一波 */
	void FinishCurrentWave();

	void FinishAllWaves();

	void SetSpawnTimer(float Delay);

	void SetWaveTimer(float Delay);

	bool IsServerSide() const;

	/**********************************************************************/
	/*                          Runtime State                             */
	/**********************************************************************/
private:
	/** 当前波号：与 `DT_Wave` 的 `WaveIndex` 一个意思 */
	int32 CurrentWaveIndex = 0;

	ETDWaveState State = ETDWaveState::Idle;

	/** 当前出到第几组（`SpawnGroups` 的下标） */
	int32 GroupIndex = 0;

	/** 这一组还剩几只没出 */
	int32 RemainingInGroup = 0;

	FTimerHandle SpawnTimer;
	FTimerHandle WaveTimer;

	/**********************************************************************/
	/*                              Tuning                                */
	/**********************************************************************/
private:
	/** 进关自动开第一波（省一次点击；手动开波也走 StartNextWave） */
	bool bAutoStartFirstWave = true;

	/** 进关到第一波的准备时间（秒） */
	float FirstWaveDelay = 5.f;

	/** 两波之间的准备时间（秒） */
	float BetweenWavesDelay = 5.f;
};
