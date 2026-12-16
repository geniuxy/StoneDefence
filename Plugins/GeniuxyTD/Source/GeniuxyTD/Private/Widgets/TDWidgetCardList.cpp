#include "Widgets/TDWidgetCardList.h"

#include "Widgets/TDWidgetCardEntry.h"

UTDWidgetCardList::UTDWidgetCardList(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
#if WITH_EDITOR
	// ListView 的编辑器校验要求 EntryWidgetClass 是蓝图类（ClassGeneratedBy 是 UBlueprint），
	// 纯 C++ 条目会被换成一句报错文字；骗一下 bCooked 让原型能在编辑器里跑，WBP 条目接上后可删
	UTDWidgetCardEntry::StaticClass()->bCooked = true;
#endif

	EntryWidgetClass = UTDWidgetCardEntry::StaticClass();
	Orientation = Orient_Horizontal;
	// 卡牌是点一次用一次的动作按钮，不要选中态（默认 Single 会残留选中高亮）
	SelectionMode = ESelectionMode::None;
	SetScrollbarVisibility(ESlateVisibility::Collapsed);
}
