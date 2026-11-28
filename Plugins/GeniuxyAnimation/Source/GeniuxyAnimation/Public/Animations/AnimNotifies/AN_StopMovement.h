// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AN_StopMovement.generated.h"

/**
 * 让角色「立刻」停下来的动画通知（攻击 / 受击 / 落地 这类不需要位移的蒙太奇里插一帧即可）。
 *
 * 做的事：
 *   1. CharacterMovement->StopMovementImmediately()：
 *      速度、加速度、RequestedVelocity 全部清零；并且内部会走 StopActiveMovement()
 *      → INavMovementInterface::StopActiveMovement() → PathFollowingAgent->OnUnableToMove()
 *      → PathFollowingComponent 直接 AbortMove。也就是说 **AI 的寻路请求也会被丢掉**，
 *      不会出现「停了一帧，下一帧寻路又推着走」。
 *   2. ClearAccumulatedForces()：清掉 AddForce 之类残留的累计外力，防止还往前滑一点。
 *
 * 网络：
 *   - 服务端（Authority）执行，结果通过 CMC 的移动复制同步给其他端；
 *   - 本地控制的客户端也执行一次，借移动预测立刻响应，不用等服务端 RTT；
 *   - 客户端上的模拟代理（Simulated Proxy）跳过 —— 它们的位置由复制决定，在这里硬停会被服务端
 *     下一帧纠正回来，白白抖动。
 *
 * 不负责的部分：
 *   - RootMotion：蒙太奇自带的 RootMotion 位移是每帧由动画消费并直接推动角色的，
 *     CMC 的 Velocity 清零管不了它。要停请把这条 Montage 的 Root Motion 尺度设为 0，
 *     或者干脆把 RootMotion 位移交给 MotionWarping。
 *   - 玩家按着方向键：清完速度后下一帧输入会重新加速（这是正常行为）。
 *     想连输入一起锁住，配合 UANS_BlockInput 用。
 *
 * 用法：Montage / AnimSequence 的 Notify 里加一个 "停止移动 (Stop Movement)"。
 */
UCLASS()
class GENIUXYANIMATION_API UAN_StopMovement : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(
		USkeletalMeshComponent* MeshComp,
		UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference
	) override;

protected:
	virtual FString GetNotifyName_Implementation() const override;

private:
	/** 是否保留垂直速度（Z 轴）。默认勾上：空中被这个通知打到时只清水平速度，不会连重力速度一起没收 */
	UPROPERTY(EditAnywhere, Category="AnimNotify Details")
	bool bPreserveVerticalVelocity = false;

	/** 是否清掉累计外力（AddForce / 各种冲量残留）。不清的话可能还会往前滑一小段 */
	UPROPERTY(EditAnywhere, Category="AnimNotify Details")
	bool bClearAccumulatedForces = true;

	/**
	 * 是否只在「服务端 or 本地控制的客户端」上执行。
	 * 默认勾上；取消勾选的话，连模拟代理也会去改速度（一般不需要，会被复制纠正）。
	 */
	UPROPERTY(EditAnywhere, Category="AnimNotify Details")
	bool bLocalControlOrAuthorityOnly = true;

	/** 打调试信息（仅编辑器 / 调试包生效，默认关，避免多角色同时触发时刷屏） */
	UPROPERTY(EditAnywhere, Category="AnimNotify Details")
	bool bDebugPrint = false;
};
