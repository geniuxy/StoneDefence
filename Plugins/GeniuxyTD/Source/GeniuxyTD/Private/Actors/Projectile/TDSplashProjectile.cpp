#include "Actors/Projectile/TDSplashProjectile.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "EngineUtils.h"
#include "Utils/GeDebugHelper.h"

ATDSplashProjectile::ATDSplashProjectile()
{
}

void ATDSplashProjectile::HandleHit(AActor* HitActor)
{
	// 主目标先按基类结算（出膛时造好的伤害 spec + 命中日志）
	Super::HandleHit(HitActor);

	UWorld* World = GetWorld();
	UAbilitySystemComponent* SourceASC =
		GetCauser() ? UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetCauser()) : nullptr;

	if (!World || !SourceASC || !HitEffectSpecHandle.IsValid())
	{
		return;
	}

	const FVector Center = IsValid(HitActor) ? HitActor->GetActorLocation() : GetActorLocation();
	const float RadiusSq = FMath::Square(SplashRadius);

	int32 SplashHits = 0;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Victim = *It;
		if (Victim == HitActor || !IsDamageableEnemy(Victim))
		{
			continue;
		}

		if (FVector::DistSquared(Victim->GetActorLocation(), Center) > RadiusSq)
		{
			continue;
		}

		UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Victim);
		if (!TargetASC)
		{
			continue;
		}

		// 同一份 spec 复用：GAS 会给每个目标拷一份再抓属性，护甲各算各的
		SourceASC->ApplyGameplayEffectSpecToTarget(*HitEffectSpecHandle.Data, TargetASC);
		ApplyHitFlashTo(Victim);
		++SplashHits;
	}

	if (SplashHits > 0)
	{
		Debug::Print(
			FString::Printf(TEXT("[Tower] 溅射命中 %d 个目标（半径 %.0f）"), SplashHits, SplashRadius),
			TEXT("Tower.Splash"),
			2.f,
			FColor::Orange);
	}
}

float ATDSplashProjectile::GetImpactCueMagnitude() const
{
	// 溅射半径塞进 cue 的 Magnitude，范围圈和命中表现是同一个 Notify 画的
	return SplashRadius;
}
