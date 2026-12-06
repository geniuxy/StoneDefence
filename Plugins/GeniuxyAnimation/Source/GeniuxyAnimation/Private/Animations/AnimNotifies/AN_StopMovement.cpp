// Fill out your copyright notice in the Description page of Project Settings.


#include "Animations/AnimNotifies/AN_StopMovement.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Utils/GeDebugHelper.h"

void UAN_StopMovement::Notify(
	USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!MeshComp) return;

	// 这里只处理「角色 + CharacterMovement」这条最常用的路径；
	// 挂在武器之类非角色骨骼上的话，直接忽略。
	ACharacter* Character = Cast<ACharacter>(MeshComp->GetOwner());
	if (!Character) return;

	UCharacterMovementComponent* CMC = Character->GetCharacterMovement();
	if (!CMC || !CMC->IsActive()) return;

	// 只在真正负责移动的一端执行：
	//   服务端  → 结果靠 CMC 的移动复制同步出去；
	//   本地控制的客户端 → 走移动预测，手感立刻到位，不用等 RTT；
	//   模拟代理 → 位置由复制决定，在这里硬停只会被服务端下一帧纠正回来。
	if (bLocalControlOrAuthorityOnly && !Character->HasAuthority() && !Character->IsLocallyControlled())
	{
		return;
	}

	// 记下停之前的速度：一是要按需把 Z 还回去，二是调试信息里能看出原来跑多快
	const FVector VelocityBeforeStop = CMC->Velocity;

	// 核心就是这一句：等价于 CMC 的 StopMovementImmediately()
	// 内部 = 速度清零 + UpdateComponentVelocity + StopActiveMovement（加速度 / RequestedVelocity 清零，
	// 并通过 INavMovementInterface 通知 PathFollowingComponent → AbortMove，AI 寻路也一并丢掉）
	CMC->StopMovementImmediately();

	// 外部累计力（AddForce、各种冲量残留）也清掉，否则角色还会继续往前飘一点
	if (bClearAccumulatedForces)
	{
		CMC->ClearAccumulatedForces();
	}

	// 默认保留 Z：下落 / 空中被这个通知打到时，只清水平速度就行，
	// 连重力速度一起没收会让人物「悬」在半空一下。
	if (bPreserveVerticalVelocity && !FMath::IsNearlyZero(VelocityBeforeStop.Z))
	{
		CMC->Velocity.Z = VelocityBeforeStop.Z;
		CMC->UpdateComponentVelocity();
	}

	if (bDebugPrint)
	{
		Debug::Print(
			FString::Printf(
				TEXT("[AN_StopMovement] %s 停止移动 | 原速度 %s → %s"),
				*Character->GetName(),
				*VelocityBeforeStop.ToCompactString(),
				*CMC->Velocity.ToCompactString()
			),
			TEXT("AN.StopMovement"), 3.f, FColor::Cyan
		);
	}
}

FString UAN_StopMovement::GetNotifyName_Implementation() const
{
	// 在 Montage 时间轴上直接能看出配置差异，省得点开细节面板
	return bPreserveVerticalVelocity ? TEXT("停止移动 (保留Z)") : TEXT("停止移动 (全停)");
}
