// Fill out your copyright notice in the Description page of Project Settings.


#include "Frameworks/GameStates/TDGameStateBase.h"

#include "Data/GeDataTableSubsystem.h"
#include "Net/UnrealNetwork.h"
#include "Utils/GeDebugHelper.h"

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

	BaseHealth = NewBaseHealth;
	OnBaseHealthChanged.Broadcast(BaseHealth);
	Debug::Print(FString::Printf(TEXT("[Base] 基地血 %d / %d"), BaseHealth, MaxHealth),
		TEXT("TD.BaseHealth"), 5.f, FColor::Red);
}

void ATDGameStateBase::OnRep_BaseHealth()
{
	OnBaseHealthChanged.Broadcast(BaseHealth);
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
}

void ATDGameStateBase::OnRep_WaveInfo()
{
	OnWaveMirrorChanged.Broadcast();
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

	Debug::Print(
		InResult == ETDGameResult::Victory ? TEXT("[Game] 结果：胜利") : TEXT("[Game] 结果：失败"),
		TEXT("TD.GameResult"), 8.f, InResult == ETDGameResult::Victory ? FColor::Green : FColor::Red);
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
