// Fill out your copyright notice in the Description page of Project Settings.


#include "Frameworks/PlayerStates/TDPlayerStateBase.h"

#include "Net/UnrealNetwork.h"
#include "Utils/GeDebugHelper.h"

ATDPlayerStateBase::ATDPlayerStateBase()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ATDPlayerStateBase::BeginPlay()
{
	Super::BeginPlay();

	// 初始值只在服务器写：客户端等复制，自己写会和服务器打架（还会闪一下旧值）
	if (HasAuthority())
	{
		ResetGold();
		ResetBaseHealth();
	}
}

void ATDPlayerStateBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ATDPlayerStateBase, Gold);
	DOREPLIFETIME(ATDPlayerStateBase, BaseHealth);
}

/**********************************************************************/
/*                                Gold                                */
/**********************************************************************/

void ATDPlayerStateBase::ResetGold()
{
	if (!HasAuthority())
	{
		return;
	}

	SetGold(StartingGold);
}

void ATDPlayerStateBase::AddGold(int32 Amount)
{
	if (Amount == 0)
	{
		return;
	}

	// 客户端不能直接改共享金币：转给服务器，改完靠复制回来
	if (!HasAuthority())
	{
		ServerAddGold(Amount);
		return;
	}

	SetGold(Gold + Amount);
}

bool ATDPlayerStateBase::TrySpendGold(int32 Amount)
{
	// 花钱必须在服务器判，否则客户端的余额和服务器对不上（联机放置改 Server RPC，见计划表）
	if (!HasAuthority())
	{
		return false;
	}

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

void ATDPlayerStateBase::OnRep_Gold()
{
	// 客户端收到复制值：只广播给 HUD，不再回写（回写会触发复制循环）
	OnGoldChanged.Broadcast(Gold);
}

void ATDPlayerStateBase::ServerAddGold_Implementation(int32 Amount)
{
	AddGold(Amount);
}

/**********************************************************************/
/*                            Base Health                             */
/**********************************************************************/

void ATDPlayerStateBase::ResetBaseHealth()
{
	if (!HasAuthority())
	{
		return;
	}

	SetBaseHealth(MaxBaseHealth);
}

void ATDPlayerStateBase::ApplyBaseDamage(int32 Amount)
{
	// 负数当"治疗"用会让调用方算错，直接拒
	if (Amount <= 0)
	{
		return;
	}

	// 客户端（调试键 / UI）调过来时转给服务器：GameMode 只在服务器上，判负也在那边
	if (!HasAuthority())
	{
		ServerApplyBaseDamage(Amount);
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

void ATDPlayerStateBase::OnRep_BaseHealth()
{
	OnBaseHealthChanged.Broadcast(BaseHealth);
}

void ATDPlayerStateBase::ServerApplyBaseDamage_Implementation(int32 Amount)
{
	ApplyBaseDamage(Amount);
}
