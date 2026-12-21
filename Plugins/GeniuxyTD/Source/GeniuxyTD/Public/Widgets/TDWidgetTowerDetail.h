#pragma once

#include "CoreMinimal.h"
#include "Widgets/TDCommonUserWidgetBase.h"
#include "TDWidgetTowerDetail.generated.h"

class ATDPlayerControllerBase;
class ATDPlayerStateBase;
class ATDTowerBase;
class UCommonTextBlock;
class UGeCommonButtonImage;
class UWidget;

/**
 * 塔详情面板：选中一座塔时显示名字 / 等级 / 当前数值，以及升级·出售两个按钮。
 * 布局在 WBP 子类里（`BP_Widget_TowerDetail`），这里只认 BindWidget 绑上来的同名控件并刷新数值。
 * 数值全绑委托（选中变化 / 金币 / 塔自身变化），不轮询；没选中任何塔时整块收起。
 */
UCLASS()
class GENIUXYTD_API UTDWidgetTowerDetail : public UTDCommonUserWidgetBase
{
	GENERATED_BODY()

	/**********************************************************************/
	/*                             Lifecycle                              */
	/**********************************************************************/
public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/**********************************************************************/
	/*                            Data Binding                            */
	/**********************************************************************/
private:
	/** 选中变化（控制器广播）：换绑被选中的塔，没选中就收起面板 */
	void HandleSelectionChanged();

	/** 共享数据源的控制器换了：挂 / 摘选中变化委托 */
	virtual void OnControllerSourceChanged(ATDPlayerControllerBase* OldController, ATDPlayerControllerBase* NewController) override;

	/** 共享数据源的 PlayerState 换了：挂 / 摘金币委托并刷新按钮 */
	virtual void OnPlayerStateSourceChanged(ATDPlayerStateBase* OldState, ATDPlayerStateBase* NewState) override;

	/** 金币变化：只影响升级按钮能不能点 */
	void HandleGoldChanged(int32 NewGold);

	/** 被选中的塔等级 / 数值变了（升级成功 / 客户端收到复制） */
	void HandleTowerChanged();

	/** 解绑被选中塔；控制器 / PlayerState 的委托由基类解绑 */
	void UnbindTower();

	void BindSelectedTower(ATDTowerBase* NewTower);

	/**********************************************************************/
	/*                              Refresh                               */
	/**********************************************************************/
private:
	/** 全量刷新：名字 / 等级 / 数值 / 两个按钮；没选中就把自己收起来 */
	void RefreshPanel();

	/** 升级·出售按钮的文字与可点状态（金币变化只刷这一块） */
	void RefreshButtons();

	/**********************************************************************/
	/*                               Layout                               */
	/**********************************************************************/
private:
	/** 把面板摆到选中单位的右下角（放不下依次左下 / 右上 / 左上）；位置 / 大小没变就不写 slot */
	void UpdatePanelPosition();

	/** 四个角里挑第一个能整个放进视口的，都放不下就夹到屏幕里 */
	FVector2D ResolvePanelPosition(const FVector2D& UnitPosition, const FVector2D& PanelSize, const FVector2D& ViewSize) const;

	/**********************************************************************/
	/*                            Button Click                            */
	/**********************************************************************/
private:
	void HandleUpgradeClicked();

	void HandleSellClicked();

	/**********************************************************************/
	/*                               Lookup                               */
	/**********************************************************************/
private:
	ATDTowerBase* GetSelectedTower() const;

	/**********************************************************************/
	/*                           Bound Widgets                            */
	/**********************************************************************/
private:
	/** WBP 里的同名控件，必须有（缺了 WBP 编译直接报错） */
	UPROPERTY(meta = (BindWidget))
	UCommonTextBlock* TowerNameText;

	UPROPERTY(meta = (BindWidget))
	UCommonTextBlock* LevelText;

	UPROPERTY(meta = (BindWidget))
	UCommonTextBlock* StatsText;

	UPROPERTY(meta = (BindWidget))
	UGeCommonButtonImage* UpgradeButton;

	UPROPERTY(meta = (BindWidget))
	UGeCommonButtonImage* SellButton;

	/** WBP 里那块面板根（CanvasPanel 下的 Border）：运行时按名字取，自己算位置 */
	UPROPERTY(Transient)
	TObjectPtr<UWidget> PanelRoot;

	/**********************************************************************/
	/*                           Bound Sources                            */
	/**********************************************************************/
private:
	TWeakObjectPtr<ATDTowerBase> BoundTower;

	/** 上一次写进 CanvasSlot 的位置：没变就不反复 SetPosition（那会标脏布局） */
	FVector2D LastPanelPosition = FVector2D(-100000.f, -100000.f);
};
