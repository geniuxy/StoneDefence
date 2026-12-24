// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectTypes.h"
#include "Actors/GeActorBase.h"
#include "GeProjectileBase.generated.h"

class UStaticMeshComponent;

/**
 * 出膛参数：一次发射要说清的全部东西（**不含速度** —— 飞多快是子弹自己的事）。
 * 基类只消费 Causer / Direction / HitEffect，`Target` 留给子类（追踪弹自己存）。
 */
struct FGeProjectileParams
{
	/** 打出这一发的人（塔 / 角色）：伤害归属和命中日志都用它 */
	AActor* Causer = nullptr;

	/** 追踪目标；直线弹可以留空 */
	AActor* Target = nullptr;

	FVector Direction = FVector::ForwardVector;

	/** 命中时要打出去的效果（由发射方的 ASC 造好） */
	FGameplayEffectSpecHandle HitEffect;
};

/**
 * 投射物公共根：只管「飞 + 撞 + 生命周期」，不知道目标是谁、也不指定谁能被打。
 *
 * 位置两端各算一遍：服务器推进并判命中，客户端按复制来的方向积分 —— 不复制 Transform
 * （和敌人那套一致：30Hz 瞬移难看，而且客户端本地 SetActorLocation 会和复制抢着写）。
 * 命中判定**只在服务器**，客户端跑一遍会打出本地伤害、再被复制拉回。
 *
 * 要追踪目标 / 只打某类单位 / 穿透，都在子类覆写那几个虚函数（塔的子弹见 ATDProjectileBase）。
 */
UCLASS()
class GENIUXYCOMMON_API AGeProjectileBase : public AGeActorBase
{
	GENERATED_BODY()

public:
	AGeProjectileBase();

	virtual void Tick(float DeltaSeconds) override;

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	/**
	 * 出膛。必须在 SpawnActorDeferred 之后、FinishSpawning 之前调：
	 * 方向和速度要跟着第一次复制出去，否则客户端会从原点起飞。
	 */
	virtual void InitProjectile(const FGeProjectileParams& Params);

	FORCEINLINE AActor* GetCauser() const { return Causer.Get(); }

protected:
	/** 打中了：默认把出膛时带的 GE spec 打到对方身上（子类可以加特效 / 减速 / 穿透判定） */
	virtual void HandleHit(AActor* HitActor);

	/** 这个 Actor 能不能打：默认「有 ASC、不是发射者、没打过、没挂 Dead」；子类可以用标签收窄 */
	virtual bool CanHit(const AActor* Other) const;

	/** 命中后要不要停下（销毁）：默认命中即停，穿透弹覆写成 false */
	virtual bool ShouldStopOnHit(const AActor* Other) const;

	/** 每帧修正飞行方向：默认不动（直线弹），追踪弹覆写它 */
	virtual void UpdateDirection(float DeltaSeconds);

	/**********************************************************************/
	/*                          Components & Tuning                       */
	/**********************************************************************/
protected:
	/** 占位球：没美术资源也看得见子弹飞；命中判定不依赖它（走扫掠），所以不放碰撞 */
	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(Replicated)
	FVector MoveDir = FVector::ForwardVector;

	/**
	 * 飞行速度（cm/s）：**由子弹类自己决定**，发射方（GA / 塔）不再传。
	 * 仍然复制：服务器以后要改它（例如给子弹挂 GE 改属性）时客户端才跟得上。
	 */
	UPROPERTY(EditDefaultsOnly, Replicated, Category = "Projectile", meta = (ClampMin = "1"))
	float ProjectileSpeed = 1500.f;

	/** 命中半径：每帧沿位移扫一个球，球半径就是它，也是「擦到就算」的容差 */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile", meta = (ClampMin = "1"))
	float HitRadius = 40.f;

	/** 飞这么久还没打完就自己消失，别留一颗不死的子弹 */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile")
	float MaxLifeSeconds = 10.f;

	/** 调试用：每帧把这一帧的位移和命中球画成红色（占位球太小太快看不清）；换真美术后关掉 */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Debug")
	bool bDrawDebugShot = false;

	/**
	 * 出膛时拿到的效果 spec：不由本类造，谁发射谁负责（见 UGA_Shoot）。
	 * 子类要用它打出额外目标（溅射）所以是 protected；GAS 应用时会给每个目标各拷一份 spec，
	 * 所以同一份拿去打多个目标是安全的。
	 */
	FGameplayEffectSpecHandle HitEffectSpecHandle;

	/**********************************************************************/
	/*                           Runtime State                            */
	/**********************************************************************/
private:
	/** 沿这一帧的位移扫一次，命中就交给 HandleHit；返回 true 表示该停了（命中即停的弹） */
	bool SweepAndHandleHits(const FVector& From, const FVector& To);

	/** 红色调试线 + 命中球；只在带调试绘制的构建里有效 */
	void DrawDebugShot(const FVector& From, const FVector& To) const;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> Causer;

	/** 已经打过的目标：穿透弹每帧都会再扫到同一个人，不去重就是连击 */
	TSet<TWeakObjectPtr<AActor>> HitActors;

	float LifeSeconds = 0.f;
};
