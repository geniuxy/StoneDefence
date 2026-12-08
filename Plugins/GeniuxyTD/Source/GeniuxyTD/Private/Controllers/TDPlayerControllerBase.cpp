// Fill out your copyright notice in the Description page of Project Settings.


#include "Controllers/TDPlayerControllerBase.h"

#include "Actors/Tower/TDTowerBase.h"
#include "Characters/TDCharacterBase.h"
#include "Characters/TDEnemyBase.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Frameworks/GameModes/TDGameMode.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "Grid/TDGridVolume.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInterface.h"
#include "Path/TDPathSpline.h"
#include "Tags/TDTags.h"
#include "UObject/ConstructorHelpers.h"
#include "Utils/GeDebugHelper.h"
#include "Utils/GeInputHelper.h"
#include "Utils/TDTagHelper.h"
#include "Wave/TDWaveSubsystem.h"

ATDPlayerControllerBase::ATDPlayerControllerBase()
{
	// Ghost 的两个材质实例就在项目内容里；插件引用了项目资产，换项目要改这两行
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ValidGhost(
		TEXT("/Game/_Blueprints/Materials/MI_BuildGhost_Valid.MI_BuildGhost_Valid"));
	if (ValidGhost.Succeeded())
	{
		GhostMaterialValid = ValidGhost.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> InvalidGhost(
		TEXT("/Game/_Blueprints/Materials/MI_BuildGhost_Invalid.MI_BuildGhost_Invalid"));
	if (InvalidGhost.Succeeded())
	{
		GhostMaterialInvalid = InvalidGhost.Object;
	}
}

void ATDPlayerControllerBase::BeginPlay()
{
	Super::BeginPlay();

	// 相机靠鼠标贴边平移，塔防必须一直看得见光标；辅助函数内部只认本地控制器
	GeInput::SetModeOnController(this, DefaultInputMode);

	// 点 Play 后 Slate 焦点常留在 Outliner/Details，键盘进不了视口，WASD 就不响应；
	// 这里等价于帮用户点一下视口
	if (IsLocalController() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
}

void ATDPlayerControllerBase::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!InputComponent)
	{
		return;
	}

	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ATDPlayerControllerBase::HandleConfirmClicked);
	InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ATDPlayerControllerBase::CancelTowerPlacement);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ATDPlayerControllerBase::CancelTowerPlacement);

	InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ATDPlayerControllerBase::HandleDebugPlaceOne);
	InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ATDPlayerControllerBase::HandleDebugPlaceTwo);
	InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ATDPlayerControllerBase::HandleDebugPlaceThree);
	InputComponent->BindKey(EKeys::Four, IE_Pressed, this, &ATDPlayerControllerBase::HandleDebugSpawnEnemy);
	InputComponent->BindKey(EKeys::Five, IE_Pressed, this, &ATDPlayerControllerBase::HandleDebugDamageEnemy);
	InputComponent->BindKey(EKeys::Six, IE_Pressed, this, &ATDPlayerControllerBase::HandleDebugDamageBase);
}

void ATDPlayerControllerBase::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	if (GhostTower)
	{
		UpdatePlacement();
	}
}

/**********************************************************************/
/*                           Placement Flow                           */
/**********************************************************************/

