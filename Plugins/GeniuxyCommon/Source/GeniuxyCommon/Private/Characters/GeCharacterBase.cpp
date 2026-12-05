#include "Characters/GeCharacterBase.h"

AGeCharacterBase::AGeCharacterBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 故意留空：不在这里创建 Movement/ASC，否则 GeniuxyCommon 会反向依赖 GeniuxyAnimation/GeniuxyGAS
}
