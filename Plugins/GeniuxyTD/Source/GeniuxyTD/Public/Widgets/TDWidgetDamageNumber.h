#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TDWidgetDamageNumber.generated.h"

class STextBlock;

/**
 * 伤害飘字：纯 C++ 的 UUserWidget（不建 WBP），在受击点上方冒出数字、上飘淡出后自己移除。
 * 每次受击各建一个挂在本地视口上；屏幕位置每帧重投影，镜头移动时字不会错位。
 */
UCLASS()
class GENIUXYTD_API UTDWidgetDamageNumber : public UUserWidget
{
	GENERATED_BODY()

	/**********************************************************************/
	/*                             Lifecycle                              */
	/**********************************************************************/
public:
	/** 在 WorldLocation 处冒一个伤害数字：只在本地有玩家视口的端生效（专用服务器跳过） */
	static void Show(AActor* WorldContext, const FVector& WorldLocation, float Damage);

	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/**********************************************************************/
	/*                               Tuning                               */
	/**********************************************************************/
protected:
	/** 飘字总时长（秒）与上飘高度（cm） */
	float LifeSeconds = 0.75f;
	float RiseHeight = 120.f;

	/**********************************************************************/
	/*                              Internals                             */
	/**********************************************************************/
private:
	void InitDamage(const FVector& InWorldLocation, float InDamage);

	/** 把当前世界位置重投影到屏幕并摆好控件（每帧调，镜头动的时候字跟着目标走） */
	void UpdateScreenPosition();

	TSharedPtr<STextBlock> TextBlock;

	FVector WorldLocation = FVector::ZeroVector;

	float Elapsed = 0.f;

	/** 水平随机偏移：一炮打中几个怪时数字不叠在同一列 */
	float HorizontalJitter = 0.f;
};
