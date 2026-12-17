#include "Actors/GeActorBase.h"

#include "Net/UnrealNetwork.h"

AGeActorBase::AGeActorBase()
{
	// 故意留空：这里改 Tick/复制等默认值，会连带改掉所有已存在的 Sd 派生 Actor 的行为
}

void AGeActorBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AGeActorBase, ActorTag);
}

void AGeActorBase::OnRep_ActorTag()
{
	HandleActorTagChanged();
}
