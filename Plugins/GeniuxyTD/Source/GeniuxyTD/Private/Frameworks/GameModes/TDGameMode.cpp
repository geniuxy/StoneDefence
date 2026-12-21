#include "Frameworks/GameModes/TDGameMode.h"

#include "Actors/GeProjectileBase.h"
#include "Actors/Tower/TDTowerBase.h"
#include "Camera/TDCameraPawn.h"
#include "Card/TDCardDeckComponent.h"
#include "Characters/Enemies/TDEnemyBase.h"
#include "Controllers/TDPlayerControllerBase.h"
#include "EngineUtils.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Utils/GeDebugHelper.h"
#include "Wave/TDWaveSubsystem.h"

ATDGameMode::ATDGameMode()
{
	PlayerControllerClass = ATDPlayerControllerBase::StaticClass();
	PlayerStateClass = ATDPlayerStateBase::StaticClass();
	GameStateClass = ATDGameStateBase::StaticClass();
	DefaultPawnClass = ATDCameraPawn::StaticClass();
}

void ATDGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (ATDGameStateBase* TDGameState = GetGameState<ATDGameStateBase>())
	{
		TDGameState->OnBaseHealthChanged.AddUObject(this, &ThisClass::HandleBaseHealthChanged);
		TDGameState->OnWaveMirrorChanged.AddUObject(this, &ThisClass::HandleWaveMirrorChanged);
	}
}

/**********************************************************************/
/*                            Base Health                             */
/**********************************************************************/

void ATDGameMode::HandleBaseHealthChanged(int32 NewBaseHealth)
{
	// 掉血不是判负条件，归零才是；重开一局时基地血从 0 抬回上限也会走这里
	if (NewBaseHealth > 0)
	{
		return;
	}

	EndGame(ETDGameResult::Defeat);
}

/**********************************************************************/
/*                            Game Result                             */
/**********************************************************************/

void ATDGameMode::EndGame(ETDGameResult Result)
{
	if (bGameOver || Result == ETDGameResult::None)
	{
		return;
	}

	bGameOver = true;

	if (ATDGameStateBase* TDGameState = GetGameState<ATDGameStateBase>())
	{
		TDGameState->SetGameResultOnServer(Result);
	}

	// 结束后不再推进波次：摘掉定时器、清空存活计数，否则失败后场上怪死光还会走清场 / 排下一波
	if (UTDWaveSubsystem* Waves = GetWorld() ? GetWorld()->GetSubsystem<UTDWaveSubsystem>() : nullptr)
	{
		Waves->HandleGameEnded();
	}

	Debug::Print(
		Result == ETDGameResult::Victory ? TEXT("[Game] 胜利：全部波次清完") : TEXT("[Game] 失败：基地被摧毁"),
		TEXT("TD.GameOver"), 8.f, Result == ETDGameResult::Victory ? FColor::Green : FColor::Red);
}

void ATDGameMode::RestartMatch()
{
	UWorld* World = GetWorld();
	if (!World || !HasAuthority())
	{
		return;
	}

	// 先把场上能残留的东西全收起来再统一销毁（边遍历边 Destroy 会改动 Actor 列表）；塔的 EndPlay 会放开格子占用
	TArray<AActor*> ActorsToDestroy;
	for (TActorIterator<ATDTowerBase> It(World); It; ++It)
	{
		ActorsToDestroy.Add(*It);
	}
	for (TActorIterator<ATDEnemyBase> It(World); It; ++It)
	{
		ActorsToDestroy.Add(*It);
	}
	for (TActorIterator<AGeProjectileBase> It(World); It; ++It)
	{
		ActorsToDestroy.Add(*It);
	}
	for (AActor* Actor : ActorsToDestroy)
	{
		if (IsValid(Actor))
		{
			Actor->Destroy();
		}
	}

	// 先清掉结束标记，后面的复位回调（基地血抬满等）才不会被当成又一次结束
	bGameOver = false;

	if (ATDGameStateBase* TDGameState = GetGameState<ATDGameStateBase>())
	{
		TDGameState->ResetGameResultOnServer();
		TDGameState->ServerResetBaseHealth();
	}

	if (AGameStateBase* WorldGameState = World->GetGameState())
	{
		for (APlayerState* PlayerState : WorldGameState->PlayerArray)
		{
			if (ATDPlayerStateBase* TDPlayerState = Cast<ATDPlayerStateBase>(PlayerState))
			{
				TDPlayerState->ServerResetGold();
			}
		}
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (const ATDPlayerControllerBase* Controller = Cast<ATDPlayerControllerBase>(It->Get()))
		{
			if (UTDCardDeckComponent* CardDeck = Controller->GetCardDeck())
			{
				CardDeck->ResetCooldownsOnServer();
			}
		}
	}

	if (UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>())
	{
		Waves->ResetForRestart();
	}

	Debug::Print(TEXT("[Game] 重开一局"), TEXT("TD.GameOver"), 4.f, FColor::Cyan);
}

void ATDGameMode::HandleWaveMirrorChanged()
{
	const ATDGameStateBase* TDGameState = GetGameState<ATDGameStateBase>();
	if (TDGameState && TDGameState->GetWaveState() == ETDWaveState::Victory)
	{
		EndGame(ETDGameResult::Victory);
	}
}
