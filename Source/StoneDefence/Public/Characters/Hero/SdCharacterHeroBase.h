// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InputActionValue.h"
#include "Characters/SdCharacterBase.h"
#include "Datas/PrimaryDataAssets/PA_CharacterDefinition.h"
#include "Interfaces/FaceSculpting.h"
#include "SdCharacterHeroBase.generated.h"

class UGeAttributeSetHero;
enum class EAbilityInputID : uint8;
class UInputAction;
class UCameraComponent;
class USpringArmComponent;

UCLASS()
class STONEDEFENCE_API ASdCharacterHeroBase : public ASdCharacterBase, public IFaceSculpting
{
	GENERATED_BODY()

public:
	ASdCharacterHeroBase(const FObjectInitializer& ObjectInitializer);

	virtual void PawnClientRestart() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:
	virtual void PostInitializeComponents() override;

	virtual void BeginPlay() override;

	UPROPERTY()
	int32 CachedOwnerUserId = INDEX_NONE;

public:
	FORCEINLINE int32 GetCachedOwnerUserId() const { return CachedOwnerUserId; }

	/**********************************************************************/
	/*                                GAS                                 */
	/**********************************************************************/
protected:
	virtual void BindGASChangeDelegates() override;
	virtual void UnBindGASChangeDelegates() override;

	UPROPERTY()
	UGeAttributeSetHero* HeroAttributeSet;

	/**********************************************************************/
	/*                          Switch Character                          */
	/**********************************************************************/
protected:
	/** EventTags::Ge_Event_SwitchCharacter 的处理入口（由 UGA_SwitchCharacter 发出） */
	void HandleSwitchCharacterEvent(FGameplayTag GameplayTag, const FGameplayEventData* GameplayEventData);

	/** 请求切换到 InSlotIndex 对应的队友；客户端调用会自动走 Server RPC */
	void RequestSwitchCharacter(int32 InSlotIndex);

	UFUNCTION(Server, Reliable)
	void Server_SwitchCharacter(int32 InSlotIndex);

	/** 真正执行换人：销毁自己 + 生成新角色。只在 Server 上有效 */
	void PerformSwitchCharacter(int32 InSlotIndex);

	FDelegateHandle SwitchCharacterEventHandle;

	/**********************************************************************/
	/*                           Camera View                              */
	/**********************************************************************/
private:
	UPROPERTY(VisibleDefaultsOnly, Category="View")
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleDefaultsOnly, Category="View")
	UCameraComponent* ViewCamera;
	
	/**********************************************************************/
	/*                              Input                                 */
	/**********************************************************************/
private:
	UPROPERTY(EditDefaultsOnly, Category="Input")
	UInputAction* JumpInputAction;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	UInputAction* LookInputAction;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	UInputAction* MoveInputAction;

	void HandleLookInput(const FInputActionValue& InputActionValue);
	void HandleMoveInput(const FInputActionValue& InputActionValue);

	/** 空格按下：地面/空中的跳跃 + 攀爬入口（游泳里的上浮不在这里） */
	void HandleJumpInput();

	/** 空格按住：游泳里的上浮（Ascend），和 GA_Swim_Dive 的下潜对称 */
	void HandleSwimAscendInput();

	void HandleAbilityInput(const FInputActionValue& InputActionValue, EAbilityInputID InputID);

	/**
	 * 每个 InputID 上当前被按住的 IA 个数。
	 * 一个 InputID 可以挂多个 IA（不同模式 IMC 用不同的键喂同一个能力槽），
	 * 只在 0→1 转发 Pressed、1→0 转发 Released，否则按住两个键时能力会被提前结束。
	 */
	TMap<EAbilityInputID, int32> HeldAbilityInputCounts;

	/**********************************************************************/
	/*                          Face Sculpting                            */
	/**********************************************************************/
protected:
	UFUNCTION(Server, Reliable)
	void Server_UpdateFaceSculpting(int32 InUserId);

	UPROPERTY(EditDefaultsOnly, Category="Face Sculpting")
	bool bNeedFaceSculpt;

public:
	void CallServerUpdateFaceSculpting();

	UFUNCTION(Client, Reliable)
	void Client_UpdateFaceSculpting(const FString& InFigureString);

	FORCEINLINE bool IsNeedFaceSculpt() const { return bNeedFaceSculpt; }
};
