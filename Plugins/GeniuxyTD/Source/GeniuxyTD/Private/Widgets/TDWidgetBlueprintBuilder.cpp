#include "Widgets/TDWidgetBlueprintBuilder.h"

#if WITH_EDITOR
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "CommonTextBlock.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "WidgetBlueprint.h"

namespace
{
	const FName TowerNameWidgetName(TEXT("TowerNameText"));
	const FName LevelWidgetName(TEXT("LevelText"));
	const FName StatsWidgetName(TEXT("StatsText"));
	const FName UpgradeButtonWidgetName(TEXT("UpgradeButton"));
	const FName SellButtonWidgetName(TEXT("SellButton"));
	const FName ButtonTextWidgetName(TEXT("CommonButtonTextBlock"));

	/** 文本块统一给个能看清的默认字体和白色，美术要改进 WBP 里改 */
	UCommonTextBlock* AddTextBlock(UWidgetTree* Tree, UPanelWidget* Parent, FName WidgetName, int32 FontSize)
	{
		UCommonTextBlock* Text = Tree->ConstructWidget<UCommonTextBlock>(UCommonTextBlock::StaticClass(), WidgetName);
		if (!Text)
		{
			return nullptr;
		}

		FSlateFontInfo Font = Text->GetFont();
		Font.Size = FontSize;
		Text->SetFont(Font);
		Text->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		Text->SetText(FText::GetEmpty());

		if (Parent)
		{
			UVerticalBoxSlot* TextSlot = Cast<UVerticalBoxSlot>(Parent->AddChild(Text));
			if (TextSlot)
			{
				TextSlot->SetPadding(FMargin(0.f, 2.f));
			}
		}

		return Text;
	}
}

bool UTDWidgetBlueprintBuilder::BuildTowerActionButtonTree(UWidgetBlueprint* WidgetBlueprint)
{
	if (!WidgetBlueprint || !WidgetBlueprint->WidgetTree)
	{
		return false;
	}

	WidgetBlueprint->Modify();
	UWidgetTree* Tree = WidgetBlueprint->WidgetTree;
	Tree->Modify();

	// 根节点就是按钮文字的文本块：UGeCommonButtonBase::SetButtonText 找的是 CommonButtonTextBlock
	UCommonTextBlock* TextBlock = AddTextBlock(Tree, nullptr, ButtonTextWidgetName, 18);
	if (!TextBlock)
	{
		return false;
	}

	TextBlock->SetText(FText::FromString(TEXT("按钮")));
	TextBlock->SetJustification(ETextJustify::Center);
	Tree->RootWidget = TextBlock;

	WidgetBlueprint->MarkPackageDirty();
	return true;
}

bool UTDWidgetBlueprintBuilder::BuildTowerDetailTree(UWidgetBlueprint* WidgetBlueprint, TSubclassOf<UUserWidget> ButtonWidgetClass)
{
	if (!WidgetBlueprint || !WidgetBlueprint->WidgetTree)
	{
		return false;
	}

	WidgetBlueprint->Modify();
	UWidgetTree* Tree = WidgetBlueprint->WidgetTree;
	Tree->Modify();

	UCanvasPanel* RootCanvas = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	if (!RootCanvas)
	{
		return false;
	}
	Tree->RootWidget = RootCanvas;

	// 面板放右上角：给左下角 HUD 数值和底部卡牌栏让位
	UBorder* PanelBorder = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TowerPanelRoot"));
	if (!PanelBorder)
	{
		return false;
	}
	PanelBorder->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.85f));
	PanelBorder->SetPadding(FMargin(12.f));

	UCanvasPanelSlot* PanelSlot = RootCanvas->AddChildToCanvas(PanelBorder);
	if (PanelSlot)
	{
		PanelSlot->SetAnchors(FAnchors(1.f, 0.f, 1.f, 0.f));
		PanelSlot->SetAlignment(FVector2D(1.f, 0.f));
		PanelSlot->SetPosition(FVector2D(-24.f, 96.f));
		PanelSlot->SetAutoSize(true);
	}

	UVerticalBox* PanelBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("TowerPanelBox"));
	if (!PanelBox)
	{
		return false;
	}
	PanelBorder->SetContent(PanelBox);

	AddTextBlock(Tree, PanelBox, TowerNameWidgetName, 22);
	AddTextBlock(Tree, PanelBox, LevelWidgetName, 16);
	AddTextBlock(Tree, PanelBox, StatsWidgetName, 16);

	// 按钮必须是 WBP 子类：原生 UCommonButtonBase 自己没树就不会建内部按钮
	if (ButtonWidgetClass)
	{
		auto AddButton = [Tree, PanelBox, &ButtonWidgetClass](FName WidgetName)
		{
			UUserWidget* Button = Tree->ConstructWidget<UUserWidget>(ButtonWidgetClass, WidgetName);
			if (!Button)
			{
				return;
			}

			if (UVerticalBoxSlot* ButtonSlot = Cast<UVerticalBoxSlot>(PanelBox->AddChild(Button)))
			{
				ButtonSlot->SetPadding(FMargin(0.f, 4.f));
			}
		};

		AddButton(UpgradeButtonWidgetName);
		AddButton(SellButtonWidgetName);
	}

	WidgetBlueprint->MarkPackageDirty();
	return true;
}
#endif
