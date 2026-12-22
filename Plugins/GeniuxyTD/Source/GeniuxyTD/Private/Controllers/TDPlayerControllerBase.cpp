// Fill out your copyright notice in the Description page of Project Settings.


#include "Controllers/TDPlayerControllerBase.h"

#include "Actors/Tower/TDTowerBase.h"
#include "Blueprint/UserWidget.h"
#include "Camera/TDCameraPawn.h"
#include "Card/TDCardDeckComponent.h"
#include "Characters/Enemies/TDEnemyBase.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Frameworks/GameModes/TDGameMode.h"
#include "Frameworks/GameStates/TDGameStateBase.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "Grid/TDGridVolume.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInterface.h"
#include "Rendering/DrawElementTypes.h"
#include "Tags/TDTags.h"
#include "Types/TDTowerDef.h"
#include "UObject/ConstructorHelpers.h"
#include "Utils/GeDebugHelper.h"
#include "Utils/GeGameplayCueHelper.h"
#include "Utils/GeInputHelper.h"
#include "Utils/GeWorldHelper.h"
#include "Wave/TDWaveSubsystem.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/TDWidgetDebugPanel.h"
#include "Widgets/TDWidgetGameMain.h"
#include "Widgets/TDWidgetGameResult.h"
#include "Widgets/TDWidgetTowerDetail.h"

namespace
{
	/** 悬停在可选中塔上的提示光标：淡绿色箭头，热点和系统光标一样在左上角 */
	class SHoverTowerCursor : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SHoverTowerCursor) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs) {}

		virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override
		{
			return FVector2D(16.f, 20.f);
		}

		virtual int32 OnPaint(
			const FPaintArgs& Args,
			const FGeometry& AllottedGeometry,
			const FSlateRect& MyCullingRect,
			FSlateWindowElementList& OutDrawElements,
			int32 LayerId,
			const FWidgetStyle& InWidgetStyle,
			bool bParentEnabled) const override
		{
			const FLinearColor Color(0.55f, 1.f, 0.55f, 0.95f);
			const TArray<FVector2f> ArrowPoints = {
				FVector2f(0.f, 0.f), FVector2f(0.f, 16.f), FVector2f(4.f, 12.f),
				FVector2f(7.f, 19.f), FVector2f(10.f, 17.5f), FVector2f(7.f, 10.5f),
				FVector2f(12.f, 10.5f), FVector2f(0.f, 0.f),
			};
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), ArrowPoints,
				ESlateDrawEffect::None, Color, true, 1.8f);
			return LayerId + 1;
		}
	};
}

ATDPlayerControllerBase::ATDPlayerControllerBase()
{
	// 手牌 / 费用 / 冷却挂在控制器上，蓝图继承自带，不需要另外建组件
	CardDeck = CreateDefaultSubobject<UTDCardDeckComponent>(TEXT("CardDeck"));

	// HUD 默认用纯 C++ 的那棵控件树；要换 WBP 子类在蓝图里把 GameWidgetClass 指过去
	GameWidgetClass = UTDWidgetGameMain::StaticClass();

	// 塔详情面板同理：蓝图里把 TowerPanelClass 指到 BP_Widget_TowerDetail
	TowerPanelClass = UTDWidgetTowerDetail::StaticClass();

	// 结算面板同理：蓝图里把 GameResultWidgetClass 指到 BP_Widget_GameResult
	GameResultWidgetClass = UTDWidgetGameResult::StaticClass();

	// 调试总表同理：蓝图里把 DebugPanelClass 指到 BP_Widget_DebugPanel
	DebugPanelClass = UTDWidgetDebugPanel::StaticClass();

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
	CreateTowerPanel();
	CreateDebugPanel();
	CreateGameResultPanel();
	TryBindGameState();
}

void ATDPlayerControllerBase::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!InputComponent)
	{
		return;
	}

	// 左键：放塔 / 选塔；右键和 Esc：取消放置 / 取消选中（都在 HandleXxx 里分流）
	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ATDPlayerControllerBase::HandleLeftClick);
	InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ATDPlayerControllerBase::HandleCancelInput);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ATDPlayerControllerBase::HandleCancelInput);

	InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ATDPlayerControllerBase::HandleUseCardOne);
	InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ATDPlayerControllerBase::HandleUseCardTwo);
	InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ATDPlayerControllerBase::HandleUseCardThree);
	InputComponent->BindKey(EKeys::Four, IE_Pressed, this, &ATDPlayerControllerBase::HandleDebugSpawnEnemy);
	InputComponent->BindKey(EKeys::Five, IE_Pressed, this, &ATDPlayerControllerBase::HandleDebugDamageBase);
	InputComponent->BindKey(EKeys::Six, IE_Pressed, this, &ATDPlayerControllerBase::HandleDebugStartWave);
	InputComponent->BindKey(EKeys::F1, IE_Pressed, this, &ATDPlayerControllerBase::HandleToggleDebugPanel);

	// F9 暂停 / F2 倍速：暂停时也要能按，这两个要放行暂停期输入（其余按键暂停时自动失效）
	InputComponent->BindKey(EKeys::F9, IE_Pressed, this, &ATDPlayerControllerBase::HandleTogglePause).bExecuteWhenPaused = true;
	InputComponent->BindKey(EKeys::F2, IE_Pressed, this, &ATDPlayerControllerBase::HandleToggleGameSpeed).bExecuteWhenPaused = true;
}

