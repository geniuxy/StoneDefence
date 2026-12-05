// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/TDActorBase.h"
#include "TDPathSpline.generated.h"

class USplineComponent;

/**
 * 敌人行进路径：起点到终点，按距离取世界坐标。
 * 摆进关卡后直接在视口里拖样条点，不用另外配路径数据。
 */
UCLASS()
class GENIUXYTD_API ATDPathSpline : public ATDActorBase
{
	GENERATED_BODY()

public:
	ATDPathSpline();

	USplineComponent* GetSpline() const { return Spline; }

protected:
	UPROPERTY(VisibleAnywhere, Category = "TD|Path")
	TObjectPtr<USplineComponent> Spline;
};
