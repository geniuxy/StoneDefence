// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GeniuxyGASType.h"
#include "Abilities/Core/GeGameplayAbilityBase.h"
#include "GA_Climb_Hop.generated.h"

enum class EInputDirection : uint8;
class UAnimMontage;
/**
 * 爬墙时的跳跃，默认八向。
 *
 * 方向用角色自身的右 / 上轴算（贴墙时这两个轴张开的正是墙面平面），输入角度按 45° 分扇区，
 * 斜着按就落到斜向那一档。某个角色没有斜向蒙太奇时，PreLoadMontage() 里自动退回主轴方向，
 * 位移方向一起改 —— 所以只有四向动画的角色用同一份代码也能跑。
 */
UCLASS()
class GENIUXYGAS_API UGA_Climb_Hop : public UGeGameplayAbilityBase
{
	GENERATED_BODY()

public:
	UGA_Climb_Hop();

	/** 方向先算好：蒙太奇是按方向取的，必须在 PreLoadMontage() 之前 */
	virtual bool PrepareActivation() override;

	virtual void OnActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData
	) override;

	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled
	) override;

	virtual bool PreLoadMontage() override;

private:
	/** 算方向（八向或四向）、定出世界位移方向；返回 false 说明这个角色没法跳 */
	bool BuildHopContext();

	/** 输入角度取最近的一档：45° 一档是八向，90° 一档是四向 */
	EInputDirection SnapDirectionFromAngle(float InAngle, bool bAllowDiagonal) const;

	/** 当前输入在四向里对应的方向（斜向取更贴近的那根轴），回退时也用它 */
	EInputDirection GetCardinalDirection() const;

	/** 按 HopDirection 更新世界位移方向：斜向走 45°，退回四向时就只走主轴 */
	void UpdateHopWorldDirection();

	/** 指定方向对应的蒙太奇 Tag（没配返回无效 Tag） */
	FGameplayTag GetHopMontageTag(EInputDirection InDirection) const;

	/** 指定方向能不能取到并加载出蒙太奇；拿不到返回 nullptr，不打日志 */
	UAnimMontage* TryLoadMontage(EInputDirection InDirection);

	void PlayHopMontage();

	void StartFallbackDash();

	UFUNCTION()
	void HandleMontageFinished();

	/** 蒙太奇被打断：别再等位移了，直接收尾 */
	UFUNCTION()
	void HandleMontageCancelled();

	UFUNCTION()
	void HandleDashFinished();

	/** 动画和位移都做完了才结束能力 */
	void TryFinishAbility();

	/**********************************************************************/
	/*                            Montage Config                          */
	/**********************************************************************/
	/** 方向 -> MontageMap 里的 Tag；斜向那四档留空也能用（会自动退回主轴） */
	UPROPERTY(EditDefaultsOnly, Category = "Hop|Montage", meta = (Categories = "Ge.Montage"))
	TMap<EInputDirection, FGameplayTag> HopMontageTags;

	/** 位移距离（bUseMontageRootMotion 打开时才会被动画的位移取代）；填 0 表示只播动画不位移 */
	UPROPERTY(EditDefaultsOnly, Category = "Hop|Movement", meta = (ClampMin = "0"))
	float HopDistance = 150.f;

	/** 兜底位移的时长 */
	UPROPERTY(EditDefaultsOnly, Category = "Hop|Movement", meta = (ClampMin = "0.01"))
	float HopDuration = 0.35f;

	/**
	 * 位移由谁负责。
	 * - false（默认）：蒙太奇只负责表现（播放时把动画 RootMotion 的位移缩放成 0），
	 *   位移一律按 HopDistance / HopDuration 推。各向距离可控，也不受动画有没有 RootMotion 影响。
	 * - true：交给蒙太奇自带的 RootMotion 位移（动画里得有位移轨，否则角色不会动）。
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Hop|Movement")
	bool bUseMontageRootMotion = false;

	/** 关掉就把斜向输入直接归到主轴（给确定没有对角动画的角色用，省得每次都走一次回退） */
	UPROPERTY(EditDefaultsOnly, Category = "Hop|Direction")
	bool bAllowEightWayHop = true;

	/** 一点方向输入都没有时往哪跳 */
	UPROPERTY(EditDefaultsOnly, Category = "Hop|Direction")
	EInputDirection DefaultHopDirection = EInputDirection::Forward;

	/**********************************************************************/
	/*                              Runtime                               */
	/**********************************************************************/
private:
	UPROPERTY()
	UAnimMontage* HopMontage = nullptr;

	EInputDirection HopDirection = EInputDirection::Forward;

	/** 输入角度：0 = 上 / 90 = 右 / 180 = 下 / 270 = 左（相对角色自身的右 / 上轴） */
	float HopInputAngle = 0.f;

	/** 角色自身的右 / 上轴，算角度和世界方向都靠它们 */
	FVector HopRefRight = FVector::RightVector;
	FVector HopRefUp = FVector::UpVector;

	/** 世界空间位移方向（已收敛到 45° 的整数档） */
	FVector HopWorldDirection = FVector::ForwardVector;

	bool bMontageFinished = true;
	bool bDashFinished = true;
};
