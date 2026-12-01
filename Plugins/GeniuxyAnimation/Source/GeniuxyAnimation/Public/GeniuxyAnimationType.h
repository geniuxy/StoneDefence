#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

#include "GeniuxyAnimationType.generated.h"

USTRUCT(BlueprintType)
struct FCharacterMontageEntry
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly)
	FGameplayTag ActionTag;

	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UAnimMontage> Montage;

	UPROPERTY(EditDefaultsOnly)
	FName StartSection;

	UPROPERTY(EditDefaultsOnly)
	float PlayRate = 1.0f;

	UPROPERTY(EditDefaultsOnly)
	FGameplayTagContainer RequiredTags;
};

/**
 * 移动模式（Locomotion Mode）。
 *
 * 和「战斗状态」是两件正交的事：可以边飞边战斗、边游边战斗，
 * 所以不要再把它们合并进同一个枚举（旧做法会导致 Fly tag 一掉就把战斗状态清成 NORMAL）。
 *
 * 这个枚举驱动主 ABP 里的 BlendListByEnum，值顺序即引脚顺序，改动会打断已连好的引脚，
 * 因此只在末尾追加，不要插在中间。
 */
UENUM(BlueprintType)
enum class EGeLocomotionMode : uint8
{
	Ground UMETA(DisplayName="Ground"),
	Fly UMETA(DisplayName="Fly"),
	Swim UMETA(DisplayName="Swim"),
	Climb UMETA(DisplayName="Climb")
};

UENUM(BlueprintType)
namespace ECustomMovementMode
{
	enum Type : uint8
	{
		MOVE_Climb UMETA(DisplayName = "Climb Mode")
	};
}

class UInputMappingContext;

/**
 * 某个移动模式专用的键位方案（由 UGeLocomotionComponent 在切模式时挂上/拆掉）。
 *
 * 允许同一模式配多条，是为了把「模式基础键位」和「临时/实验性键位」分开：
 * 拆的时候成组拆，不用为了加一个键去动共用资产。
 */
USTRUCT(BlueprintType)
struct FGeLocomotionInputMapping
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, Category="Geniuxy|Input")
	EGeLocomotionMode Mode = EGeLocomotionMode::Ground;

	UPROPERTY(EditDefaultsOnly, Category="Geniuxy|Input")
	UInputMappingContext* MappingContext = nullptr;

	/** 越大越优先（Enhanced Input 按优先级排映射表）。基础键位是 0，模式键位默认压在它上面 */
	UPROPERTY(EditDefaultsOnly, Category="Geniuxy|Input")
	int32 Priority = 1;
};