bool ATDPlayerControllerBase::StartTowerPlacement(TSubclassOf<ATDTowerBase> TowerClass, const ATDTowerBase* VisualTemplate)
{
	if (!TowerClass)
	{
		Debug::Print(TEXT("[Build] 没配塔类"), TEXT("TD.Place.Result"), 3.f, FColor::Red);
		return false;
	}

	DestroyGhost();

	if (!ResolveGrid())
	{
		Debug::Print(TEXT("[Build] 关卡里没有 ATDGridVolume"), TEXT("TD.Place.Result"), 3.f, FColor::Red);
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	// 出生点无所谓，第一帧就会吸到光标格；不能用 AController::GetActorLocation，那个是 private
	const FTransform SpawnTransform(FRotator::ZeroRotator, CachedGrid->GetActorLocation());
	ATDTowerBase* NewGhost = World->SpawnActorDeferred<ATDTowerBase>(
		TowerClass, SpawnTransform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!NewGhost)
	{
		return false;
	}

	// 顺序要紧：先抄装配，后套幽灵材质 —— 换网格会把材质刷回网格自带的默认值
	NewGhost->CopyVisualAssemblyFrom(VisualTemplate);

	// 必须在 BeginPlay 之前标成 Ghost：不然它一落地就把格子占了
	NewGhost->SetGhostMode(true);
	NewGhost->SetGhostMaterial(GhostMaterialInvalid);
	NewGhost->FinishSpawning(SpawnTransform);

	GhostTower = NewGhost;
	GhostCell = FIntPoint::NoneValue;
	LastPlacementMessage.Reset();

	// 放置期间网格自己的悬停块让位，不然和 Ghost 的方块叠在一起
	CachedGrid->SetHoverMarkerEnabled(false);

	Debug::Print(TEXT("[Build] 进入放置模式：左键确认 / 右键或 Esc 取消"),
		TEXT("TD.Place.Result"), 4.f, FColor::Cyan);
	return true;
}

void ATDPlayerControllerBase::CancelTowerPlacement()
{
	if (!GhostTower)
	{
		return;
	}

	DestroyGhost();
	Debug::Print(TEXT("[Build] 已取消放置"), TEXT("TD.Place.Result"), 3.f, FColor::Orange);
}

/**********************************************************************/
/*                            Input & Tick                            */
/**********************************************************************/

void ATDPlayerControllerBase::UpdatePlacement()
{
	if (!CachedGrid && !ResolveGrid())
	{
		return;
	}

	FIntPoint Cell;
	if (!CachedGrid->GetCellUnderCursor(Cell))
	{
		SetGhostPlaceable(false, TEXT("网格外"));
		return;
	}

	if (Cell != GhostCell)
	{
		GhostCell = Cell;
		GhostTower->SnapToCell(Cell);
	}

	FString Reason;
	const bool bPlaceable = EvaluatePlacement(Cell, Reason);
	SetGhostPlaceable(bPlaceable, Reason);
}

void ATDPlayerControllerBase::HandleConfirmClicked()
{
	if (!GhostTower)
	{
		return;
	}

	// bGhostPlaceable 为真就说明光标格已经校验过了，不用再判 GhostCell
	if (!bGhostPlaceable)
	{
		Debug::Print(FString::Printf(TEXT("[Build] 放不下：%s"), *LastPlacementMessage),
			TEXT("TD.Place.Result"), 3.f, FColor::Red);
		return;
	}

	ATDPlayerStateBase* TDPlayerState = GetTDPlayerState();
	const int32 Cost = GhostTower->GetCost();

	// 顺序照「权威边界」：先校验 → 再扣钱 → 再落格。扣钱失败就原地不动，绝不先放塔再补钱
	if (!TDPlayerState || !TDPlayerState->TrySpendGold(Cost))
	{
		Debug::Print(TEXT("[Build] 金币不够，塔没放下"), TEXT("TD.Place.Result"), 3.f, FColor::Red);
		return;
	}

	// Ghost 直接转真身，省一次 Spawn，视觉上也不会闪一下；占格交给塔自己，EndPlay 会释放
	GhostTower->SetGhostMode(false);
	GhostTower->RegisterOccupation();

	Debug::Print(FString::Printf(TEXT("[Build] 放置成功 · 花费 %d · 余额 %d"), Cost, TDPlayerState->GetGold()),
		TEXT("TD.Place.Result"), 3.f, FColor::Green);

	GhostTower = nullptr;
	EndPlacementSession();
}

void ATDPlayerControllerBase::HandleDebugPlaceKey(int32 Index)
{
	const TSubclassOf<ATDTowerBase> ConfiguredClass = DebugTowerClasses.IsValidIndex(Index) ? DebugTowerClasses[Index] : nullptr;
	if (ConfiguredClass)
	{
		StartTowerPlacement(ConfiguredClass);
		return;
	}

	// 没配塔类就退回「关卡里已经摆好的那种塔」：类 + 装配都从那个实例拿。
	// 12.13 之后塔类会进数据表，这条只是 12.08 不做卡牌时的临时入口。
	if (const ATDTowerBase* PlacedTower = FindPlacedTower())
	{
		StartTowerPlacement(PlacedTower->GetClass(), PlacedTower);
		return;
	}

	Debug::Print(
		FString::Printf(TEXT("[Build] 数字键 %d 放不了：DebugTowerClasses 没配，关卡里也没有可参照的塔"), Index + 1),
		TEXT("TD.Place.Result"), 4.f, FColor::Red);
}

void ATDPlayerControllerBase::SetGhostPlaceable(bool bPlaceable, const FString& Message)
{
	// 只在可建性真的变了才换材质：每帧 SetMaterial 会一路把渲染状态标脏
	if (bPlaceable != bGhostPlaceable)
	{
		bGhostPlaceable = bPlaceable;

		if (GhostTower)
		{
			GhostTower->SetGhostMaterial(bPlaceable ? GhostMaterialValid : GhostMaterialInvalid);
		}
	}

	// 每帧都会走到这里，内容没变就别打屏，否则日志一秒几十条
	if (Message != LastPlacementMessage)
	{
		LastPlacementMessage = Message;
		Debug::Print(FString::Printf(TEXT("[Build] %s"), *Message), TEXT("TD.Place"),
			1.f, bPlaceable ? FColor::Green : FColor::Red);
	}
}

/**********************************************************************/
/*                         Dependency Lookup                          */
/**********************************************************************/

ATDGridVolume* ATDPlayerControllerBase::ResolveGrid()
{
	if (CachedGrid)
	{
		return CachedGrid;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<ATDGridVolume> It(World); It; ++It)
	{
		CachedGrid = *It;
		break;
	}

	return CachedGrid;
}

ATDPlayerStateBase* ATDPlayerControllerBase::GetTDPlayerState() const
{
	return GetPlayerState<ATDPlayerStateBase>();
}

ATDTowerBase* ATDPlayerControllerBase::FindPlacedTower() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<ATDTowerBase> It(World); It; ++It)
	{
		ATDTowerBase* Candidate = *It;
		// Ghost 也是塔，别把它当成参照物
		if (IsValid(Candidate) && !Candidate->IsGhost() && Candidate != GhostTower)
		{
			return Candidate;
		}
	}

	return nullptr;
}

