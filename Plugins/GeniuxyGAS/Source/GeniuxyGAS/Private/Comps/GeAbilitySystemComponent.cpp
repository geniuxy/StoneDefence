// Fill out your copyright notice in the Description page of Project Settings.


#include "Comps/GeAbilitySystemComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "Interfaces/GeActorIdentity.h"
#include "Abilities/Core/GeGameplayAbilityBase.h"
#include "GameplayEffectExtension.h"
#include "Utils/GeDebugHelper.h"
#include "GeniuxyGASType.h"
#include "AttributeSets/GeAttributeSetBase.h"
#include "AttributeSets/GeAttributeSetHero.h"
#include "Data/PA_AbilitySystemGenerics.h"
#include "Effects/GrantTag/GE_Stats_Death.h"
#include "Effects/Modifier/Core/GE_FullStats.h"
#include "Engine/AssetManager.h"
#include "Net/UnrealNetwork.h"
#include "Tags/AbilityTags.h"
#include "Tags/EventTags.h"
#include "Tags/StatsTags.h"
#include "Utils/GeGameplayCueHelper.h"

UGeAbilitySystemComponent::UGeAbilitySystemComponent()
{
	GetGameplayAttributeValueChangeDelegate(UGeAttributeSetBase::GetHealthAttribute()).AddUObject(
		this, &ThisClass::HealthUpdated
	);
	GetGameplayAttributeValueChangeDelegate(UGeAttributeSetBase::GetEnergyAttribute()).AddUObject(
		this, &ThisClass::EnergyUpdated
	);

	GenericConfirmInputID = (int32)EAbilityInputID::Confirm;
	GenericCancelInputID = (int32)EAbilityInputID::Cancel;
}

void UGeAbilitySystemComponent::ServerSideInit()
{
	InitializeBaseAttributes();
	InitializeBaseGameplayEffects();
	GiveInitialAbilities();
}

void UGeAbilitySystemComponent::SetAbilitySystemGenerics(UPA_AbilitySystemGenerics* InGenerics)
{
	AbilitySystemGenerics = InGenerics;
}

void UGeAbilitySystemComponent::AddBasicAbility(
	TSubclassOf<UGameplayAbility> AbilityClass, int32 Level, EAbilityInputID InInputID)
{
	if (!AbilityClass)
	{
		return;
	}

	// 和蓝图里手填 BasicAbilities 等价：给没走资产的宿主（塔 / 敌人 C++ 类）一条指定能力的路
	FGeAbilitySpecEntry& Entry = BasicAbilities.AddDefaulted_GetRef();
	Entry.AbilityClass = AbilityClass;
	Entry.Level = Level;
	Entry.InputID = InInputID;
}

FGameplayAbilitySpecHandle UGeAbilitySystemComponent::GrantAbilityByClass(
	TSubclassOf<UGameplayAbility> AbilityClass, int32 Level, EAbilityInputID InInputID)
{
	if (!AbilityClass || !GetOwner() || !GetOwner()->HasAuthority())
	{
		return FGameplayAbilitySpecHandle();
	}

	// 和初始能力同一条路：引擎只在 GiveAbility 里按 AbilityTriggers 建「事件→能力」映射，授予前先刷一次
	SyncAbilityTriggersBeforeGrant(AbilityClass.Get());
	return GiveAbility(FGameplayAbilitySpec(AbilityClass, Level, (int32)InInputID, nullptr));
}

void UGeAbilitySystemComponent::ApplyFullStatsEffect()
{
	AuthApplyGameplayEffect(UGE_FullStats::StaticClass());
}

void UGeAbilitySystemComponent::ApplyDialogStatsEffect()
{
	if (AbilitySystemGenerics && AbilitySystemGenerics->GetDialogStatsEffect())
	{
		AuthApplyGameplayEffect(AbilitySystemGenerics->GetDialogStatsEffect());
	}
}

