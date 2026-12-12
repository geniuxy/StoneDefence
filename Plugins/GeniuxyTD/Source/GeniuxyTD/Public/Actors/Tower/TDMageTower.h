// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/Tower/TDProjectileTower.h"
#include "TDMageTower.generated.h"

/**
 * 法师塔：和投射物塔唯一的区别是武器握在手里，不是焊在塔身上。
 * 单体 / 溅射 / 减速都用这个类做出蓝图子类，靠法杖型号 + 材质色调 + 数据区分。
 */
UCLASS()
class GENIUXYTD_API ATDMageTower : public ATDProjectileTower
{
	GENERATED_BODY()

public:
	ATDMageTower();
};