void ATDPlayerControllerBase::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	if (!BoundGameState.IsValid())
	{
		TryBindGameState();
	}

	if (GhostTower)
	{
		UpdatePlacement();
	}

	// 被选中的塔卖掉了 / 被销毁了：清掉选中，面板跟着收起
	if (!SelectedTower.IsExplicitlyNull() && !SelectedTower.IsValid())
	{
		SetSelectedTower(nullptr);
	}

	UpdateHoverCursor();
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

void ATDPlayerControllerBase::CreateTowerPanel()
{
	// 只给本地玩家建：面板跟着选中塔显隐，没选中时自己收起
	if (!IsLocalController() || TowerPanel)
	{
		return;
	}

	TowerPanel = CreateWidget<UTDWidgetTowerDetail>(
		this, TowerPanelClass ? TowerPanelClass.Get() : UTDWidgetTowerDetail::StaticClass()
	);
	if (TowerPanel)
	{
		TowerPanel->AddToViewport();
	}
}

/**********************************************************************/
/*                            Game Result                             */
/**********************************************************************/

void ATDPlayerControllerBase::RequestRestart()
{
	// 世界在服务器上：本机只发请求，真正清场 / 复位由服务器那份控制器转给 GameMode
	ServerRequestRestart();
}

void ATDPlayerControllerBase::CreateGameResultPanel()
{
	// 只给本地玩家建：结算面板是本地 UI
	if (!IsLocalController() || GameResultPanel)
	{
		return;
	}

	GameResultPanel = CreateWidget<UTDWidgetGameResult>(
		this, GameResultWidgetClass ? GameResultWidgetClass.Get() : UTDWidgetGameResult::StaticClass());
	if (GameResultPanel)
	{
		// 排在上面：DebugPanel / 塔详情都是默认层，结算时它要盖住全屏
		GameResultPanel->AddToViewport(10);
	}
}

void ATDPlayerControllerBase::TryBindGameState()
{
	ATDGameStateBase* TDGameState = GetWorld() ? GetWorld()->GetGameState<ATDGameStateBase>() : nullptr;
	if (!TDGameState || TDGameState == BoundGameState.Get())
	{
		return;
	}

	// 换关 / 重连后旧 GameState 的委托要先摘掉，否则旧的那份还会回调到本控制器
	if (ATDGameStateBase* OldState = BoundGameState.Get())
	{
		OldState->OnGameResultChanged.RemoveAll(this);
		OldState->OnBaseDamaged.RemoveAll(this);
	}

	BoundGameState = TDGameState;
	TDGameState->OnGameResultChanged.AddUObject(this, &ThisClass::HandleGameResultChanged);
	TDGameState->OnBaseDamaged.AddUObject(this, &ThisClass::HandleBaseDamaged);
	HandleGameResultChanged();
}

void ATDPlayerControllerBase::HandleGameResultChanged()
{
	if (!IsGameEnded())
	{
		return;
	}

	// 本局结束：收起放置与选中，鼠标交给结算面板
	CancelTowerPlacement();
	SetSelectedTower(nullptr);
}

void ATDPlayerControllerBase::ServerRequestRestart_Implementation()
{
	ATDGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ATDGameMode>() : nullptr;
	if (GameMode && IsGameEnded())
	{
		GameMode->RestartMatch();
	}
}

bool ATDPlayerControllerBase::IsGameEnded() const
{
	const ATDGameStateBase* TDGameState = GetWorld() ? GetWorld()->GetGameState<ATDGameStateBase>() : nullptr;
	return TDGameState && TDGameState->IsGameEnded();
}

/**********************************************************************/
/*                            Time Control                            */
/**********************************************************************/

void ATDPlayerControllerBase::HandleTogglePause()
{
	if (!IsLocalController() || IsGameEnded())
	{
		return;
	}

	// 即将暂停时本地先收掉 Ghost 和选中：客户端世界要等服务器复制过来才停，这段空档 PlayerTick 还在跑
	if (!GeWorld::IsPaused(this))
	{
		CancelTowerPlacement();
		SetSelectedTower(nullptr);
	}

	// 只发请求：暂停由服务器写 WorldSettings 的 PauserPlayerState，自己这边等复制
	ServerTogglePause();
}