void UGeAbilitySystemComponent::AuthApplyGameplayEffect(TSubclassOf<UGameplayEffect> GameplayEffect, int Level)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		FGameplayEffectSpecHandle SpecHandle = MakeOutgoingSpec(GameplayEffect, Level, MakeEffectContext());
		ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
	}
}

UInputMappingContext* UGeAbilitySystemComponent::GetInputMappingContext() const
{
	return AbilitySystemGenerics ? AbilitySystemGenerics->GetGameplayInputMappingContext() : nullptr;
}

const TArray<FGeAbilityInputEntry>& UGeAbilitySystemComponent::GetGameplayAbilityInputActions() const
{
	// 没配 PA 时返回一个静态空表：调用方（角色的绑定循环）不用再判空
	static const TArray<FGeAbilityInputEntry> EmptyInputActions;
	return AbilitySystemGenerics ? AbilitySystemGenerics->GetGameplayAbilityInputActions() : EmptyInputActions;
}

void UGeAbilitySystemComponent::BeginPlay()
{
	Super::BeginPlay();

	// 注册之前就已经带着 tag 的情况（GE 在 BeginPlay 前挂上、或 tag 从别的途径加上）：
	// 事件不会替我们补发一次，所以这里主动把初始值同步过来。
	bInCombat = HasMatchingGameplayTag(StatsTags::Ge_Stats_InCombat);
	bGroundWalking = HasMatchingGameplayTag(StatsTags::Ge_Stats_Walking);
	bGroundSprinting = HasMatchingGameplayTag(StatsTags::Ge_Stats_Sprinting);
	// 战斗状态的唯一监听点（以前在 UGeLocomotionComponent 上，职责越界，已挪到这里）。
	// 注意是「注册回调」，不是「立刻取一次值」：BeginPlay 之后 tag 变化都会推到 HandleInCombatTagChanged。
	InCombatTagHandle = RegisterGameplayTagEvent(StatsTags::Ge_Stats_InCombat).AddUObject(
		this, &ThisClass::HandleInCombatTagChanged
	);
	GroundWalkingTagHandle = RegisterGameplayTagEvent(StatsTags::Ge_Stats_Walking).AddUObject(
		this, &ThisClass::HandleGroundWalkingTagChanged
	);
	GroundSprintingTagHandle = RegisterGameplayTagEvent(StatsTags::Ge_Stats_Sprinting).AddUObject(
		this, &ThisClass::HandleGroundSprintingTagChanged
	);


	// 游泳状态的统一收尾：出水时把整组游泳能力（冲刺 / 下潜）取消掉。
	// 各能力的 ActivationRequiredTags 只决定「能不能激活」，不会取消已经激活的能力，
	// 所以「出水后能力还挂着 tag 和速度 GE 留在岸上」这件事必须在这里兜。
	SwimmingTagHandle = RegisterGameplayTagEvent(StatsTags::Ge_Stats_Swimming).AddUObject(
		this, &ThisClass::HandleSwimmingTagChanged
	);

	ClimbingTagHandle = RegisterGameplayTagEvent(StatsTags::Ge_Stats_Climbing).AddUObject(
		this, &ThisClass::HandleClimbingTagChanged
	);
}

void UGeAbilitySystemComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (InCombatTagHandle.IsValid())
	{
		UnregisterGameplayTagEvent(InCombatTagHandle, StatsTags::Ge_Stats_InCombat);
		InCombatTagHandle.Reset();
	}

	if (SwimmingTagHandle.IsValid())
	{
		UnregisterGameplayTagEvent(SwimmingTagHandle, StatsTags::Ge_Stats_Swimming);
		SwimmingTagHandle.Reset();
	}

	if (ClimbingTagHandle.IsValid())
	{
		UnregisterGameplayTagEvent(ClimbingTagHandle, StatsTags::Ge_Stats_Climbing);
		ClimbingTagHandle.Reset();
	}

	Super::EndPlay(EndPlayReason);
}

void UGeAbilitySystemComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, LockTarget);
}

