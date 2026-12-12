// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/GeProjectileBase.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Tags/StatsTags.h"
#include "UObject/ConstructorHelpers.h"

AGeProjectileBase::AGeProjectileBase()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	// 位置由两端各算一遍，不让引擎再复制 Transform 跟我们抢
	SetReplicatingMovement(false);

	USceneComponent* RootComp = CreateDefaultSubobject<USceneComponent>(TEXT("RootComp"));
	SetRootComponent(RootComp);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComp);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetRelativeScale3D(FVector(0.15f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Mesh->SetStaticMesh(SphereMesh.Object);
	}
}

void AGeProjectileBase::InitProjectile(const FGeProjectileParams& Params)
{
	Causer = Params.Causer;
	HitEffectSpecHandle = Params.HitEffect;
	// 速度不在这里改：飞多快由子弹类的默认值决定
	ProjectileSpeed = FMath::Max(ProjectileSpeed, 1.f);

	MoveDir = Params.Direction.GetSafeNormal();
	if (MoveDir.IsNearlyZero())
	{
		MoveDir = FVector::ForwardVector;
	}
}

void AGeProjectileBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AGeProjectileBase, MoveDir);
	DOREPLIFETIME(AGeProjectileBase, ProjectileSpeed);
}

void AGeProjectileBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FVector From = GetActorLocation();

	// 服务器才推进状态、判命中；客户端只按复制来的方向飞
	if (HasAuthority())
	{
		LifeSeconds += DeltaSeconds;
		if (LifeSeconds > MaxLifeSeconds)
		{
			Destroy();
			return;
		}

		// 追踪弹在这里把方向掰向目标；直线弹什么都不做
		UpdateDirection(DeltaSeconds);
	}

	const FVector To = From + MoveDir * ProjectileSpeed * DeltaSeconds;
	SetActorLocation(To);
	DrawDebugShot(From, To);

	if (HasAuthority() && SweepAndHandleHits(From, To))
	{
		Destroy();
	}
}

void AGeProjectileBase::DrawDebugShot(const FVector& From, const FVector& To) const
{
#if ENABLE_DRAW_DEBUG
	if (!bDrawDebugShot)
	{
		return;
	}

	// 占位球只有 15cm、飞得又快，看不清；红色描出这一帧的位移和命中球（半径就是判命中的那个球）
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	DrawDebugLine(World, From, To, FColor::Red, false, 0.f, 0, 2.f);
	DrawDebugSphere(World, To, HitRadius, 12, FColor::Red, false, 0.f, 0, 1.5f);
#endif
}

bool AGeProjectileBase::SweepAndHandleHits(const FVector& From, const FVector& To)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	// 扫一个球而不是用 Overlap：一帧飞过的距离比命中半径大时，Overlap 会整帧漏掉目标
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(GeProjectileSweep), false, this);
	FCollisionObjectQueryParams ObjectParams(ECC_Pawn);

	TArray<FHitResult> Hits;
	World->SweepMultiByObjectType(
		Hits, From, To, FQuat::Identity, ObjectParams, FCollisionShape::MakeSphere(HitRadius), QueryParams);

	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (!CanHit(HitActor))
		{
			continue;
		}

		HitActors.Add(HitActor);
		HandleHit(HitActor);

		if (ShouldStopOnHit(HitActor))
		{
			return true;
		}
	}

	return false;
}

void AGeProjectileBase::HandleHit(AActor* HitActor)
{
	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitActor);

	// spec 必须由射手的 ASC 造（GA 里 MakeOutgoingGameplayEffectSpec），这里只负责落地
	UAbilitySystemComponent* SourceASC =
		Causer.IsValid() ? UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Causer.Get()) : nullptr;

	if (!HitEffectSpecHandle.IsValid() || !TargetASC || !SourceASC)
	{
		return;
	}

	SourceASC->ApplyGameplayEffectSpecToTarget(*HitEffectSpecHandle.Data, TargetASC);
}

bool AGeProjectileBase::CanHit(const AActor* Other) const
{
	if (!IsValid(Other) || Other == this || Other == Causer.Get())
	{
		return false;
	}

	// 打过的不再打：穿透弹每帧都会扫到同一个人
	if (HitActors.Contains(const_cast<AActor*>(Other)))
	{
		return false;
	}

	// 默认只打「挂了 ASC 且还没死」的东西；具体认哪些单位由子类用标签收窄。
	// 引擎的 GetAbilitySystemComponent 要非 const（它只读），这里脱一次
	const UAbilitySystemComponent* OtherASC =
		UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AActor*>(Other));
	return OtherASC && !OtherASC->HasMatchingGameplayTag(StatsTags::Ge_Stats_Dead);
}

bool AGeProjectileBase::ShouldStopOnHit(const AActor* Other) const
{
	return true;
}

void AGeProjectileBase::UpdateDirection(float DeltaSeconds)
{
	// 直线弹：方向出膛时就定了
}
