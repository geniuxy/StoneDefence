// Fill out your copyright notice in the Description page of Project Settings.


#include "Controllers/TDPlayerControllerBase.h"

#include "Actors/Tower/TDTowerBase.h"
#include "Blueprint/UserWidget.h"
#include "Card/TDCardDeckComponent.h"
#include "Characters/Enemies/TDEnemyBase.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Frameworks/GameStates/TDGameStateBase.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "Grid/TDGridVolume.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInterface.h"
#include "Tags/TDTags.h"
#include "Types/TDTowerDef.h"
#include "UObject/ConstructorHelpers.h"
#include "Utils/GeDebugHelper.h"
#include "Utils/GeInputHelper.h"
#include "Wave/TDWaveSubsystem.h"
#include "Widgets/TDWidgetGameMain.h"

ATDPlayerControllerBase::ATDPlayerControllerBase()
{
	// 手牌 / 费用 / 冷却挂在控制器上，蓝图继承自带，不需要另外建组件
	CardDeck = CreateDefaultSubobject<UTDCardDeckComponent>(TEXT("CardDeck"));

	// HUD 默认用纯 C++ 的那棵控件树；要换 WBP 子类在蓝图里把 GameWidgetClass 指过去
	GameWidgetClass = UTDWidgetGameMain::StaticClass();

	// 调试刷怪默认走小兵那一行；快速 / 飞行在蓝图里改 tag 就行
	DebugEnemyTag = TDTags::TD_Enemy_Minion;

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

	CreateGameWidget();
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

	InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ATDPlayerControllerBase::HandleUseCardOne);
	InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ATDPlayerControllerBase::HandleUseCardTwo);
	InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ATDPlayerControllerBase::HandleUseCardThree);
	InputComponent->BindKey(EKeys::Four, IE_Pressed, this, &ATDPlayerControllerBase::HandleDebugSpawnEnemy);
	InputComponent->BindKey(EKeys::Five, IE_Pressed, this, &ATDPlayerControllerBase::HandleDebugDamageBase);
	InputComponent->BindKey(EKeys::Six, IE_Pressed, this, &ATDPlayerControllerBase::HandleDebugStartWave);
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
/*                             HUD Widget                             */
/**********************************************************************/

void ATDPlayerControllerBase::CreateGameWidget()
{
	// 只给本地玩家建：服务器上的其他控制器不用画界面；数据源 HUD 自己绑，晚到会自己补
	if (!IsLocalController() || GameWidget)
	{
		return;
	}

	GameWidget = CreateWidget<UTDWidgetGameMain>(this, GameWidgetClass ? GameWidgetClass.Get() : UTDWidgetGameMain::StaticClass());
	if (GameWidget)
	{
		GameWidget->AddToViewport();
	}
}

/**********************************************************************/
/*                           Placement Flow                           */
/**********************************************************************/

