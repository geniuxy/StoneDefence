// Fill out your copyright notice in the Description page of Project Settings.


#include "Frameworks/PlayerStates/TDPlayerStateBase.h"

#include "Utils/GeDebugHelper.h"

ATDPlayerStateBase::ATDPlayerStateBase()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ATDPlayerStateBase::BeginPlay()
{
	Super::BeginPlay();

	ResetGold();
	ResetBaseHealth();
}

/**********************************************************************/
/*                                Gold                                */
/**********************************************************************/

void ATDPlayerStateBase::ResetGold()
{
	SetGold(StartingGold);
}

void ATDPlayerStateBase::AddGold(int32 Amount)
{
	if (Amount != 0)
	{
		SetGold(Gold + Amount);
	}
}

bool ATDPlayerStateBase::TrySpendGold(int32 Amount)
{
	// 负数当"加钱"用会让调用方算错，直接拒
	if (Amount < 0 || !CanAfford(Amount))
	{
		return false;
	}

	SetGold(Gold - Amount);
	return true;
}

bool ATDPlayerStateBase::CanAfford(int32 Amount) const
{
	return Gold >= Amount;
}

void ATDPlayerStateBase::SetGold(int32 InGold)
{
	const int32 NewGold = FMath::Max(0, InGold);
	if (NewGold == Gold)
	{
		return;
	}

	Gold = NewGold;
	OnGoldChanged.Broadcast(Gold);
	Debug::Print(FString::Printf(TEXT("[Economy] 金币 %d"), Gold), TEXT("TD.Gold"), 5.f, FColor::Yellow);
}

/**********************************************************************/
/*                            Base Health                             */
/**********************************************************************/

void ATDPlayerStateBase::ResetBaseHealth()
{
	SetBaseHealth(MaxBaseHealth);
}

void ATDPlayerStateBase::ApplyBaseDamage(int32 Amount)
{
	// 负数当"治疗"用会让调用方算错，直接拒
	if (Amount <= 0)
	{
		return;
	}

	SetBaseHealth(BaseHealth - Amount);
}

void ATDPlayerStateBase::SetBaseHealth(int32 InBaseHealth)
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
