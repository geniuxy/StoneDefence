// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GeniuxyGASType.generated.h"

class UGameplayAbility;
class UInputAction;

UENUM(BlueprintType)
enum class EAbilityInputID : uint8
{
	None UMETA(DisplayName="None"),
	BasicAttack UMETA(DisplayName="Basic Attack"),
	Aim UMETA(DisplayName="Aim"),
	AbilityOne UMETA(DisplayName="Ability One"),
	AbilityTwo UMETA(DisplayName="Ability Two"),
	AbilityThree UMETA(DisplayName="Ability Three"),
	AbilityFour UMETA(DisplayName="Ability Four"),
	AbilityFive UMETA(DisplayName="Ability Five"),
	AbilitySix UMETA(DisplayName="Ability Six"),
	Confirm UMETA(DisplayName="Confirm"),
	Cancel UMETA(DisplayName="Cancel"),
	Sprint UMETA(DisplayName="Sprint"),
	LockTarget UMETA(DisplayName="LockTarget"),
	SummonMount UMETA(DisplayName="SummonMount"),
	Tab UMETA(DisplayName="Tab"),
	Drop UMETA(DisplayName="Drop / Climb Down"),
	Ctrl UMETA(DisplayName="Ctrl"),
	Dodge UMETA(DisplayName="Dodge"),
	T UMETA(DisplayName="T"),
	Space UMETA(DisplayName="Space"),
};

/**
 * 一条「能力条目」：InputID + 能力类 + 等级。
 *
 * 为什么不继续用 TMap<EAbilityInputID, TSubclassOf<UGameplayAbility>>：
 * TMap 的键天然唯一，一个 InputID 只能挂一个 GA；而实际需要的是
 * 「同一个键，在地面 / 飞行 / 游泳状态下触发不同的 GA」。
 * 改成数组后同一个 InputID 可以有多条，每条都 Give 成独立的 AbilitySpec。
 *
 * 为什么不需要自己写「按状态选一个」：
 * 引擎的 UAbilitySystemComponent::AbilityLocalInputPressed 本来就会遍历所有 InputID
 * 相同的 spec 逐个 TryActivateAbility，谁的门控过了谁激活。门控有三把现成的锁：
 * - ActivationRequiredTags / ActivationBlockedTags：按 ASC 上的 Tag 判断能不能激活；
 * - 别人的 BlockAbilitiesWithTag / CancelAbilitiesWithTag：模式能力存活期间禁掉/打断整组能力。
 */
USTRUCT(BlueprintType)
struct FGeAbilitySpecEntry
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, Category = "Ability")
	EAbilityInputID InputID = EAbilityInputID::None;

	UPROPERTY(EditDefaultsOnly, Category = "Ability")
	TSubclassOf<UGameplayAbility> AbilityClass;

	/** 0 级 = 可学习但未学会（对应旧的 Abilities），1 级 = 初始可用（对应旧的 BasicAbilities） */
	UPROPERTY(EditDefaultsOnly, Category = "Ability", meta = (ClampMin = "0"))
	int32 Level = 1;

	/**
	 * 纯编辑器注释，标明这条属于哪个状态（例：地面冲刺 / 飞行加速），不参与任何逻辑。
	 * 真正的门控写在 GA 自己的 AbilityTags / ActivationRequiredTags 上，
	 * 保持「一条能力的状态要求只有一个真源」。
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Ability")
	FString EditorComment;
};

/**
 * 一个能力输入槽的键位：InputID + 这个槽上的所有 InputAction。
 *
 * 为什么不用 TMap<EAbilityInputID, TArray<UInputAction*>>：UHT 不允许 TArray 做 TMap 的值
 * （map 值类型没有 CanBeContainerValue），所以拆成结构体数组，顺带和 CommonAbilities 一个写法。
 *
 * 为什么一个槽要挂多个 IA：不同移动模式的 IMC 可以用不同的键喂同一个 InputID，
 * 能力那边仍按 Tag 门控二选一。注意**所有模式会用到的 IA 都必须在这里列全** ——
 * 绑定只在 SetupPlayerInputComponent 里做一次，IMC 只决定哪几个键现在有效。
 */
USTRUCT(BlueprintType)
struct FGeAbilityInputEntry
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	EAbilityInputID InputID = EAbilityInputID::None;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TArray<UInputAction*> InputActions;
};

/**
 * 闪避 / 爬墙跳跃共用的方向。
 *
 * - 地面闪避、飞行闪避用前四个：前 / 后 / 左 / 右（飞行时 Forward 就是蒙太奇里的 U，Backward 是 D）
 * - 后四个是斜向，目前只有爬墙跳跃（GA_Climb_Hop）会用；旧角色的表里只填四向就行
 */
UENUM(BlueprintType)
enum class EInputDirection : uint8
{
	Forward UMETA(DisplayName = "Forward / Up"),
	Backward UMETA(DisplayName = "Backward / Down"),
	Left UMETA(DisplayName = "Left"),
	Right UMETA(DisplayName = "Right"),

	/* 只有八向才会用到；没配资源的角色由 GA_Climb_Hop 退回上面四个 */
	ForwardLeft UMETA(DisplayName = "Forward-Left / Up-Left"),
	ForwardRight UMETA(DisplayName = "Forward-Right / Up-Right"),
	BackwardLeft UMETA(DisplayName = "Backward-Left / Down-Left"),
	BackwardRight UMETA(DisplayName = "Backward-Right / Down-Right")
};

USTRUCT(BlueprintType)
struct FBaseStats : public FTableRowBase
{
	GENERATED_BODY()

	/**
	 * 行键（唯一）：宿主通过 `IGeActorIdentity::GetIdentityTag()` 报上来的身份 tag，行名建议也写成 tag 名。
	 * 同一个类要有多套数值时只能靠它（三座法师塔一个类）；宿主没设 tag 就查不到行，属性全 0。
	 */
	UPROPERTY(EditAnywhere)
	FGameplayTag ActorTag;

	UPROPERTY(EditAnywhere)
	float Strength = 0.f;

	UPROPERTY(EditAnywhere)
	float Intelligence = 0.f;

	UPROPERTY(EditAnywhere)
	float StrengthGrowthRate = 0.f;

	UPROPERTY(EditAnywhere)
	float IntelligenceGrowthRate = 0.f;

	UPROPERTY(EditAnywhere)
	float BaseMaxHealth = 0.f;

	UPROPERTY(EditAnywhere)
	float BaseMaxEnergy = 0.f;

	UPROPERTY(EditAnywhere)
	float BaseAttackDamage = 0.f;

	UPROPERTY(EditAnywhere)
	float BaseAttackRange = 0.f;

	UPROPERTY(EditAnywhere)
	float BaseAttackInterval = 0.f;

	UPROPERTY(EditAnywhere)
	float BaseTurnSpeed = 0.f;

	UPROPERTY(EditAnywhere)
	float BaseArmor = 0.f;

	UPROPERTY(EditAnywhere)
	float BaseMoveSpeed = 0.f;

	UPROPERTY(EditAnywhere)
	float BaseFlySpeed = 600.f;

	UPROPERTY(EditAnywhere)
	float BaseSwimSpeed = 300.f;

	UPROPERTY(EditAnywhere)
	float BaseMoveAcceleration = 2048.f;

	UPROPERTY(EditAnywhere)
	float BaseWeightLimit = 200.f;

	UPROPERTY(EditAnywhere)
	float BaseGold = 300.f;
};
