#pragma once

#include "CoreMinimal.h"
#include "Characters/TDCharacterBase.h"
#include "TDEnemyBase.generated.h"

class UStaticMeshComponent;
class UTDPathFollowComponent;

/**
 * 敌人根：沿路径走到终点，扣基地血后消失。
 * 血量 / 移速 / 赏金都写在属性集里，子类和蓝图只填初始数值。
 */
UCLASS()
class GENIUXYTD_API ATDEnemyBase : public ATDCharacterBase
{
	GENERATED_BODY()

public:
	ATDEnemyBase(const FObjectInitializer& ObjectInitializer);

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	/**********************************************************************/
	/*                          Assembly & Stats                          */
	/**********************************************************************/
protected:
	/** 顺序要紧：先把上限抬起来，再写当前血量（PreAttributeChange 会夹到 MaxHealth） */
	virtual void InitializeAttributes() override;

	UPROPERTY(VisibleAnywhere, Category = "TD|Enemy")
	TObjectPtr<UTDPathFollowComponent> PathFollow;

	/** 占位体：C++ 里直接 Spawn 也看得见；蓝图配上骨骼网格后自动隐藏 */
	UPROPERTY(VisibleAnywhere, Category = "TD|Enemy")
	TObjectPtr<UStaticMeshComponent> PlaceholderMesh;

	/**********************************************************************/
	/*                              Path End                              */
	/**********************************************************************/
protected:
	/** 到终点：扣基地血，然后消失 */
	UFUNCTION()
	void HandlePathFinished();

	/**********************************************************************/
	/*                               Death                                */
	/**********************************************************************/
protected:
	/** 血量归零：掉金币、通知波次、销毁——一局内的击杀结算只在这里做一次 */
	virtual void OnDeath(AActor* DamageCauser) override;

	/**********************************************************************/
	/*                        Components & Tuning                         */
	/**********************************************************************/
protected:
	UPROPERTY(EditAnywhere, Category = "TD|Enemy", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.f;

	/** 初始移速（cm/s），之后由属性集说了算 */
	UPROPERTY(EditAnywhere, Category = "TD|Enemy", meta = (ClampMin = "0.0"))
	float MoveSpeed = 300.f;

	/** 赏金：12.10 死亡时按这个数给玩家加金币 */
	UPROPERTY(EditAnywhere, Category = "TD|Enemy", meta = (ClampMin = "0"))
	int32 Bounty = 10;

	/** 走到终点扣多少基地血 */
	UPROPERTY(EditAnywhere, Category = "TD|Enemy", meta = (ClampMin = "0"))
	int32 BaseDamage = 1;
};