void UGeAbilitySystemComponent::InitializeBaseAttributes()
{
	if (!AbilitySystemGenerics || !AbilitySystemGenerics->GetBaseStatDataTable() ||
		!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	ApplyBaseStatRow(ResolveIdentityTag());
}

bool UGeAbilitySystemComponent::ReinitializeBaseAttributes()
{
	if (!AbilitySystemGenerics || !AbilitySystemGenerics->GetBaseStatDataTable() ||
		!GetOwner() || !GetOwner()->HasAuthority())
	{
		return false;
	}

	return ApplyBaseStatRow(ResolveIdentityTag());
}

FGameplayTag UGeAbilitySystemComponent::ResolveIdentityTag() const
{
	// 行是「身份 tag → 数值」：身份问 owner（塔的 ActorTag / 角色的 CharacterTag 都由 IGeActorIdentity 暴露），
	// ASC 不存副本
	const IGeActorIdentity* Identity = Cast<IGeActorIdentity>(GetOwner());
	return Identity ? Identity->GetIdentityTag() : FGameplayTag();
}

bool UGeAbilitySystemComponent::ApplyBaseStatRow(const FGameplayTag& IdentityTag)
{
	const FBaseStats* BaseStats = FindBaseStatRow(AbilitySystemGenerics->GetBaseStatDataTable(), IdentityTag);
	if (!BaseStats)
	{
		// 没行 = 全 0 属性（0 血、0 射程、免费塔），而且不会崩，所以必须打出来。
		// 行键只有 tag：tag 没设 / 表里没这行都会走到这里
		Debug::Print(
			FString::Printf(TEXT("[GAS] %s 的属性行找不到（身份 tag「%s」），属性全 0"),
				*GetOwner()->GetName(),
				*IdentityTag.ToString()),
			TEXT("GAS.MissingStatRow"),
			8.f,
			FColor::Orange);
		return false;
	}

	SetNumericAttributeBase(UGeAttributeSetBase::GetMaxHealthAttribute(), BaseStats->BaseMaxHealth);
	SetNumericAttributeBase(UGeAttributeSetBase::GetMaxEnergyAttribute(), BaseStats->BaseMaxEnergy);
	SetNumericAttributeBase(UGeAttributeSetBase::GetAttackDamageAttribute(), BaseStats->BaseAttackDamage);
	SetNumericAttributeBase(UGeAttributeSetBase::GetAttackRangeAttribute(), BaseStats->BaseAttackRange);
	SetNumericAttributeBase(UGeAttributeSetBase::GetAttackIntervalAttribute(), BaseStats->BaseAttackInterval);
	SetNumericAttributeBase(UGeAttributeSetBase::GetTurnSpeedAttribute(), BaseStats->BaseTurnSpeed);
	SetNumericAttributeBase(UGeAttributeSetBase::GetArmorAttribute(), BaseStats->BaseArmor);
	SetNumericAttributeBase(UGeAttributeSetBase::GetMoveSpeedAttribute(), BaseStats->BaseMoveSpeed);
	SetNumericAttributeBase(UGeAttributeSetBase::GetFlySpeedAttribute(), BaseStats->BaseFlySpeed);
	SetNumericAttributeBase(UGeAttributeSetBase::GetSwimSpeedAttribute(), BaseStats->BaseSwimSpeed);
	SetNumericAttributeBase(UGeAttributeSetBase::GetMoveAccelerationAttribute(), BaseStats->BaseMoveAcceleration);
	SetNumericAttributeBase(UGeAttributeSetBase::GetWeightLimitAttribute(), BaseStats->BaseWeightLimit);
	SetNumericAttributeBase(UGeAttributeSetBase::GetGoldAttribute(), BaseStats->BaseGold);

	if (GetAttributeSubobject(UGeAttributeSetHero::StaticClass()))
	{
		SetNumericAttributeBase(UGeAttributeSetHero::GetStrengthAttribute(), BaseStats->Strength);
		SetNumericAttributeBase(UGeAttributeSetHero::GetStrengthGrowthRateAttribute(), BaseStats->StrengthGrowthRate);
		SetNumericAttributeBase(UGeAttributeSetHero::GetIntelligenceAttribute(), BaseStats->Intelligence);
		SetNumericAttributeBase(
			UGeAttributeSetHero::GetIntelligenceGrowthRateAttribute(), BaseStats->IntelligenceGrowthRate
		);
	}

	return true;
}

void UGeAbilitySystemComponent::InitializeBaseGameplayEffects()
{
	if (!AbilitySystemGenerics || !GetOwner() || !GetOwner()->HasAuthority()) return;

	for (const TSubclassOf<UGameplayEffect>& EffectClass : AbilitySystemGenerics->GetInitialGameplayEffects())
	{
		AuthApplyGameplayEffect(EffectClass);
	}
}

void UGeAbilitySystemComponent::GiveInitialAbilities()
{
	if (!AbilitySystemGenerics || !GetOwner() || !GetOwner()->HasAuthority()) return;

	// 三张表统一成同一种形状：同一个 InputID 出现几条，就给几个独立的 AbilitySpec。
	//
	// 这里是「按运动状态分 GA」的关键：地面冲刺 / 飞行加速 / 游泳冲刺 都写同一个 InputID，
	// 三条一起常驻，具体谁激活由各自的 Tag 门控决定：
	// - 自己声明的 ActivationRequiredTags / ActivationBlockedTags；
	// - 或者被当前模式能力（如 GA_Fly）的 BlockAbilitiesWithTag 挡住。
	// 引擎的 AbilityLocalInputPressed 会遍历所有同 InputID 的 spec 逐个 TryActivateAbility，
	// 所以不需要在这里挑一个，也不需要运行时 Give/Remove 换能力。
	TArray<FGeAbilitySpecEntry> AllEntries;
	AllEntries.Reserve(
		Abilities.Num() + BasicAbilities.Num() + AbilitySystemGenerics->GetCommonAbilities().Num()
	);
	AllEntries.Append(Abilities);
	AllEntries.Append(BasicAbilities);
	AllEntries.Append(AbilitySystemGenerics->GetCommonAbilities());

	for (const FGeAbilitySpecEntry& Entry : AllEntries)
	{
		if (!Entry.AbilityClass) continue;

		// 注意：GiveAbility 不去重，同一条重复配置会得到两个 spec（按一次输入会跑两遍）
		SyncAbilityTriggersBeforeGrant(Entry.AbilityClass.Get());
		GiveAbility(FGameplayAbilitySpec(Entry.AbilityClass, Entry.Level, (int32)Entry.InputID, nullptr));
	}

	for (const TSubclassOf<UGameplayAbility>& PassiveAbility : AbilitySystemGenerics->GetPassiveAbilities())
	{
		SyncAbilityTriggersBeforeGrant(PassiveAbility.Get());
		GiveAbility(FGameplayAbilitySpec(PassiveAbility, 1, -1, nullptr));
	}
}

void UGeAbilitySystemComponent::SyncAbilityTriggersBeforeGrant(const UClass* AbilityClass)
{
	// CDO 是模块加载时建的，那时表还没加载（PostInitProperties 里查不到行）：
	// 授予前现刷一次，「事件 → 能力」的映射由引擎在 GiveAbility 里按 AbilityTriggers 建，授予后就补不了了
	if (UGeGameplayAbilityBase* AbilityCDO = Cast<UGeGameplayAbilityBase>(
		AbilityClass ? AbilityClass->GetDefaultObject() : nullptr))
	{
		AbilityCDO->SyncFromAbilityDef();
	}
}

const FBaseStats* UGeAbilitySystemComponent::FindBaseStatRow(
	const UDataTable* Table, const FGameplayTag& InActorTag) const
{
	if (!Table || !InActorTag.IsValid())
	{
		return nullptr;
	}

	// 行键只有身份 tag 一个：「三座塔一个类」这种变体靠它区分，也就不存在「按类猜错行」的余地
	for (const TPair<FName, uint8*>& DataPair : Table->GetRowMap())
	{
		const FBaseStats* Row = reinterpret_cast<const FBaseStats*>(DataPair.Value);
		if (Row && Row->ActorTag == InActorTag)
		{
			return Row;
		}
	}

	return nullptr;
}

void UGeAbilitySystemComponent::HealthUpdated(const FOnAttributeChangeData& ChangeData)
{
	if (!AbilitySystemGenerics || !GetOwner() || !GetOwner()->HasAuthority()) return;

	bool bFound = false;
	float MaxHealth = GetGameplayAttributeValue(UGeAttributeSetBase::GetMaxHealthAttribute(), bFound);
	if (bFound && ChangeData.NewValue >= MaxHealth)
	{
		if (!HasMatchingGameplayTag(StatsTags::Ge_Stats_Health_Full))
		{
			// 只在本地执行Tag添加
			AddLooseGameplayTag(StatsTags::Ge_Stats_Health_Full);
		}
	}
	else
	{
		RemoveLooseGameplayTag(StatsTags::Ge_Stats_Health_Full);
	}

	if (ChangeData.NewValue <= 0.f)
	{
		if (!HasMatchingGameplayTag(StatsTags::Ge_Stats_Health_Empty))
		{
			AddLooseGameplayTag(StatsTags::Ge_Stats_Health_Empty);

			AuthApplyGameplayEffect(UGE_Stats_Death::StaticClass());

			FGameplayEventData DeadAbilityEventData;
			if (ChangeData.GEModData)
			{
				DeadAbilityEventData.ContextHandle = ChangeData.GEModData->EffectSpec.GetContext();
			}

			UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
				GetOwner(), EventTags::Ge_Event_Dead, DeadAbilityEventData
			);
		}
	}
	else
	{
		RemoveLooseGameplayTag(StatsTags::Ge_Stats_Health_Empty);
	}
}

