// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Effects/Modifier/Core/GE_AttributeModifier.h"
#include "GE_Slow.generated.h"

/**
 * 减速：Duration 型，把 MoveSpeed 乘一个系数，到期自己恢复（不用挂的人来摘）。
 *
 * 和基类默认的 Infinite 相反：这里就是要「挂一会儿」，所以 DurationPolicy 改成 HasDuration。
 * 数值写死在构造函数里（0.5× / 2s）；要按塔 / 按怪调就做蓝图子类覆盖，或等配置收口时改 SetByCaller。
 */
UCLASS()
class GENIUXYGAS_API UGE_Slow : public UGE_AttributeModifier
{
	GENERATED_BODY()

public:
	UGE_Slow();
};
