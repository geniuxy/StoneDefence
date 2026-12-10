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

	// 初始值只在服务器写：客户端等复制。这里直接判权威，不走 RPC ——
	// 客户端那份 PlayerState 的 BeginPlay 时连接还没就绪，发 Server RPC 只会白发
	if (HasAuthority())
	{
		ServerResetGold();
	}
}

void ATDPlayerStateBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ATDPlayerStateBase, Gold);
}

/**********************************************************************/
/*                                Gold                                */
/**********************************************************************/

void ATDPlayerStateBase::ServerResetGold_Implementation()
{
	SetGold(StartingGold);
}

void ATDPlayerStateBase::ServerAddGold_Implementation(int32 Amount)
{
	if (Amount == 0)
	{
		return;
	}

	SetGold(Gold + Amount);
}

void ATDPlayerStateBase::ServerTrySpendGold_Implementation(int32 Amount)
{
	// 负数当"加钱"用会让调用方算错，直接拒
	if (Amount < 0 || !CanAfford(Amount))
	{
		Debug::Print(
			FString::Printf(TEXT("[Economy] 金币不够，花费 %d 取消 · 余额 %d"), Amount, Gold),
			TEXT("TD.Gold.Spend"), 4.f, FColor::Red);
		return;
	}

	SetGold(Gold - Amount);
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
