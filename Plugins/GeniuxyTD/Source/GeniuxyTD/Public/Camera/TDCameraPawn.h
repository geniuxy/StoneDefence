// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "TDCameraPawn.generated.h"

class USpringArmComponent;
class UCameraComponent;

/**
 * TD 俯视相机：WASD / 鼠标贴边平移，滚轮拉近拉远。
 * 只用 BindAxisKey 绑滚轮、不碰 EnhancedInput 资产，拷到别的工程不用重配 IMC。
 */
UCLASS()
class GENIUXYTD_API ATDCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	ATDCameraPawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	FORCEINLINE UCameraComponent* GetCamera() const { return Camera; }

	/**********************************************************************/
	/*                            Camera Shake                            */
	/**********************************************************************/
public:
	/** 基地受击等外部事件加一次震屏：Strength 单位 cm，按 ShakeDuration 衰减 */
	void AddShake(float Strength);

private:
	/** Tick 里推进衰减，把偏移写到相机相对位置上；没震时不动它 */
	void UpdateShake(float DeltaSeconds);

	/** 震屏幅度（cm）与剩余时间 */
	float ShakeAmplitude = 0.f;
	float ShakeTimeLeft = 0.f;
	float ShakeDuration = 0.25f;

protected:
	void OnZoom(float Value);

	/** 汇总键盘与鼠标贴边的平移输入，长度不超过 1 */
	bool GetPanInput(FVector2D& OutPan) const;

	UPROPERTY(VisibleAnywhere, Category = "TD|Camera")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, Category = "TD|Camera")
	TObjectPtr<UCameraComponent> Camera;

	/** 平移速度（cm/s，按默认臂长换算，拉远会自动加速） */
	UPROPERTY(EditAnywhere, Category = "TD|Camera", meta = (ClampMin = "100.0"))
	float PanSpeed = 2500.f;

	/** 滚轮一格对应的臂长变化（cm） */
	UPROPERTY(EditAnywhere, Category = "TD|Camera", meta = (ClampMin = "10.0"))
	float ZoomSpeed = 250.f;

	UPROPERTY(EditAnywhere, Category = "TD|Camera", meta = (ClampMin = "100.0"))
	float MinArmLength = 800.f;

	UPROPERTY(EditAnywhere, Category = "TD|Camera", meta = (ClampMin = "100.0"))
	float MaxArmLength = 4000.f;

	/** 鼠标贴屏幕边缘自动平移 */
	UPROPERTY(EditAnywhere, Category = "TD|Camera")
	bool bEdgeScrollEnabled = true;

	/** 触发贴边滚屏的屏幕边缘宽度（占屏幕短边的比例） */
	UPROPERTY(EditAnywhere, Category = "TD|Camera", meta = (ClampMin = "0.0", ClampMax = "0.3"))
	float EdgeScrollRatio = 0.03f;
};
