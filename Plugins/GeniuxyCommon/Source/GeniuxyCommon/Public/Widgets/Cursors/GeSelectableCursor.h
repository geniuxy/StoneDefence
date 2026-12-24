#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

/**
 * 鼠标悬停在可选中的对象上时的提示光标：淡绿色箭头，热点和系统光标一样在左上角。
 * 用法：UGameViewportClient::SetSoftwareCursorWidget(EMouseCursor::Default, SNew(SGeSelectableCursor))；
 * 不用时 SetSoftwareCursorWidget(Default, 空 TSharedPtr<SWidget>) 恢复系统默认。
 */
class GENIUXYCOMMON_API SGeSelectableCursor : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SGeSelectableCursor) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs) {}

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;
	virtual int32 OnPaint(
		const FPaintArgs& Args,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override;
};
