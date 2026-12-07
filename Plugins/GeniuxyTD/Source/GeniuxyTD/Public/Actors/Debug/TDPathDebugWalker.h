// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "Actors/TDActorBase.h"
#include "TDPathDebugWalker.generated.h"

class ATDPathSpline;
class UAbilitySystemComponent;
class USceneComponent;
class UStaticMeshComponent;

/**
 * 调试假人：沿样条匀速走一遍，给塔的索敌/转头当靶子。
 * 自带一个只挂 loose tag 的 ASC，打上 Ge.Character.Type.Enemy；12.09 的 ATDEnemyBase 打同一个 Tag 就能顶替它。
 */
UCLASS()
class GENIUXYTD_API ATDPathDebugWalker : public ATDActorBase, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ATDPathDebugWalker();

	virtual void Tick(float DeltaSeconds) override;

	/** IAbilitySystemInterface：塔按 Tag 索敌时靠它拿到标签 */
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

protected:
	virtual void BeginPlay() override;

	/** 没手填就自己找关卡里第一条路径 */
	void ResolvePath();

	UPROPERTY(VisibleAnywhere, Category = "TD|Debug")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "TD|Debug")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 只用来装 Ge.Character.Type.Enemy 这个 loose tag，不跑能力也不挂属性集 */
	UPROPERTY(VisibleAnywhere, Category = "TD|Debug")
	TObjectPtr<UAbilitySystemComponent> AbilitySystem;

	UPROPERTY(EditInstanceOnly, Category = "TD|Debug")
	TObjectPtr<ATDPathSpline> Path;

	/** 沿路径的速度（cm/s） */
	UPROPERTY(EditAnywhere, Category = "TD|Debug", meta = (ClampMin = "0.0"))
	float Speed = 200.f;

	/** 走到终点后回起点重走；关掉就在终点销毁 */
	UPROPERTY(EditAnywhere, Category = "TD|Debug")
	bool bLoop = true;

	/** 已走过的路径距离（cm） */
	UPROPERTY(VisibleInstanceOnly, Category = "TD|Debug")
	float Traveled = 0.f;
};
