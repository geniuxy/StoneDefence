// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/TDActorBase.h"
#include "TDBuildPlatform.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class ATDGridVolume;

/**
 * 建造高台：占网格里的一格，台面高度是每块自己的数据，不写死在代码里。
 * 摆的时候只填 Grid + Cell + Height，位置和大小自动贴格子。
 */
UCLASS()
class GENIUXYTD_API ATDBuildPlatform : public ATDActorBase
{
	GENERATED_BODY()

public:
	ATDBuildPlatform();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	/** 台面世界高度（cm），网格画鼠标高亮时按这个抬上去 */
	float GetTopZ() const;

	FORCEINLINE FIntPoint GetCell() const { return Cell; }

	void RegisterToGrid();

protected:
	/** 单独的场景根：Mesh 直接当根的话，抬 Mesh 就等于抬整个 Actor，格子吸附会被自己冲掉 */
	UPROPERTY(VisibleAnywhere, Category = "TD|Platform")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "TD|Platform")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 所属网格；不填就只是个摆着好看的方台 */
	UPROPERTY(EditInstanceOnly, Category = "TD|Platform")
	TObjectPtr<ATDGridVolume> Grid;

	/** 占的格子（格子索引），填了就会自动吸附到格子中心 */
	UPROPERTY(EditAnywhere, Category = "TD|Platform")
	FIntPoint Cell = FIntPoint(0, 0);

	/** 台面高度（cm） */
	UPROPERTY(EditAnywhere, Category = "TD|Platform", meta = (ClampMin = "1.0"))
	float Height = 80.f;

	/** 台面宽度占格宽的比例，1 = 正好铺满一格（留缝就调小） */
	UPROPERTY(EditAnywhere, Category = "TD|Platform", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float WidthRatio = 1.f;
};
