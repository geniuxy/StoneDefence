#include "Card/TDCardDeckComponent.h"

#include "Actors/Tower/TDTowerBase.h"
#include "Engine/World.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Tags/TDTags.h"
#include "Templates/SubclassOf.h"
#include "Types/TDCardDef.h"
#include "Types/TDTowerDef.h"
#include "Utils/GeDebugHelper.h"

UTDCardDeckComponent::UTDCardDeckComponent()
{
	// 平时不逐帧跑：有卡进冷却才打开，冷却全结束自己关
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	SetIsReplicatedByDefault(true);

	// 默认手牌：三座塔各一张，顺序 = 数字键 1/2/3
	HandCards = { TDTags::TD_Card_Mage_Single, TDTags::TD_Card_Mage_Splash, TDTags::TD_Card_Mage_Slow };
}

void UTDCardDeckComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float Now = World->GetTimeSeconds();
	bool bAnyActive = false;
	bool bChanged = false;

	for (auto It = LocalCooldowns.CreateIterator(); It; ++It)
	{
		if (It.Value().EndTime > Now)
		{
			bAnyActive = true;
			continue;
		}

		const FGameplayTag ExpiredTag = It.Key();
		if (GetOwner() && GetOwner()->HasAuthority())
		{
			ClearReplicatedCooldown(ExpiredTag);
		}

		Debug::Print(FString::Printf(TEXT("[Card] 「%s」冷却结束"), *ExpiredTag.ToString()),
			TEXT("TD.Card.Cooldown"), 3.f, FColor::Green);
		It.RemoveCurrent();
		bChanged = true;
	}

	if (bChanged)
	{
		OnDeckChanged.Broadcast();
	}

	if (!bAnyActive)
	{
		SetComponentTickEnabled(false);
	}
}

void UTDCardDeckComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UTDCardDeckComponent, Cooldowns);
}

/**********************************************************************/
/*                            Hand & Query                            */
/**********************************************************************/

FGameplayTag UTDCardDeckComponent::GetTowerTag(const FGameplayTag& CardTag) const
{
	const FTDCardDef* CardDef = TDCardDefs::Find(CardTag);
	return CardDef ? CardDef->TowerTag : FGameplayTag();
}

int32 UTDCardDeckComponent::GetCost(const FGameplayTag& CardTag) const
{
	const FTDCardDef* CardDef = TDCardDefs::Find(CardTag);
	const FTDTowerDef* TowerDef = CardDef ? TDTowerDefs::Find(CardDef->TowerTag) : nullptr;
	const TSubclassOf<ATDTowerBase> TowerClass = TowerDef ? TowerDef->TowerClass : nullptr;
	if (!TowerClass)
	{
		return 0;
	}

	// 造价归塔的属性表（BaseGold），卡表不另存一份；实塔还没生成时问 CDO
	return TowerClass->GetDefaultObject<ATDTowerBase>()->GetCost(CardDef->TowerTag);
}

bool UTDCardDeckComponent::IsCardReady(const FGameplayTag& CardTag, FString* OutReason) const
{
	if (!TDCardDefs::Find(CardTag))
	{
		if (OutReason)
		{
			*OutReason = FString::Printf(TEXT("DT_Card 里没有卡「%s」"), *CardTag.ToString());
		}
		return false;
	}

	const float Remaining = GetCooldownRemaining(CardTag);
	if (Remaining > 0.f)
	{
		if (OutReason)
		{
			*OutReason = FString::Printf(TEXT("冷却中 %.1fs"), Remaining);
		}
		return false;
	}

	return true;
}

bool UTDCardDeckComponent::CanUseCard(int32 HandIndex, FString* OutReason) const
{
	if (!HandCards.IsValidIndex(HandIndex))
	{
		if (OutReason)
		{
			*OutReason = FString::Printf(TEXT("手牌里没有第 %d 张"), HandIndex + 1);
		}
		return false;
	}

	const FGameplayTag CardTag = HandCards[HandIndex];
	if (!IsCardReady(CardTag, OutReason))
	{
		return false;
	}

	// 塔类由 DT_Actor_Tower 按 TowerTag 查（和 StartTowerPlacement 同一份），这里只给出不能用的原因
	const FGameplayTag TowerTag = GetTowerTag(CardTag);
	const FTDTowerDef* TowerDef = TDTowerDefs::Find(TowerTag);
	const TSubclassOf<ATDTowerBase> TowerClass = TowerDef ? TowerDef->TowerClass : nullptr;
	if (!TowerClass)
	{
		if (OutReason)
		{
			*OutReason = FString::Printf(TEXT("DT_Actor_Tower 里没有塔「%s」（或没填 TowerClass）"),
				*TowerTag.ToString());
		}
		return false;
	}

	const int32 Cost = TowerClass->GetDefaultObject<ATDTowerBase>()->GetCost(TowerTag);
	const ATDPlayerStateBase* PlayerState = GetTDPlayerState();
	if (!PlayerState || !PlayerState->CanAfford(Cost))
	{
		if (OutReason)
		{
			*OutReason = FString::Printf(TEXT("金币不够（需要 %d，现有 %d）"), Cost,
				PlayerState ? PlayerState->GetGold() : 0);
		}
		return false;
	}

	return true;
}

