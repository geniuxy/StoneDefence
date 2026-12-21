// Fill out your copyright notice in the Description page of Project Settings.


#include "Frameworks/PlayerStates/TDPlayerStateBase.h"

#include "DeveloperSettings/TDGameSettings.h"
#include "Frameworks/GameStates/TDGameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "Utils/GeDebugHelper.h"

ATDPlayerStateBase::ATDPlayerStateBase()
{
	PrimaryActorTick.bCanEverTick = true;
	// 只有服务器要 Tick（时间被动收入）；BeginPlay 里按配置开，没配就不跑
	PrimaryActorTick.bStartWithTickEnabled = false;

	// APlayerState 默认 NetUpdateFrequency = 1（引擎给计分板留的）：金币复制到客户端最多晚 1 秒，
	// HUD 看起来就是按一下隔一秒才变。金币是高频变化的状态，提到 30Hz
	NetUpdateFrequency = 30.f;
}

void ATDPlayerStateBase::BeginPlay()
{
	Super::BeginPlay();

	// 初始值只在服务器写：客户端等复制。这里直接判权威，不走 RPC ——
	// 客户端那份 PlayerState 的 BeginPlay 时连接还没就绪，发 Server RPC 只会白发
	if (HasAuthority())
	{
		ServerResetGold();
		const UTDGameSettings* Settings = GetDefault<UTDGameSettings>();
		SetActorTickEnabled(Settings->PassiveIncomeInterval > 0.f && Settings->PassiveIncomeAmount > 0);
	}
}

void ATDPlayerStateBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	TickPassiveIncome(DeltaSeconds);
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
	PassiveIncomeElapsed = 0.f;
	SetGold(GetDefault<UTDGameSettings>()->StartingGold);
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

/**********************************************************************/
/*                           Passive Income                           */
/**********************************************************************/

void ATDPlayerStateBase::TickPassiveIncome(float DeltaSeconds)
{
	// 配置的有效性只在 BeginPlay 判过一次（没配就不开 Tick），这里只留防手开的权威判断
	if (!HasAuthority())
	{
		return;
	}

	// 一局结束后不再发时间收入，结算面板上的金币就停在结束那一刻
	const ATDGameStateBase* TDGameState = GetWorld() ? GetWorld()->GetGameState<ATDGameStateBase>() : nullptr;
	if (!TDGameState || TDGameState->IsGameEnded())
	{
		return;
	}

	const UTDGameSettings* Settings = GetDefault<UTDGameSettings>();
	PassiveIncomeElapsed += DeltaSeconds;
	// 用 while：卡帧一次跨过多个周期也照补，不会少给
	while (PassiveIncomeElapsed >= Settings->PassiveIncomeInterval)
	{
		PassiveIncomeElapsed -= Settings->PassiveIncomeInterval;
		ServerAddGold(Settings->PassiveIncomeAmount);
	}
}