void UGeAbilitySystemComponent::EnergyUpdated(const FOnAttributeChangeData& ChangeData)
{
	if (!AbilitySystemGenerics || !GetOwner() || !GetOwner()->HasAuthority()) return;

	bool bFound = false;
	float MaxMana = GetGameplayAttributeValue(UGeAttributeSetBase::GetMaxEnergyAttribute(), bFound);
	if (bFound && ChangeData.NewValue >= MaxMana)
	{
		if (!HasMatchingGameplayTag(StatsTags::Ge_Stats_Energy_Full))
		{
			// 只在本地执行Tag添加
			AddLooseGameplayTag(StatsTags::Ge_Stats_Energy_Full);
		}
	}
	else
	{
		RemoveLooseGameplayTag(StatsTags::Ge_Stats_Energy_Full);
	}

	if (ChangeData.NewValue <= 0.f)
	{
		if (!HasMatchingGameplayTag(StatsTags::Ge_Stats_Energy_Empty))
		{
			AddLooseGameplayTag(StatsTags::Ge_Stats_Energy_Empty);
		}
	}
	else
	{
		RemoveLooseGameplayTag(StatsTags::Ge_Stats_Energy_Empty);
	}
}

/**********************************************************************/
/*                         Ground Locomotion                          */
/**********************************************************************/

