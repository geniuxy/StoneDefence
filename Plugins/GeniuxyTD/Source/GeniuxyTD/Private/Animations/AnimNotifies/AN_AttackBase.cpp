#include "Animations/AnimNotifies/AN_AttackBase.h"

#include "Characters/Enemies/TDEnemyBase.h"
#include "Components/SkeletalMeshComponent.h"

void UAN_AttackBase::Notify(
	USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!MeshComp || !MeshComp->GetOwner() || !MeshComp->GetOwner()->HasAuthority())
	{
		return;
	}

	// 伤害只由服务器结算；客户端看的是复制下来的基地血和屏抖
	if (ATDEnemyBase* Enemy = Cast<ATDEnemyBase>(MeshComp->GetOwner()))
	{
		Enemy->ApplyBaseDamageOnce();
	}
}

FString UAN_AttackBase::GetNotifyName_Implementation() const
{
	return TEXT("敌人攻击基地");
}