float UTDCardDeckComponent::GetCooldownRemaining(const FGameplayTag& CardTag) const
{
	const FLocalCooldown* Local = LocalCooldowns.Find(CardTag);
	if (!Local)
	{
		return 0.f;
	}

	const UWorld* World = GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.f;
	return FMath::Max(0.f, Local->EndTime - Now);
}

/**********************************************************************/
/*                              Use Card                              */
/**********************************************************************/

void UTDCardDeckComponent::RequestUseCard(int32 HandIndex)
{
	FString Reason;
	if (!CanUseCard(HandIndex, &Reason))
	{
		Debug::Print(FString::Printf(TEXT("[Card] 用不了：%s"), *Reason),
			TEXT("TD.Card.Use"), 3.f, FColor::Red);
		return;
	}

	// 本地预判只给即时反馈；扣钱 + 进冷却的刀口在服务器
	ServerUseCard(HandIndex);
}

void UTDCardDeckComponent::BeginCooldownOnServer(const FGameplayTag& CardTag)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	StartCooldown(CardTag);
}

void UTDCardDeckComponent::ServerUseCard_Implementation(int32 HandIndex)
{
	FString Reason;
	if (!CanUseCard(HandIndex, &Reason))
	{
		Debug::Print(FString::Printf(TEXT("[Card] 服务器拒绝：%s"), *Reason),
			TEXT("TD.Card.Use"), 3.f, FColor::Red);
		return;
	}

	// CanUseCard 已经确认有 PlayerState 且金币够，这里真正扣钱 + 起冷却
	const FGameplayTag CardTag = HandCards[HandIndex];
	const int32 Cost = GetCost(CardTag);
	GetTDPlayerState()->ServerTrySpendGold(Cost);
	StartCooldown(CardTag);

	// CanUseCard 已经保证卡表有这行
	const FTDCardDef* CardDef = TDCardDefs::Find(CardTag);
	Debug::Print(FString::Printf(TEXT("[Card] 使用「%s」· 花费 %d · 冷却 %.1fs"),
		*CardDef->DisplayName.ToString(), Cost, FMath::Max(0.f, CardDef->CooldownSeconds)),
		TEXT("TD.Card.Use"), 4.f, FColor::Green);
}

/**********************************************************************/
/*                              Cooldown                              */
/**********************************************************************/

float UTDCardDeckComponent::GetCardCooldownSeconds(const FGameplayTag& CardTag) const
{
	const FTDCardDef* CardDef = TDCardDefs::Find(CardTag);
	return CardDef ? FMath::Max(0.f, CardDef->CooldownSeconds) : 0.f;
}

FTDCardCooldown* UTDCardDeckComponent::FindCooldown(const FGameplayTag& CardTag)
{
	for (FTDCardCooldown& Entry : Cooldowns)
	{
		if (Entry.CardTag == CardTag)
		{
			return &Entry;
		}
	}

	return nullptr;
}

void UTDCardDeckComponent::ClearReplicatedCooldown(const FGameplayTag& CardTag)
{
	if (FTDCardCooldown* Entry = FindCooldown(CardTag))
	{
		Entry->Remaining = 0.f;
	}
}

void UTDCardDeckComponent::StartCooldown(const FGameplayTag& CardTag)
{
	const float Seconds = GetCardCooldownSeconds(CardTag);
	UWorld* World = GetWorld();
	if (Seconds <= 0.f || !World)
	{
		return;
	}

	FTDCardCooldown* Entry = FindCooldown(CardTag);
	if (!Entry)
	{
		Entry = &Cooldowns.AddDefaulted_GetRef();
		Entry->CardTag = CardTag;
	}

	Entry->Remaining = Seconds;
	++Entry->UseSerial;

	FLocalCooldown& Local = LocalCooldowns.FindOrAdd(CardTag);
	Local.UseSerial = Entry->UseSerial;
	Local.EndTime = World->GetTimeSeconds() + Seconds;

	SetComponentTickEnabled(true);
	OnDeckChanged.Broadcast();
}

void UTDCardDeckComponent::OnRep_Cooldowns()
{
	const UWorld* World = GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.f;
	bool bAnyActive = false;

	for (const FTDCardCooldown& Entry : Cooldowns)
	{
		if (Entry.Remaining <= 0.f)
		{
			LocalCooldowns.Remove(Entry.CardTag);
			continue;
		}

		FLocalCooldown& Local = LocalCooldowns.FindOrAdd(Entry.CardTag);
		// 只有序列号变了才是服务器新起的一次冷却；否则保留本端倒计时，免得别的卡更新把这张重置
		if (Local.UseSerial != Entry.UseSerial)
		{
			Local.UseSerial = Entry.UseSerial;
			Local.EndTime = Now + Entry.Remaining;
		}
		bAnyActive = bAnyActive || Local.EndTime > Now;
	}

	if (bAnyActive)
	{
		SetComponentTickEnabled(true);
	}

	OnDeckChanged.Broadcast();
}

/**********************************************************************/
/*                         Dependency Lookup                          */
/**********************************************************************/

ATDPlayerStateBase* UTDCardDeckComponent::GetTDPlayerState() const
{
	APlayerController* OwningController = Cast<APlayerController>(GetOwner());
	return OwningController ? OwningController->GetPlayerState<ATDPlayerStateBase>() : nullptr;
}
