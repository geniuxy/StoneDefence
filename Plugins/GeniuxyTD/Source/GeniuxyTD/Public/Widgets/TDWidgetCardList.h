#pragma once

#include "CoreMinimal.h"
#include "CommonListView.h"
#include "TDWidgetCardList.generated.h"

class UUserWidget;

/**
 * 卡牌栏列表：构造函数里把 EntryWidgetClass 定成 UTDWidgetCardEntry、横向排、不选中。
 * ListView 的 EntryWidgetClass 必须是蓝图类：在 WBP 里放这个列表，把 EntryWidgetClass 指到
 * UTDWidgetCardEntry 的 WBP 子类（纯 C++ 类在编辑器下会被换成一句报错文字）。
 * 类上的 EntryClass 元数据只给设计师 Details 的条目类选择器做过滤（列出 UTDWidgetCardEntry 及其子类）。
 */
UCLASS(meta = (EntryClass = "/Script/GeniuxyTD.TDWidgetCardEntry"))
class GENIUXYTD_API UTDWidgetCardList : public UCommonListView
{
	GENERATED_BODY()

public:
	UTDWidgetCardList(const FObjectInitializer& ObjectInitializer);

	/** EntryWidgetClass 在基类里是 protected 没有 setter，这里补一个给编辑器工具 / C++ 用 */
	void SetEntryWidgetClass(TSubclassOf<UUserWidget> InEntryWidgetClass) { EntryWidgetClass = InEntryWidgetClass; }
};