void ATDPlayerControllerBase::HandleToggleGameSpeed()
{
	if (!IsLocalController() || IsGameEnded())
	{
		return;
	}

	ServerToggleGameSpeed();
}

void ATDPlayerControllerBase::ServerTogglePause_Implementation()
{
	if (ATDGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ATDGameMode>() : nullptr)
	{
		GameMode->TogglePauseOnServer(this);
	}
}

void ATDPlayerControllerBase::ServerToggleGameSpeed_Implementation()
{
	if (ATDGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ATDGameMode>() : nullptr)
	{
		GameMode->ToggleGameSpeedOnServer();
	}
}

void ATDPlayerControllerBase::ClientSetTimeControl_Implementation(bool bPaused, float Speed)
{
	// 只有本地玩家有 HUD；服务器上那些远程客户端的控制器这里是空的
	if (GameWidget)
	{
		GameWidget->SetTimeControlState(bPaused, Speed);
	}
}

/**********************************************************************/
/*                        Base Damage Feedback                        */
/**********************************************************************/

void ATDPlayerControllerBase::HandleBaseDamaged(int32 Damage)
{
	if (!IsLocalController() || Damage <= 0)
	{
		return;
	}

	// 基地血没有 ASC：本机直接发 cue（ExecuteLocal 不经 ASC），镜头震屏由 TDGameplayCue_BaseHit 决定
	if (ATDCameraPawn* CameraPawn = Cast<ATDCameraPawn>(GetPawn()))
	{
		GeGameplayCue::ExecuteLocal(CameraPawn, TDTags::TD_Cue_BaseHit,
			GeGameplayCue::MakeParams(nullptr, CameraPawn->GetActorLocation(), static_cast<float>(Damage)));
	}
}

/**********************************************************************/
/*                           Placement Flow                           */
/**********************************************************************/

