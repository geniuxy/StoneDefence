#pragma once

#include "CoreMinimal.h"

/**
 * TD 的音效入口：音效资产挂在 UTDGameSettings 的 CDO 上（路径见 TDGameSettings.cpp），
 * 这里只负责「按类型取到资产 + 播出来」。专用服务器没有听者，统一跳过。
 */
enum class ETDSound : uint8
{
	None,
	Place,
	Shoot,
	Hit,
	Death,
	WaveStart,
};

namespace TDSound
{
	/** 2D 播放（开波这类没有场景来源的提示音）；音高带一点随机，连续播不机械 */
	GENIUXYTD_API void Play2D(
		const UObject* WorldContext, ETDSound Sound, float VolumeMultiplier = 1.f, float PitchMultiplier = 1.f);

	/** 按世界位置播放（炮口 / 命中 / 死亡 / 落塔）；占位资产没配衰减，实际是全屏可闻 */
	GENIUXYTD_API void PlayAtLocation(
		const UObject* WorldContext, ETDSound Sound, const FVector& Location,
		float VolumeMultiplier = 1.f, float PitchMultiplier = 1.f);
}
