#include "Utils/GeWorldHelper.h"

#include "Engine/Engine.h"
#include "Engine/World.h"

bool GeWorld::IsPaused(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine
		? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull)
		: nullptr;
	return World && World->IsPaused();
}
