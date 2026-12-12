// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"
#include "GeActorIdentity.generated.h"

UINTERFACE(MinimalAPI)
class UGeActorIdentity : public UInterface
{
	GENERATED_BODY()
};

/**
 * 「我是谁」：属性表这类按 tag 认人的查询通过它取，不用知道对面是 Actor 还是 Character。
 * 实现方各自返回自己的 tag（`AGeActorBase::ActorTag` / `AGeCharacterBase::CharacterTag`）。
 */
class GENIUXYCOMMON_API IGeActorIdentity
{
	GENERATED_BODY()

public:
	virtual FGameplayTag GetIdentityTag() const = 0;
};