bool ATDPlayerControllerBase::StartTowerPlacement(const FGameplayTag& CardTag)
{
	if (IsGameEnded())
	{
		Debug::Print(TEXT("[Build] 本局已结束，不能再放塔"), TEXT("TD.Place.Result"), 3.f, FColor::Red);
		return false;
	}

	if (GeWorld::IsPaused(this))
	{
		Debug::Print(TEXT("[Build] 已暂停，不能放塔"), TEXT("TD.Place.Result"), 3.f, FColor::Yellow);
		return false;
	}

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
	// 进放置模式就取消选中：面板和 Ghost 同时出现会抢同一块屏幕
	SetSelectedTower(nullptr);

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

	// 本局已结束 / 暂停中：客户端的放置请求一律作废（结算面板 / 暂停生效那一下可能还有在途请求）
	if (IsGameEnded() || GeWorld::IsPaused(this))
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
/*                          Tower Selection                           */
/**********************************************************************/

void ATDPlayerControllerBase::SetSelectedTower(ATDTowerBase* NewTower)
{
	// 取消选中也算「变了」：塔被销毁后弱指针只剩空值，得能广播出去让面板收起
	const bool bSame = NewTower ? SelectedTower.Get() == NewTower : SelectedTower.IsExplicitlyNull();
	if (bSame)
	{
		return;
	}

	SelectedTower = NewTower;
	OnTowerSelectionChanged.Broadcast();
}

ATDTowerBase* ATDPlayerControllerBase::FindTowerAtCursor()
{
	FVector RayOrigin;
	FVector RayDir;
	if (!DeprojectMousePositionToWorld(RayOrigin, RayDir))
	{
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	const ATDPlayerStateBase* LocalPlayerState = GetPlayerState<ATDPlayerStateBase>();
	if (!LocalPlayerState)
	{
		return nullptr;
	}

	// 点塔按包围盒算，不按「光标下的地面格」：透视相机下点塔身/塔顶，射线打到地面的位置会偏到
	// 后面的格子（越靠屏幕边缘偏得越多），按格位找就会点不中
	const FVector RayEnd = RayOrigin + RayDir * 200000.f;
	ATDTowerBase* BestTower = nullptr;
	float BestTime = TNumericLimits<float>::Max();

	for (TActorIterator<ATDTowerBase> It(World); It; ++It)
	{
		ATDTowerBase* Candidate = *It;
		if (!IsValid(Candidate) || Candidate->IsGhost())
		{
			continue;
		}

		// 只选自己的塔：面板上的升级 / 出售只该作用于自己的塔
		if (Candidate->GetOwnerPlayerState() != LocalPlayerState)
		{
			continue;
		}

		// bNonColliding = true：塔身/武器都没开碰撞，包围盒得连网格一起算
		const FBox Bounds = Candidate->GetComponentsBoundingBox(true);
		if (!Bounds.IsValid)
		{
			continue;
		}

		FVector HitLocation;
		FVector HitNormal;
		float HitTime = 0.f;
		if (FMath::LineExtentBoxIntersection(
				Bounds, RayOrigin, RayEnd, FVector::ZeroVector, HitLocation, HitNormal, HitTime)
			&& HitTime < BestTime)
		{
			BestTime = HitTime;
			BestTower = Candidate;
		}
	}

	return BestTower;
}

void ATDPlayerControllerBase::UpdateHoverCursor()
{
	// 放塔时左键是确认落塔，不提示选塔；服务器 / 非本地控制器没有光标
	const bool bHovering = !GhostTower && !GetSelectedTower() && IsLocalController() && FindTowerAtCursor() != nullptr;
	if (bHovering == bHoveringSelectableTower)
	{
		return;
	}

	bHoveringSelectableTower = bHovering;
	SetHoverCursorEnabled(bHovering);
}

void ATDPlayerControllerBase::SetHoverCursorEnabled(bool bEnabled)
{
	UWorld* World = GetWorld();
	UGameViewportClient* GameViewport = World ? World->GetGameViewport() : nullptr;
	if (!GameViewport)
	{
		return;
	}

	if (bEnabled)
	{
		if (!HoverCursorWidget.IsValid())
		{
			HoverCursorWidget = SNew(SHoverTowerCursor);
		}

		GameViewport->SetSoftwareCursorWidget(EMouseCursor::Default, HoverCursorWidget);
		return;
	}

	// 传空控件移除 Default 的映射，光标恢复系统默认
	TSharedPtr<SWidget> NoCursor;
	GameViewport->SetSoftwareCursorWidget(EMouseCursor::Default, NoCursor);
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
	if (!CachedGrid->GetCellUnderCursor(Cell, this))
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

void ATDPlayerControllerBase::HandleLeftClick()
{
	// 结算面板出来 / 暂停时世界点击不生效
	if (IsGameEnded() || GeWorld::IsPaused(this))
	{
		return;
	}

	if (GhostTower)
	{
		HandleConfirmClicked();
		return;
	}

	// 没在放塔：点塔选中它，点空处 / 网格外清空选中
	ATDTowerBase* Tower = FindTowerAtCursor();
	SetSelectedTower(Tower);

	if (Tower)
	{
		Debug::Print(FString::Printf(TEXT("[Tower] 选中 %s"), *Tower->GetName()), TEXT("TD.Tower.Select"), 2.f, FColor::Cyan);
	}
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

void ATDPlayerControllerBase::HandleCancelInput()
{
	if (GhostTower)
	{
		CancelTowerPlacement();
		return;
	}

	SetSelectedTower(nullptr);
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
	if (GeWorld::IsPaused(this))
	{
		return;
	}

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
	if (GeWorld::IsPaused(this))
	{
		return;
	}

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
	if (GeWorld::IsPaused(this))
	{
		return;
	}

	if (UTDWaveSubsystem* Waves = GetWorld() ? GetWorld()->GetSubsystem<UTDWaveSubsystem>() : nullptr)
	{
		Waves->StartNextWave();
	}
}

/**********************************************************************/
/*                            Debug Panel                             */
/**********************************************************************/

void ATDPlayerControllerBase::CreateDebugPanel()
{
	// 只给本地玩家建：总表只是给眼睛看的调试信息
	if (!IsLocalController() || DebugPanel)
	{
		return;
	}

	DebugPanel = CreateWidget<UTDWidgetDebugPanel>(
		this, DebugPanelClass ? DebugPanelClass.Get() : UTDWidgetDebugPanel::StaticClass());
	if (DebugPanel)
	{
		DebugPanel->AddToViewport();
		DebugPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void ATDPlayerControllerBase::HandleToggleDebugPanel()
{
	if (!DebugPanel)
	{
		return;
	}

	if (DebugPanel->GetVisibility() == ESlateVisibility::Collapsed)
	{
		// 打开时重读一遍表：调试时可能刚在编辑器里改完表重新编译
		DebugPanel->RefreshSummary();
		// 自己不挡点击，但里面的滚动框要能命中（滚轮翻内容）
		DebugPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		// 打开就抢焦点；点面板里也会重新抢
		DebugPanel->SetFocus();
	}
	else
	{
		DebugPanel->SetVisibility(ESlateVisibility::Collapsed);
		// 关掉后把键盘焦点还给视口，1/2/3/6 这些按键还能用
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().SetAllUserFocusToGameViewport();
		}
	}
}