void UGeAbilitySystemComponent::HandleGroundWalkingTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	const bool bNewInWalking = NewCount > 0;
	if (bGroundWalking == bNewInWalking)
	{
		return;
	}

	bGroundWalking = bNewInWalking;
}

void UGeAbilitySystemComponent::HandleGroundSprintingTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	const bool bNewInSprinting = NewCount > 0;
	if (bGroundSprinting == bNewInSprinting)
	{
		return;
	}

	bGroundSprinting = bNewInSprinting;
}

/**********************************************************************/
/*                               Combat                               */
/**********************************************************************/

void UGeAbilitySystemComponent::HandleInCombatTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	const bool bNewInCombat = NewCount > 0;
	if (bInCombat == bNewInCombat)
	{
		return;
	}

	bInCombat = bNewInCombat;
}

/**********************************************************************/
/*                                Swim                                */
/**********************************************************************/

void UGeAbilitySystemComponent::HandleSwimmingTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	// NewOrRemoved 语义下只有 0 ↔ N 才回调：NewCount > 0 是刚进水，不用管
	if (NewCount > 0)
	{
		Debug::Print(TEXT("[ASC] Ge.Stats.Swimming 添加（入水），取消地面组能力"),
				 TEXT("ASC.SwimAdded"), 3.f, FColor::Cyan);
		
		FGameplayTagContainer GroundAbilityTags;
		GroundAbilityTags.AddTag(AbilityTags::Ge_Ability_Group_Ground);
		CancelAbilities(&GroundAbilityTags);
		return;
	}

	Debug::Print(TEXT("[ASC] Ge.Stats.Swimming 移除（出水），取消游泳组能力"),
				 TEXT("ASC.SwimRemoved"), 3.f, FColor::Cyan);

	// 两端都调：
	// - 客户端那份是本地预测激活的，必须当场收尾，等服务器 RTT 回来手感会「飘一下」；
	// - 服务器取消后走 ClientEndAbility 复制给客户端，客户端取消后走 ServerEndAbility 回传，
	//   重复的结束请求由 UGameplayAbility::IsEndAbilityValid 挡掉，不会真的结束两次。
	FGameplayTagContainer SwimAbilityTags;
	SwimAbilityTags.AddTag(AbilityTags::Ge_Ability_Group_Swim);
	CancelAbilities(&SwimAbilityTags);
}

