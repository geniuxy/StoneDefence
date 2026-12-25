#include "Widgets/TDWidgetDamageNumber.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Text/STextBlock.h"

TSharedRef<SWidget> UTDWidgetDamageNumber::RebuildWidget()
{
	// 不建 WBP / WidgetTree：直接返回一个 Slate 文本块，样式用引擎默认字体
	TextBlock = SNew(STextBlock)
		.Font(FCoreStyle::GetDefaultFontStyle("Bold", 22))
		.ColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.85f, 0.25f, 1.f)))
		.Text(FText::GetEmpty())
		.Justification(ETextJustify::Center)
		.Visibility(EVisibility::HitTestInvisible);

	return TextBlock.ToSharedRef();
}

void UTDWidgetDamageNumber::Show(AActor* WorldContext, const FVector& WorldLocation, float Damage)
{
	UWorld* World = IsValid(WorldContext) ? WorldContext->GetWorld() : nullptr;
	if (!World || World->GetNetMode() == NM_DedicatedServer || Damage < 0.5f)
	{
		return;
	}

	APlayerController* PC = World->GetFirstPlayerController();
	if (!PC || !PC->IsLocalController())
	{
		return;
	}

	UTDWidgetDamageNumber* Number = CreateWidget<UTDWidgetDamageNumber>(PC, UTDWidgetDamageNumber::StaticClass());
	if (!Number)
	{
		return;
	}

	// 先挂视口（这时 RebuildWidget 才跑、TextBlock 才建出来），再填文字和位置
	Number->AddToViewport(50);
	Number->SetVisibility(ESlateVisibility::HitTestInvisible);
	Number->InitDamage(WorldLocation, Damage);
}

void UTDWidgetDamageNumber::InitDamage(const FVector& InWorldLocation, float InDamage)
{
	WorldLocation = InWorldLocation;
	HorizontalJitter = FMath::FRandRange(-18.f, 18.f);

	if (TextBlock)
	{
		const int32 Amount = FMath::Max(1, FMath::RoundToInt(InDamage));
		TextBlock->SetText(FText::FromString(FString::Printf(TEXT("-%d"), Amount)));
	}

	SetAlignmentInViewport(FVector2D(0.5f, 0.5f));
	UpdateScreenPosition();
}

void UTDWidgetDamageNumber::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	Elapsed += InDeltaTime;
	if (Elapsed >= LifeSeconds)
	{
		RemoveFromParent();
		return;
	}

	// 后半程淡出：先清楚可见一阵，再快速消失
	const float Alpha = Elapsed / LifeSeconds;
	SetRenderOpacity(FMath::Clamp(1.f - Alpha * Alpha, 0.f, 1.f));
	UpdateScreenPosition();
}

void UTDWidgetDamageNumber::UpdateScreenPosition()
{
	APlayerController* PC = GetOwningPlayer();
	if (!PC)
	{
		return;
	}

	const float Alpha = FMath::Clamp(Elapsed / LifeSeconds, 0.f, 1.f);
	const FVector CurrentWorld = WorldLocation + FVector(0.f, 0.f, RiseHeight * Alpha);
	FVector2D ScreenPos;
	if (PC->ProjectWorldLocationToScreen(CurrentWorld, ScreenPos, false))
	{
		ScreenPos.X += HorizontalJitter;
		SetPositionInViewport(ScreenPos, false);
	}
}
