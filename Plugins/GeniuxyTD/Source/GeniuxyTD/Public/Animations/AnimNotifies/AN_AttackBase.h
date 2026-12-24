#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AN_AttackBase.generated.h"

/**
 * 敌人攻击动作上的 AnimNotify：动画播到这一帧时给基地扣血（挂在攻击动画的挥击那一帧）。
 * 只有服务器结算伤害（客户端看到的是复制下来的基地血 / 屏抖），两端都会触发、非权威直接忽略。
 */
UCLASS(meta = (DisplayName = "TD Enemy Base Attack"))
class GENIUXYTD_API UAN_AttackBase : public UAnimNotify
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
};
