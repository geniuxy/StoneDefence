#include "Widgets/TDWidgetTowerDetail.h"

#include "Actors/Tower/TDTowerBase.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "CommonTextBlock.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Widget.h"
#include "Controllers/TDPlayerControllerBase.h"
#include "Frameworks/PlayerStates/TDPlayerStateBase.h"
#include "Types/TDTowerDef.h"
#include "Widgets/Components/Button/GeCommonButtonBase.h"

namespace
{
	/** 面板和单位屏幕位置之间的间隙（UMG 本地单位，已经除过 DPI 缩放） */
	constexpr float PanelGap = 12.f;
}

/**********************************************************************/
/*                             Lifecycle                              */
/**********************************************************************/

void UTDWidgetTowerDetail::NativeConstruct()
{
	Super::NativeConstruct();

	// WBP 里那块面板根：运行时按名字取，不加 BindWidget 就不用重编 WBP
	PanelRoot = GetWidgetFromName(FName(TEXT("TowerPanelRoot")));

	if (UpgradeButton)
	{
		UpgradeButton->OnClicked().AddUObject(this, &ThisClass::HandleUpgradeClicked);
	}

	if (SellButton)
	{
		SellButton->OnClicked().AddUObject(this, &ThisClass::HandleSellClicked);
	}

	ATDPlayerControllerBase* Controller = GetTDController();
	if (Controller)
	{
		BoundController = Controller;
		Controller->OnTowerSelectionChanged.AddUObject(this, &ThisClass::HandleSelectionChanged);

		// PlayerState 一般在面板构造时就有了；晚到的话在选中变化时补绑
		if (ATDPlayerStateBase* PlayerState = Controller->GetPlayerState<ATDPlayerStateBase>())
		{
			BoundPlayerState = PlayerState;
			PlayerState->OnGoldChanged.AddUObject(this, &ThisClass::HandleGoldChanged);
		}
	}

	BindSelectedTower(GetSelectedTower());
	RefreshPanel();
}

void UTDWidgetTowerDetail::NativeDestruct()
{
	if (UpgradeButton)
	{
		UpgradeButton->OnClicked().RemoveAll(this);
	}

	if (SellButton)
	{
		SellButton->OnClicked().RemoveAll(this);
	}

	UnbindSources();

	Super::NativeDestruct();
}

void UTDWidgetTowerDetail::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 面板显示时才需要跟位置：选中塔没了 / 面板收起了就不用算
	if (!PanelRoot || !GetSelectedTower())
	{
		return;
	}

	UpdatePanelPosition();
}

/**********************************************************************/
/*                            Data Binding                            */
/**********************************************************************/

void UTDWidgetTowerDetail::HandleSelectionChanged()
{
	if (!BoundPlayerState.IsValid())
	{
		if (ATDPlayerControllerBase* Controller = BoundController.Get())
		{
			if (ATDPlayerStateBase* PlayerState = Controller->GetPlayerState<ATDPlayerStateBase>())
			{
				BoundPlayerState = PlayerState;
				PlayerState->OnGoldChanged.AddUObject(this, &ThisClass::HandleGoldChanged);
			}
		}
	}

	BindSelectedTower(GetSelectedTower());
	RefreshPanel();
}

void UTDWidgetTowerDetail::HandleGoldChanged(int32 NewGold)
{
	RefreshButtons();
}

void UTDWidgetTowerDetail::HandleTowerChanged()
{
	RefreshPanel();
}

void UTDWidgetTowerDetail::UnbindSources()
{
	if (ATDPlayerControllerBase* Controller = BoundController.Get())
	{
		Controller->OnTowerSelectionChanged.RemoveAll(this);
	}

	if (ATDPlayerStateBase* PlayerState = BoundPlayerState.Get())
	{
		PlayerState->OnGoldChanged.RemoveAll(this);
	}

	if (ATDTowerBase* Tower = BoundTower.Get())
	{
		Tower->OnTowerChanged.RemoveAll(this);
	}

	BoundController.Reset();
	BoundPlayerState.Reset();
	BoundTower.Reset();
}

void UTDWidgetTowerDetail::BindSelectedTower(ATDTowerBase* NewTower)
{
	if (BoundTower.Get() == NewTower)
	{
		if (!NewTower)
		{
			BoundTower.Reset();
		}
		return;
	}

	if (ATDTowerBase* OldTower = BoundTower.Get())
	{
		OldTower->OnTowerChanged.RemoveAll(this);
	}

	BoundTower = NewTower;
	if (NewTower)
	{
		NewTower->OnTowerChanged.AddUObject(this, &ThisClass::HandleTowerChanged);
	}
}

/**********************************************************************/
/*                              Refresh                               */
/**********************************************************************/

void UTDWidgetTowerDetail::RefreshPanel()
{
	const ATDTowerBase* Tower = GetSelectedTower();
	if (!Tower)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	// 显示用 SelfHitTestInvisible：根 CanvasPanel 铺满全屏，Visible 会把整屏的世界点击都吞掉，
	// 只有面板里的 Border / 按钮自己可点，空白处要让点击穿到游戏视口
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	if (TowerNameText)
	{
		const FTDTowerDef* TowerDef = TDTowerDefs::Find(Tower->GetActorTag());
		const FText Name = (TowerDef && !TowerDef->DisplayName.IsEmpty())
			? TowerDef->DisplayName
			: FText::FromString(Tower->GetActorTag().ToString());
		TowerNameText->SetText(Name);
	}

	if (LevelText)
	{
		LevelText->SetText(FText::FromString(FString::Printf(TEXT("等级 %d / %d"), Tower->GetTowerLevel(), Tower->GetMaxLevel())));
	}

	if (StatsText)
	{
		StatsText->SetText(FText::FromString(FString::Printf(
			TEXT("伤害 %.0f  射程 %.0f  间隔 %.2fs"),
			Tower->GetAttackDamage(),
			Tower->GetAttackRange(),
			Tower->GetAttackInterval())));
	}

	RefreshButtons();
}