/**********************************************************************/
/*                          Placement Rules                           */
/**********************************************************************/

bool ATDPlayerControllerBase::EvaluatePlacement(const FIntPoint& Cell, FString& OutReason) const
{
	if (!CachedGrid)
	{
		OutReason = TEXT("没有建造网格");
		return false;
	}

	// 格子能不能建（越界 / 路面 / 已有塔 / 没台子）只由网格一家说了算，这里不重复写
	if (!CachedGrid->CanBuildAt(Cell, &OutReason))
	{
		return false;
	}

	// 金币归 PlayerState，网格不该知道钱，所以这一条留在这儿
	const ATDPlayerStateBase* TDPlayerState = GetTDPlayerState();
	const int32 Cost = GhostTower ? GhostTower->GetCost() : 0;
	if (!TDPlayerState || !TDPlayerState->CanAfford(Cost))
	{
		OutReason = FString::Printf(TEXT("金币不够（需要 %d，现有 %d）"), Cost,
			TDPlayerState ? TDPlayerState->GetGold() : 0);
		return false;
	}

	OutReason = FString::Printf(TEXT("可建 · 花费 %d"), Cost);
	return true;
}

/**********************************************************************/
/*                         Placement Teardown                         */
/**********************************************************************/

void ATDPlayerControllerBase::DestroyGhost()
{
	if (GhostTower)
	{
		GhostTower->Destroy();
		GhostTower = nullptr;
	}

	EndPlacementSession();
}

void ATDPlayerControllerBase::EndPlacementSession()
{
	GhostCell = FIntPoint::NoneValue;
	bGhostPlaceable = false;
	LastPlacementMessage.Reset();

	if (CachedGrid)
	{
		CachedGrid->SetHoverMarkerEnabled(true);
	}
}

/**********************************************************************/
/*                            Debug Spawn                             */
/**********************************************************************/

void ATDPlayerControllerBase::HandleDebugSpawnEnemy()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 基地已经被打空就别再刷了（12.14 波次出兵也要先看这个）
	if (const ATDGameMode* GameMode = World->GetAuthGameMode<ATDGameMode>())
	{
		if (GameMode->IsGameOver())
		{
			Debug::Print(TEXT("[Debug] 本局已结束，不再刷怪"), TEXT("TD.Debug.SpawnEnemy"), 2.f, FColor::Red);
			return;
		}
	}

	// 出生点取路径起点；高度交给推进组件按胶囊半高对齐，这里只求别生在地里
	FVector EnemySpawnLocation = FVector::ZeroVector;
	if (const ATDPathSpline* FoundPath = ATDPathSpline::FindFirstInWorld(this))
	{
		EnemySpawnLocation = FoundPath->GetLocationAtDistance(0.f);
	}

	UClass* EnemyClass = DebugEnemyClass ? DebugEnemyClass.Get() : ATDEnemyBase::StaticClass();

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ATDEnemyBase* Enemy = World->SpawnActor<ATDEnemyBase>(
		EnemyClass, EnemySpawnLocation + FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, SpawnParams);

	if (!Enemy)
	{
		Debug::Print(TEXT("[Debug] 敌人生成失败"), TEXT("TD.Debug.SpawnEnemy"), 3.f, FColor::Red);
		return;
	}

	// 存活数归波次子系统，出生这一下也要记一笔，不然清场永远判不掉
	if (UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>())
	{
		Waves->NotifyEnemySpawned(Enemy);
	}

	Debug::Print(FString::Printf(TEXT("[Debug] 生成敌人 %s"), *Enemy->GetName()),
		TEXT("TD.Debug.SpawnEnemy"), 3.f, FColor::Green);
}

void ATDPlayerControllerBase::HandleDebugDamageEnemy()
{
	// 打离相机最近的那只：镜头里看得见的才是想验的
	const FVector Origin = GetPawn() ? GetPawn()->GetActorLocation() : FVector::ZeroVector;
	ATDCharacterBase* Nearest = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();

	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Candidate = *It;
		ATDCharacterBase* EnemyCharacter = Cast<ATDCharacterBase>(Candidate);
		if (!EnemyCharacter || EnemyCharacter->IsDead() || !TDTagHelper::HasTag(Candidate, TDTags::TD_Enemy))
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(Origin, Candidate->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Nearest = EnemyCharacter;
		}
	}

	if (!Nearest)
	{
		Debug::Print(TEXT("[Debug] 场上没有敌人"), TEXT("TD.Debug.Damage"), 2.f, FColor::Yellow);
		return;
	}

	Nearest->ApplyTDamage(DebugDamageAmount, this);
}

void ATDPlayerControllerBase::HandleDebugDamageBase()
{
	if (ATDPlayerStateBase* TDPlayerState = GetTDPlayerState())
	{
		TDPlayerState->ApplyBaseDamage(DebugBaseDamageAmount);
	}
}
