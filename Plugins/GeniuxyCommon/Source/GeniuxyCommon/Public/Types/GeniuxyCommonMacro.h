#pragma once

#include "CoreMinimal.h"

/** 可攀爬表面用的自定义通道（在 Config/DefaultEngine.ini 里定义为 "Climbable"）。墙对它 Block 即可攀爬 */
#define ECC_Climbable ECC_GameTraceChannel1

#define DATA_ACCESSOR(DataType, PropertyName) \
	FORCEINLINE DataType Get##PropertyName() const { return PropertyName; } \
	void Set##PropertyName(DataType In##PropertyName) { PropertyName = In##PropertyName; }