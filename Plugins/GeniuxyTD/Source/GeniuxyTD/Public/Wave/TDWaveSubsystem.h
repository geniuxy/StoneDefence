#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "Types/TDWaveDef.h"
#include "TDWaveSubsystem.generated.h"

class ATDEnemyBase;

/** 波次状态变了（开波 / 清场 / 胜利）：服务器侧钩子，HUD 看 ATDGameStateBase 的复制镜像 */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnTDWaveChanged, ETDWaveState /*NewState*/);

/**
 * 波次调度：按 `DT_Wave` 出兵、清场进下一波。
 * 用 WorldSubsystem 而不是 Actor——省掉摆进关卡和生命周期管理，换关卡自动重建。
 *
 * **只跑在服务器！**：客户端既不出兵也不推进状态，靠复制下来的敌人和（以后的）HUD 复制值看进度。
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
	/**
	 * 开下一波（服务器）：没有下一波就判胜；任何时刻都能开（不等上一波清场，叠波）。
	 * bManualStart = 玩家 / 调试手动开才发提前开波奖励；定时器到点自动开传 false，不算提前。
	 */
	bool StartNextWave(bool bManualStart = true);

	/** 当前波号；0 = 还没开过波 */
	int32 GetCurrentWaveIndex() const { return CurrentWaveIndex; }

	/** 波次表里一共几波（HUD 的「3 / 10」用） */
	int32 GetTotalWaveCount() const;

	ETDWaveState GetWaveState() const { return State; }

	/** 出兵中或等清场：HUD 用它区分「这波还没打完」 */
	bool IsWaveInProgress() const { return State == ETDWaveState::Spawning || State == ETDWaveState::Clearing; }

	FOnTDWaveChanged OnWaveChanged;

private:
	/** 波次状态唯一入口：写 State、广播、同步 GameState 的复制镜像（HUD 在客户端靠它刷新） */
	void SetWaveState(ETDWaveState NewState);

	/** 提前开波奖励发给所有玩家：抢开（当前波没打完）给一次性奖励，否则按省下的等待秒数算（只在服务器调） */
	void AwardEarlyWaveBonus(float SavedSeconds, bool bMidWave) const;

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
	FActiveWave* FindActiveWave(int32 WaveIndex);

	/** 排某一波下一组的定时器（组间延迟就在这次等待里）；这一波出完了就摘掉，交给 TryFinishWave */
	void StartNextGroup(int32 WaveIndex);

	/** 定时器回调：某一波出一只，然后排下一只 / 下一组 */
	void SpawnOneEnemy(int32 WaveIndex);

	/** 出兵 / 离场后收口：还有兵在出就不动；场上还有敌人转「清场中」；都没了就这一波过了 */
	void TryFinishWave();

	/** 一波过了：判胜 / 排下一波 */
	void FinishCurrentWave();

	/** 清掉所有定时器并清空出兵队列（离开世界 / 判胜） */
	void ClearAllTimers();

	void SetSpawnTimer(FTimerHandle& InOutTimer, float Delay, int32 WaveIndex);

	void SetWaveTimer(float Delay);

	bool IsServerSide() const;

	/**********************************************************************/
	/*                          Runtime State                             */
	/**********************************************************************/
private:
	/** 当前波号：与 `DT_Wave` 的 `WaveIndex` 一个意思 */
	int32 CurrentWaveIndex = 0;

	ETDWaveState State = ETDWaveState::Idle;

	/** 还在出兵中的波次（提前开波会让多条并存） */
	TArray<FActiveWave> ActiveWaves;

	FTimerHandle WaveTimer;
};
