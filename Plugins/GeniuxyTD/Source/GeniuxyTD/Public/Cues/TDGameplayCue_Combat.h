#pragma once

#include "CoreMinimal.h"
#include "Cues/GeGameplayCueNotify_Static.h"
#include "Utils/TDSoundHelper.h"
#include "TDGameplayCue_Combat.generated.h"

class UParticleSystem;

/**
 * 战斗特效 Notify 的基类：在 cue 给的位置（没给就目标身上）播一个粒子；没有粒子就退回基类的调试球。
 * 粒子直接引用 ParagonMinions 包里现成的（Cascade），换美术改各子类构造函数里的资产路径即可。
 * 同一处顺带播音效（资产在 TDGameSettings 里配）：粒子和声音用同一个位置 / 朝向。
 */
UCLASS(Abstract)
class GENIUXYTD_API UTDGameplayCue_ParticleBase : public UGeGameplayCueNotify_Static
{
	GENERATED_BODY()

public:
	virtual bool OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const override;

	/**********************************************************************/
	/*                               Tuning                               */
	/**********************************************************************/
protected:
	/** 播的粒子；留空退回基类调试球（方便确认 cue 有没有触发） */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Cue")
	TObjectPtr<UParticleSystem> Effect;

	/** 粒子缩放（溅射开了按半径缩放时再乘上它） */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Cue", meta = (ClampMin = "0.0"))
	float EffectScale = 1.f;

	/** 再往上的偏移（cm）：死亡特效放胸口之类 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Cue")
	FVector LocationOffset = FVector::ZeroVector;

	/** true = 用 cue 的 Normal 当朝向（炮口 / 命中 / 自爆）；false = 不转 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Cue")
	bool bFaceNormal = false;

	/** true = 面向 Normal 的反方向（水平转 180°）：自爆的 Dir_Blast 喷射方向与本地 +X 相反，反着摆才朝后 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Cue")
	bool bFaceOppositeNormal = false;

	/** true = 缩放再按 RawMagnitude（溅射半径）等比例放大：Magnitude = MagnitudeScaleRadius 时为 1 倍 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Cue")
	bool bScaleFromMagnitude = false;

	/** 缩放 1 倍对应的 RawMagnitude（cm），默认按溅射弹的默认半径 250 来 */
	UPROPERTY(EditDefaultsOnly, Category = "TD|Cue", meta = (ClampMin = "0.0"))
	float MagnitudeScaleRadius = 250.f;

	/** 这个 cue 顺带播的音效与音量 / 音高（子类构造函数里填；None = 只播粒子） */
	ETDSound SoundId = ETDSound::None;
	float SoundVolume = 1.f;
	float SoundPitch = 1.f;
};

/** 炮口闪光（子弹出生点 = 炮口，两端各播一次） */
UCLASS()
class GENIUXYTD_API UTDGameplayCue_Shoot : public UTDGameplayCue_ParticleBase
{
	GENERATED_BODY()

public:
	UTDGameplayCue_Shoot();
};

/** 命中（单体弹） */
UCLASS()
class GENIUXYTD_API UTDGameplayCue_Impact : public UTDGameplayCue_ParticleBase
{
	GENERATED_BODY()

public:
	UTDGameplayCue_Impact();
};

/** 溅射：命中点爆裂（GPU Sprite，按 RawMagnitude 缩放） */
UCLASS()
class GENIUXYTD_API UTDGameplayCue_Splash : public UTDGameplayCue_ParticleBase
{
	GENERATED_BODY()

public:
	UTDGameplayCue_Splash();
};

/** 敌人自爆（服务器借敌人 ASC 广播） */
UCLASS()
class GENIUXYTD_API UTDGameplayCue_Explode : public UTDGameplayCue_ParticleBase
{
	GENERATED_BODY()

public:
	UTDGameplayCue_Explode();
};

/** 敌人死亡（服务器借敌人 ASC 广播给所有客户端） */
UCLASS()
class GENIUXYTD_API UTDGameplayCue_Death : public UTDGameplayCue_ParticleBase
{
	GENERATED_BODY()

public:
	UTDGameplayCue_Death();
};
