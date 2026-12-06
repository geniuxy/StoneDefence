// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PlayerStates/GePlayerStateBase.h"
#include "StoneDefenceNetCommonType.h"
#include "SdPlayerStateLobby.generated.h"

/**
 * 这里PlayerStateLobby只存服务器上已有的内容，Temp的内容都存到Subsystem里去
 */
UCLASS()
class STONEDEFENCE_API ASdPlayerStateLobby : public AGePlayerStateBase
{
	GENERATED_BODY()

public:
	void UpdateCharacterAppearances(const FSdCharacterAppearance& InCA);
	void RemoveCharacterAppearance(int32 InSlotIndex);

private:
	FSdCharacterAppearances CachedCharacterAppearances;

public:
	FSdCharacterAppearances& GetCachedCharacterAppearances() { return CachedCharacterAppearances; }
	TOptional<FSdCharacterAppearance> GetCachedCharacterAppearance(int32 InSlotIndex) const;
	TOptional<FSdCharacterAppearance> GetCurSelectedCharacterAppearance() const;
};
