#include "Cues/TDGameplayCue_BaseHit.h"

#include "Camera/TDCameraPawn.h"

bool UTDGameplayCue_BaseHit::OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const
{
	ATDCameraPawn* CameraPawn = Cast<ATDCameraPawn>(MyTarget);
	if (!CameraPawn)
	{
		return false;
	}

	// 本次伤害走 RawMagnitude（GeGameplayCue::MakeParams 的第 3 个参数）
	const float Damage = FMath::Max(0.f, Parameters.RawMagnitude);
	CameraPawn->AddShake(FMath::Clamp(BaseShakeStrength + Damage * ShakePerDamage, 0.f, MaxShakeStrength));
	return true;
}