void UTDWidgetTowerDetail::RefreshButtons()
{
	const ATDTowerBase* Tower = GetSelectedTower();
	if (!Tower)
	{
		return;
	}

	// 升级：满级 / 钱不够都置灰，原因放 ToolTip（和卡牌栏同一个套路）
	if (UpgradeButton)
	{
		FString Reason;
		const bool bCanUpgrade = Tower->CanUpgrade(&Reason);
		const bool bMaxLevel = Tower->GetTowerLevel() >= Tower->GetMaxLevel();
		const FText Label = bMaxLevel
			? FText::FromString(TEXT("已满级"))
			: FText::FromString(FString::Printf(TEXT("升级 %d"), Tower->GetUpgradeCost()));
		UpgradeButton->SetButtonText(Label, ESdTextJustify::Center);
		UpgradeButton->SetIsEnabled(bCanUpgrade);
		UpgradeButton->SetRenderOpacity(bCanUpgrade ? 1.f : 0.5f);
		UpgradeButton->SetToolTipText(FText::FromString(Reason));
	}

	if (SellButton)
	{
		SellButton->SetButtonText(
			FText::FromString(FString::Printf(TEXT("出售 +%d"), Tower->GetSellRefund())),
			ESdTextJustify::Center);
	}
}

/**********************************************************************/
/*                               Layout                               */
/**********************************************************************/

void UTDWidgetTowerDetail::UpdatePanelPosition()
{
	const ATDTowerBase* Tower = GetSelectedTower();
	ATDPlayerControllerBase* Controller = GetTDController();
	UCanvasPanelSlot* PanelSlot = PanelRoot ? Cast<UCanvasPanelSlot>(PanelRoot->Slot) : nullptr;
	if (!Tower || !Controller || !PanelSlot)
	{
		return;
	}

	FVector2D UnitPosition;
	if (!UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(
		Controller, Tower->GetActorLocation(), UnitPosition, false))
	{
		return;
	}

	const FVector2D PanelSize = PanelRoot->GetDesiredSize();
	const FVector2D ViewSize = GetCachedGeometry().GetLocalSize();
	if (PanelSize.X <= 0.f || PanelSize.Y <= 0.f || ViewSize.X <= 0.f || ViewSize.Y <= 0.f)
	{
		return;
	}

	const FVector2D Position = ResolvePanelPosition(UnitPosition, PanelSize, ViewSize);
	if (LastPanelPosition.Equals(Position, 0.5f))
	{
		return;
	}

	LastPanelPosition = Position;
	// 统一改成左上锚点 + 左上对齐，Position 就是面板左上角在屏幕（UMG 本地坐标）里的位置
	PanelSlot->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
	PanelSlot->SetAlignment(FVector2D::ZeroVector);
	PanelSlot->SetPosition(Position);
}

FVector2D UTDWidgetTowerDetail::ResolvePanelPosition(const FVector2D& UnitPosition, const FVector2D& PanelSize, const FVector2D& ViewSize) const
{
	// 优先放在单位的右下角；放不下就依次试左下 / 右上 / 左上
	const FVector2D BottomRight(UnitPosition.X + PanelGap, UnitPosition.Y + PanelGap);
	const FVector2D BottomLeft(UnitPosition.X - PanelGap - PanelSize.X, UnitPosition.Y + PanelGap);
	const FVector2D TopRight(UnitPosition.X + PanelGap, UnitPosition.Y - PanelGap - PanelSize.Y);
	const FVector2D TopLeft(UnitPosition.X - PanelGap - PanelSize.X, UnitPosition.Y - PanelGap - PanelSize.Y);

	const FVector2D Candidates[] = { BottomRight, BottomLeft, TopRight, TopLeft };
	for (const FVector2D& Candidate : Candidates)
	{
		const bool bInside = Candidate.X >= 0.f && Candidate.Y >= 0.f
			&& Candidate.X + PanelSize.X <= ViewSize.X && Candidate.Y + PanelSize.Y <= ViewSize.Y;
		if (bInside)
		{
			return Candidate;
		}
	}

	// 四个角都塞不下（屏幕比面板还小）：退回右下角并夹进视口
	return FVector2D(
		FMath::Clamp(BottomRight.X, 0.f, FMath::Max(0.f, ViewSize.X - PanelSize.X)),
		FMath::Clamp(BottomRight.Y, 0.f, FMath::Max(0.f, ViewSize.Y - PanelSize.Y)));
}

/**********************************************************************/
/*                            Button Click                            */
/**********************************************************************/

void UTDWidgetTowerDetail::HandleUpgradeClicked()
{
	if (ATDTowerBase* Tower = GetSelectedTower())
	{
		Tower->RequestUpgrade();
	}
}

void UTDWidgetTowerDetail::HandleSellClicked()
{
	if (ATDTowerBase* Tower = GetSelectedTower())
	{
		Tower->RequestSell();
	}
}

/**********************************************************************/
/*                               Lookup                               */
/**********************************************************************/

ATDPlayerControllerBase* UTDWidgetTowerDetail::GetTDController() const
{
	return Cast<ATDPlayerControllerBase>(GetOwningPlayer());
}

ATDTowerBase* UTDWidgetTowerDetail::GetSelectedTower() const
{
	const ATDPlayerControllerBase* Controller = BoundController.IsValid() ? BoundController.Get() : GetTDController();
	return Controller ? Controller->GetSelectedTower() : nullptr;
}
