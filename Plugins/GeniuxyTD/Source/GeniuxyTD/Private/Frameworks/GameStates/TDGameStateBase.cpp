// Fill out your copyright notice in the Description page of Project Settings.


#include "Frameworks/GameStates/TDGameStateBase.h"

#include "Data/GeDataTableSubsystem.h"
#include "Net/UnrealNetwork.h"
#include "Utils/GeDebugHelper.h"
#include "Utils/TDSoundHelper.h"

ATDGameStateBase::ATDGameStateBase()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ATDGameStateBase::BeginPlay()
{
	Super::BeginPlay();

	// 配置表在这里显式加载：客户端也要（冷却判定 / 索敌策略 / HUD 都在客户端查），所以不放 HasAuthority 里面。
	// 具体有哪些表由 Project Settings → Ge Data Tables 决定，缺表时塔和 GA 都退回 C++ 默认值
	if (UGeDataTableSubsystem* DataTables = UGeDataTableSubsystem::Get())
	{
		DataTables->InitializeTables();
	}

	LastBaseHealth = BaseHealth;
	if (HasAuthority())
	{
		ServerResetBaseHealth();
	}
}

void ATDGameStateBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ATDGameStateBase, BaseHealth);
	DOREPLIFETIME(ATDGameStateBase, WaveInfo);
	DOREPLIFETIME(ATDGameStateBase, GameResult);
}

/**********************************************************************/
/*                            Base Health                             */
/**********************************************************************/

void ATDGameStateBase::ServerResetBaseHealth_Implementation()
{
	SetBaseHealth(GetMaxBaseHealth());
}

void ATDGameStateBase::ServerApplyBaseDamage_Implementation(int32 Amount)
{
	// 负数当"治疗"用会让调用方算错，直接拒
	if (Amount <= 0)
	{
		return;
	}

	SetBaseHealth(BaseHealth - Amount);
}

void ATDGameStateBase::SetBaseHealth(int32 InBaseHealth)
{
	const int32 MaxHealth = GetMaxBaseHealth();
	const int32 NewBaseHealth = FMath::Clamp(InBaseHealth, 0, MaxHealth);
	if (NewBaseHealth == BaseHealth)
	{
		return;
	}

	const int32 OldBaseHealth = BaseHealth;
	BaseHealth = NewBaseHealth;
	LastBaseHealth = BaseHealth;
	OnBaseHealthChanged.Broadcast(BaseHealth);
	if (BaseHealth < OldBaseHealth)
	{
		OnBaseDamaged.Broadcast(OldBaseHealth - BaseHealth);
	}
	Debug::Print(FString::Printf(TEXT("[Base] 基地血 %d / %d"), BaseHealth, MaxHealth),
		TEXT("TD.BaseHealth"), 5.f, FColor::Red);
}

void ATDGameStateBase::OnRep_BaseHealth()
{
	// OnRep 只有新值：掉多少靠上次记下的血量算（重开一局回满血是上涨，不算受击）
	const int32 Damage = FMath::Max(0, LastBaseHealth - BaseHealth);
	LastBaseHealth = BaseHealth;
	OnBaseHealthChanged.Broadcast(BaseHealth);
	if (Damage > 0)
	{
		OnBaseDamaged.Broadcast(Damage);
	}
}

/**********************************************************************/
/*                            Wave Mirror                             */
/**********************************************************************/

void ATDGameStateBase::SyncWaveInfoOnServer(int32 InWaveIndex, ETDWaveState InState)
{
	// 真源在 UTDWaveSubsystem，服务器上也走这一份镜像广播，HUD 两端就只用绑一个来源
	if (!HasAuthority() || (WaveInfo.WaveIndex == InWaveIndex && WaveInfo.State == InState))
	{
		return;
	}

	WaveInfo.WaveIndex = InWaveIndex;
	WaveInfo.State = InState;
	OnWaveMirrorChanged.Broadcast();
	PlayWaveStartSoundIfNeeded();
}

void ATDGameStateBase::OnRep_WaveInfo()
{
	OnWaveMirrorChanged.Broadcast();
	PlayWaveStartSoundIfNeeded();
}

void ATDGameStateBase::PlayWaveStartSoundIfNeeded()
{
	// 重开一局波号回到 0：把记录清掉，不然重开后第 1 波和上局同号、不出声
	if (WaveInfo.WaveIndex == 0)
	{
		LastSoundedWaveIndex = 0;
		return;
	}

	// 只有「新一波开始出兵」出声：同一波进出清场 / 空闲不会重复播
	if (WaveInfo.State == ETDWaveState::Spawning && WaveInfo.WaveIndex != LastSoundedWaveIndex)
	{
		LastSoundedWaveIndex = WaveInfo.WaveIndex;
		TDSound::Play2D(this, ETDSound::WaveStart);
	}
}

/**********************************************************************/
/*                            Game Result                             */
/**********************************************************************/

void ATDGameStateBase::SetGameResultOnServer(ETDGameResult InResult)
{
	// 一局只结束一次：先到的结果为准，之后的重复调用（例如同时清完波次又掉血）不覆盖
	if (!HasAuthority() || GameResult != ETDGameResult::None || InResult == ETDGameResult::None)
	{
		return;
	}

	GameResult = InResult;
	OnGameResultChanged.Broadcast();
}

void ATDGameStateBase::ResetGameResultOnServer()
{
	if (!HasAuthority() || GameResult == ETDGameResult::None)
	{
		return;
	}

	GameResult = ETDGameResult::None;
	OnGameResultChanged.Broadcast();
}

void ATDGameStateBase::OnRep_GameResult()
{
	OnGameResultChanged.Broadcast();
}