bool ATDPlayerControllerBase::StartTowerPlacement(const FGameplayTag& CardTag)
{
	const FGameplayTag TowerTag = CardDeck ? CardDeck->GetTowerTag(CardTag) : FGameplayTag();
	const FTDTowerDef* TowerDef = TDTowerDefs::Find(TowerTag);
	const TSubclassOf<ATDTowerBase> TowerClass = TowerDef ? TowerDef->TowerClass : nullptr;
	if (!TowerClass)
	{
		Debug::Print(
			FString::Printf(TEXT("[Build] 卡「%s」对应的塔「%s」在 DT_Actor_Tower 里没有行（或没填 TowerClass）"),
				*CardTag.ToString(), *TowerTag.ToString()),
			TEXT("TD.Place.Result"), 3.f, FColor::Red);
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

	// 出生点在Grid的原点的10000高的位置，第一帧就会吸到光标格；不能用 AController::GetActorLocation，那个是 private
	const FTransform SpawnTransform(
		FRotator::ZeroRotator,
		FVector(CachedGrid->GetActorLocation().X, CachedGrid->GetActorLocation().Y, 10000)
	);
	ATDTowerBase* NewGhost = World->SpawnActorDeferred<ATDTowerBase>(
		TowerClass, SpawnTransform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!NewGhost)
	{
		return false;
	}

	// 顺序有讲究：先标 Ghost（不占格、不授予能力）→ 再按表套装配 → 最后盖幽灵材质。
	// 反过来做的话，套表里的 SetSkeletalMesh / SetMaterial 会把幽灵材质刷掉，预览就不是半透明的了
	NewGhost->EnterGhostMode();
	NewGhost->SetupFromTowerDef(TowerTag);
	NewGhost->SetGhostMaterial(GhostMaterialInvalid);
	// Ghost 只是本地预览，关掉复制；真塔由服务器 Spawn（塔类本身是 bReplicates = true）
	NewGhost->SetReplicates(false);
	NewGhost->FinishSpawning(SpawnTransform);

	GhostTower = NewGhost;
	GhostCell = FIntPoint::NoneValue;
	PlacingCardTag = CardTag;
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

void ATDPlayerControllerBase::ServerRequestPlaceTower_Implementation(FGameplayTag CardTag, FIntPoint Cell)
{
	if (!CardDeck || Cell == FIntPoint::NoneValue)
	{
		return;
	}

	// 卡能不能用（有这行 / 在手牌里 / 冷却结束 / 金币够）由卡牌组件一家判
	FString Reason;
	if (!CardDeck->CanUseCardByTag(CardTag, &Reason))
	{
		Debug::Print(FString::Printf(TEXT("[Build] 服务器拒绝：%s"), *Reason),
			TEXT("TD.Place.Server"), 3.f, FColor::Red);
		return;
	}

	const FGameplayTag TowerTag = CardDeck->GetTowerTag(CardTag);

	ATDGridVolume* GridVolume = ResolveGrid();
	if (!GridVolume)
	{
		Debug::Print(TEXT("[Build] 服务器没有建造网格，请求作废"), TEXT("TD.Place.Server"), 3.f, FColor::Red);
		return;
	}

	if (!GridVolume->CanBuildAt(Cell, &Reason))
	{
		Debug::Print(FString::Printf(TEXT("[Build] 服务器拒绝：%s"), *Reason),
			TEXT("TD.Place.Server"), 3.f, FColor::Red);
		return;
	}

	// 先校验 → 再扣钱 → 再落格；落塔失败把刚扣的钱原样退回
	const int32 Cost = CardDeck->GetCost(CardTag);
	ATDPlayerStateBase* TDPlayerState = GetPlayerState<ATDPlayerStateBase>();
	if (!TDPlayerState || !TDPlayerState->CanAfford(Cost))
	{
		Debug::Print(TEXT("[Build] 服务器判定金币不够，塔没放下"), TEXT("TD.Place.Server"), 3.f, FColor::Red);
		return;
	}

	TDPlayerState->ServerTrySpendGold(Cost);
	if (!SpawnTowerOnServer(TowerTag, Cell))
	{
		TDPlayerState->ServerAddGold(Cost);
		Debug::Print(TEXT("[Build] 生成塔失败，金币已退回"), TEXT("TD.Place.Server"), 3.f, FColor::Red);
		return;
	}

	// 落塔成功才起冷却：取消 / 校验失败 / 落塔失败都不进冷却
	CardDeck->BeginCooldownOnServer(CardTag);
	Debug::Print(FString::Printf(TEXT("[Build] 落塔成功 · 格 (%d,%d) · 花费 %d"), Cell.X, Cell.Y, Cost),
		TEXT("TD.Place.Server"), 3.f, FColor::Green);
}

ATDTowerBase* ATDPlayerControllerBase::SpawnTowerOnServer(FGameplayTag TowerTag, const FIntPoint& Cell)
{
	const FTDTowerDef* TowerDef = TDTowerDefs::Find(TowerTag);
	const TSubclassOf<ATDTowerBase> TowerClass = TowerDef ? TowerDef->TowerClass : nullptr;
	UWorld* World = GetWorld();
	ATDGridVolume* GridVolume = ResolveGrid();
	if (!TowerClass || !World || !GridVolume)
	{
		return nullptr;
	}

	const FTransform SpawnTransform(FRotator::ZeroRotator, GridVolume->GetCellBuildLocation(Cell));
	ATDTowerBase* NewTower = World->SpawnActorDeferred<ATDTowerBase>(
		TowerClass, SpawnTransform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!NewTower)
	{
		return nullptr;
	}

	// 外观 / 事件 / 能力都在生成阶段按 tag 套好（表里配的，不用在这里抄）：套完再 FinishSpawning，
	// BeginPlay 里只剩 GAS 初始化（属性也按这个 tag 认行）
	NewTower->SetupFromTowerDef(TowerTag);
	NewTower->FinishSpawning(SpawnTransform);

	// BeginPlay 时格位还是 NoneValue（所以不会自己占格），落格和占格在这里补
	NewTower->SnapToCell(Cell);
	NewTower->RegisterOccupation();
	return NewTower;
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

	// 客户端只做本地预判拿即时反馈；真正的校验 → 扣钱 → 落格 → 起冷却全在服务器
	FString Reason;
	if (!CardDeck || !CardDeck->CanUseCardByTag(PlacingCardTag, &Reason))
	{
		Debug::Print(FString::Printf(TEXT("[Build] 放不下：%s"), *Reason),
			TEXT("TD.Place.Result"), 3.f, FColor::Red);
		return;
	}

	const FIntPoint Cell = GhostCell;
	const int32 Cost = CardDeck->GetCost(PlacingCardTag);

	Debug::Print(FString::Printf(TEXT("[Build] 已请求建造 · 花费 %d"), Cost),
		TEXT("TD.Place.Result"), 3.f, FColor::Green);

	ServerRequestPlaceTower(PlacingCardTag, Cell);

	// Ghost 只是预览：真塔由服务器生成，这里必须销毁。原地转真身只有本机看得见
	DestroyGhost();
}

void ATDPlayerControllerBase::HandleUseCardKey(int32 Index)
{
	if (CardDeck)
	{
		CardDeck->RequestUseCard(Index);
	}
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
	const ATDPlayerStateBase* TDPlayerState = GetPlayerState<ATDPlayerStateBase>();
	const int32 Cost = GhostTower ? GhostTower->GetCost(GhostTower->GetActorTag()) : 0;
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
	PlacingCardTag = FGameplayTag();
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
	// 敌人只能在服务器 Spawn，否则只有自己看得见；控制器有连接，让它转一手
	ServerSpawnDebugEnemy();
}

void ATDPlayerControllerBase::ServerSpawnDebugEnemy_Implementation()
{
	// 生成只留一条路：出生点、身份 tag 的写入顺序、存活计数都归波次子系统，
	// 这里再抄一遍迟早和它走偏（调试刷怪也一样要能清场判定）
	if (UTDWaveSubsystem* Waves = GetWorld() ? GetWorld()->GetSubsystem<UTDWaveSubsystem>() : nullptr)
	{
		if (const ATDEnemyBase* Enemy = Waves->SpawnEnemyOnServer(DebugEnemyTag))
		{
			Debug::Print(FString::Printf(TEXT("[Debug] 生成敌人 %s"), *Enemy->GetName()),
				TEXT("TD.Debug.SpawnEnemy"), 3.f, FColor::Green);
		}
	}
}

void ATDPlayerControllerBase::HandleDebugDamageBase()
{
	// GameState 没有 owning connection，客户端不能直接对它发 Server RPC，所以让控制器转一手
	ServerDebugDamageBase();
}

void ATDPlayerControllerBase::ServerDebugDamageBase_Implementation()
{
	if (ATDGameStateBase* TDGameState = GetWorld() ? GetWorld()->GetGameState<ATDGameStateBase>() : nullptr)
	{
		TDGameState->ServerApplyBaseDamage(DebugBaseDamageAmount);
	}
}

void ATDPlayerControllerBase::HandleDebugStartWave()
{
	// 和扣基地血同一个理由：波次子系统挂在服务端世界上，客户端要让自己的控制器转一手
	ServerRequestStartWave();
}

void ATDPlayerControllerBase::ServerRequestStartWave_Implementation()
{
	if (UTDWaveSubsystem* Waves = GetWorld() ? GetWorld()->GetSubsystem<UTDWaveSubsystem>() : nullptr)
	{
		Waves->StartNextWave();
	}
}
