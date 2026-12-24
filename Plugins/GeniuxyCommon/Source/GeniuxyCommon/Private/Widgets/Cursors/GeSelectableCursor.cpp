#include "Widgets/Cursors/GeSelectableCursor.h"

#include "Rendering/DrawElementTypes.h"

FVector2D SGeSelectableCursor::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D(16.f, 20.f);
}

int32 SGeSelectableCursor::OnPaint(
	const FPaintArgs& Args,
	const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements,
	int32 LayerId,
	const FWidgetStyle& InWidgetStyle,
	bool bParentEnabled) const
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
