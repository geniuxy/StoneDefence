// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/Tower/TDTowerBase.h"
#include "TDMageTower.generated.h"

/**
 * 法师塔：和通用塔唯一的区别是武器握在手里，不是焊在塔身上。
 * 三种塔（单体 / 溅射 / 减速）都用这个类做出蓝图子类，靠法杖型号 + 材质色调 + 数据区分。
 */
UCLASS()
class GENIUXYTD_API ATDMageTower : public ATDTowerBase
{
	GENERATED_BODY()

public:
	ATDMageTower();
};