/**********************************************************************/
/*                               Climb                                */
/**********************************************************************/

void UGeAbilitySystemComponent::HandleClimbingTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	if (NewCount > 0)
	{
		FGameplayTagContainer CancelAbilityTags;
		CancelAbilityTags.AddTag(AbilityTags::Ge_Ability_Group_Ground);
		CancelAbilityTags.AddTag(AbilityTags::Ge_Ability_Group_Fly);
		CancelAbilities(&CancelAbilityTags);
	}
}

/**********************************************************************/
/*                          Cached Animation                          */
/**********************************************************************/

void UGeAbilitySystemComponent::UpdateMontageMap(FGameplayTag InTag, const TSoftObjectPtr<UAnimMontage>& InMontage)
{
	if (!InTag.IsValid()) return;
	if (MontageMap.Contains(InTag))
	{
		MontageMap[InTag] = InMontage;
	}
	else
	{
		MontageMap.Add(InTag, InMontage);
	}
}

void UGeAbilitySystemComponent::PreLoadMontages()
{
	TArray<FSoftObjectPath> AssetsToLoad;

	for (const auto& Pair : MontageMap)
	{
		if (!Pair.Value.IsNull())
		{
			AssetsToLoad.Add(Pair.Value.ToSoftObjectPath());
		}
	}

	if (AssetsToLoad.IsEmpty())
	{
		return;
	}

	TSharedPtr<FStreamableHandle> MontageLoadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(
		AssetsToLoad,
		FStreamableDelegate::CreateUObject(
			this,
			&UGeAbilitySystemComponent::OnMontagesLoaded
		)
	);
}

void UGeAbilitySystemComponent::OnMontagesLoaded()
{
	bMontagesLoaded = true;
}

/**********************************************************************/
/*                            Presentation                            */
/**********************************************************************/

void UGeAbilitySystemComponent::NetMulticast_PlayLocalCue_Implementation(
	FGameplayTag CueTag, FVector Location, float Magnitude, FVector Normal)
{
	GeGameplayCue::ExecuteLocal(
		GetOwner(), CueTag, GeGameplayCue::MakeParams(GetOwner(), Location, Magnitude, Normal));
}
