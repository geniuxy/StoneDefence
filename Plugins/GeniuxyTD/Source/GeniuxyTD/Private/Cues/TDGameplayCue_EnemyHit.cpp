#include "Cues/TDGameplayCue_EnemyHit.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

UTDGameplayCue_EnemyHit::UTDGameplayCue_EnemyHit()
{
	// 基类的红球占位：没有叠加材质（比如还是占位圆柱）时也能看到受击
	Color = FColor::Red;
	Radius = 30.f;
	Duration = 0.1f;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FlashMaterialFinder(
		TEXT("/Game/_Blueprints/Materials/Hit/M_TDHitFlash.M_TDHitFlash"));
	if (FlashMaterialFinder.Succeeded())
	{
		FlashMaterial = FlashMaterialFinder.Object;
	}
}

bool UTDGameplayCue_EnemyHit::OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const
{
	// 表现时长归表现自己：不依赖 UGE_Stagger，两边默认值都是 0.2s
	if (FlashDuration <= 0.f)
	{
		return false;
	}

	USkeletalMeshComponent* Mesh =
		IsValid(MyTarget) ? MyTarget->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
	if (!FlashMaterial || !Mesh || !Mesh->GetSkeletalMeshAsset())
	{
		return Super::OnExecute_Implementation(MyTarget, Parameters);
	}

	Mesh->SetOverlayMaterial(FlashMaterial);

	// 用世界定时器 + 弱引用让中途销毁的 Mesh 安全跳过；连续命中时后一次会把材质重新盖上
	if (UWorld* World = Mesh->GetWorld())
	{
		TWeakObjectPtr<USkeletalMeshComponent> WeakMesh(Mesh);
		FTimerHandle Handle;
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(World, [WeakMesh]()
		{
			if (WeakMesh.IsValid())
			{
				WeakMesh->SetOverlayMaterial(nullptr);
			}
		}), FlashDuration, false);
	}

	return true;
}
