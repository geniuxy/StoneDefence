#include "Actors/Tower/TDMageTower.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"

ATDMageTower::ATDMageTower()
{
	// WizardSM 是 Mannequin 系、自身朝 +Y，而 Actor 前向是 +X；不转 -90 就是「在跟目标，但脸朝旁边」
	BodyMesh->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));

	// 法杖握在右手：插槽要等蓝图填了 WizardSM 才存在，找不到会退回本体原点
	WeaponMesh->SetupAttachment(BodyMesh, TEXT("WeaponSocket"));
}
