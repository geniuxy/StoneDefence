// Fill out your copyright notice in the Description page of Project Settings.


#include "Frameworks/GameStates/TDGameStateBase.h"

#include "Net/UnrealNetwork.h"
#include "Subsystems/GeGasSubsystem.h"
#include "Utils/GeDebugHelper.h"

ATDGameStateBase::ATDGameStateBase()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ATDGameStateBase::BeginPlay()
{
	Super::BeginPlay();

	// GA 配置表在这里显式加载：客户端也要（冷却判定 / HUD 都在客户端查），所以不放 HasAuthority 里面
	if (UGeGasSubsystem* GasSubsystem = UGeGasSubsystem::Get())
	{
		GasSubsystem->InitializeAbilityData();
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
}

/**********************************************************************/
/*                            Base Health                             */
/**********************************************************************/

void ATDGameStateBase::ServerResetBaseHealth_Implementation()
{
	SetBaseHealth(MaxBaseHealth);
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
	const int32 NewBaseHealth = FMath::Clamp(InBaseHealth, 0, MaxBaseHealth);
	if (NewBaseHealth == BaseHealth)
	{
		return;
	}

	BaseHealth = NewBaseHealth;
	OnBaseHealthChanged.Broadcast(BaseHealth);
	Debug::Print(FString::Printf(TEXT("[Base] 基地血 %d / %d"), BaseHealth, MaxBaseHealth),
		TEXT("TD.BaseHealth"), 5.f, FColor::Red);
}

void ATDGameStateBase::OnRep_BaseHealth()
{
	OnBaseHealthChanged.Broadcast(BaseHealth);
}
