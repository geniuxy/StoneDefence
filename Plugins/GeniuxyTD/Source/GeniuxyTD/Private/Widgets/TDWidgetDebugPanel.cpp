#include "Widgets/TDWidgetDebugPanel.h"

#include "Abilities/GameplayAbility.h"
#include "Actors/Tower/TDTowerBase.h"
#include "Characters/Enemies/TDEnemyBase.h"
#include "CommonTextBlock.h"
#include "Components/Border.h"
#include "Components/ScrollBox.h"
#include "Data/GeDataTableSubsystem.h"
#include "Data/PA_AbilitySystemGenerics_TD_Enemy.h"
#include "Data/PA_AbilitySystemGenerics_TD_Tower.h"
#include "DeveloperSettings/TDGameSettings.h"
#include "Engine/DataTable.h"
#include "GeniuxyGASType.h"
#include "Types/GeAbilityDef.h"
#include "Types/TDCardDef.h"
#include "Types/TDEnemyDef.h"
#include "Types/TDTowerDef.h"
#include "Types/TDTowerUpgradeDef.h"
#include "Types/TDWaveDef.h"

namespace
{
	/** 表数据都从 GeDataTableSubsystem 的登记里取（含 Project Settings 里的属性表） */
	const UDataTable* GetTable(FName TableId)
	{
		UGeDataTableSubsystem* DataTables = UGeDataTableSubsystem::Get();
		if (!DataTables)
		{
			return nullptr;
		}

		DataTables->EnsureTablesLoaded();
		return DataTables->GetTable(TableId);
	}

	/** 行名排序后遍历：DataTable 底层是 TMap，不排序每次打开顺序都不一样 */
	template <typename RowType>
	int32 ForEachSortedRow(const UDataTable* Table, TFunctionRef<void(const RowType&)> Visitor)
	{
		if (!Table)
		{
			return 0;
		}

		TArray<FName> RowNames;
		Table->GetRowMap().GetKeys(RowNames);
		RowNames.Sort([](const FName& A, const FName& B) { return A.ToString() < B.ToString(); });

		int32 Count = 0;
		for (const FName& RowName : RowNames)
		{
			const RowType* Row = Table->FindRow<RowType>(RowName, TEXT("TD.DebugPanel"), false);
			if (Row)
			{
				Visitor(*Row);
				++Count;
			}
		}

		return Count;
	}

	/** 加一段表的行；一条都没加说明表没加载或没有行，写一行提示让人知道不是没配 */
	template <typename RowType, typename VisitorT>
	void AddTableSection(TArray<FString>& Lines, const UDataTable* Table, VisitorT&& Visitor)
	{
		const int32 Before = Lines.Num();
		ForEachSortedRow<RowType>(Table, [&Visitor](const RowType& Row) { Visitor(Row); });
		if (Lines.Num() == Before)
		{
			Lines.Add(TEXT("  （表没加载或没有行）"));
		}
	}

	FString ClassNameOf(const UClass* Class)
	{
		return Class ? Class->GetName() : TEXT("（空）");
	}

	FString TagListToString(const FGameplayTagContainer& Tags)
	{
		TArray<FString> Names;
		for (const FGameplayTag& Tag : Tags)
		{
			Names.Add(Tag.ToString());
		}

		return Names.IsEmpty() ? TEXT("（无）") : FString::Join(Names, TEXT(", "));
	}
}

/**********************************************************************/
/*                             Lifecycle                              */
/**********************************************************************/

void UTDWidgetDebugPanel::NativeConstruct()
{
	Super::NativeConstruct();

	// WBP 里怕挡世界点击全设成了 HitTestInvisible；面板打开要看内容，得让整块面板接住鼠标
	// （边框也设为可命中：滚轮在 12px 内边距上时也不漏到视口去缩放相机）
	if (PanelBorder)
	{
		PanelBorder->SetVisibility(ESlateVisibility::Visible);
	}
	if (PanelScroll)
	{
		PanelScroll->SetVisibility(ESlateVisibility::Visible);
	}

	// SetFocus 要求 bIsFocusable（NativeSupportsKeyboardFocus 直接读它）
	SetIsFocusable(true);

	RefreshSummary();
}

/**********************************************************************/
/*                               Focus                                */
/**********************************************************************/

void UTDWidgetDebugPanel::TakeFocus()
{
	SetFocus();
}

/**********************************************************************/
/*                               Input                                */
/**********************************************************************/

FReply UTDWidgetDebugPanel::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 点面板里任意处就抢回焦点（滚轮翻内容）；吃掉这次点击，别漏到世界里去
	TakeFocus();
	return FReply::Handled();
}

FReply UTDWidgetDebugPanel::NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 能滚的时候滚动框自己先消费了，冒泡到这里的都是滚到头 / 没得滚的情况：
	// 吃掉它，别让视口把滚轮当成相机缩放
	return FReply::Handled();
}

/**********************************************************************/
/*                              Summary                               */
/**********************************************************************/

void UTDWidgetDebugPanel::RefreshSummary()
{
	if (StatsText)
	{
		StatsText->SetText(FText::FromString(BuildSummaryText()));
	}
}

FString UTDWidgetDebugPanel::BuildSummaryText() const
{
	TArray<FString> Lines;

	const UTDGameSettings* Settings = GetDefault<UTDGameSettings>();
	Lines.Add(TEXT("===== TD 数值总表（F1 开关） ====="));
	Lines.Add(FString::Printf(
		TEXT("[全局] 起始金币 %d | 基地血 %d | 出售返还 %.0f%% | 被动收入 %.1fs +%d | 自动首波 %s / 首波 %.1fs / 波间 %.1fs | 提前开波 %.1f 金/秒 + 抢开 %d 金"),
		Settings->StartingGold, Settings->MaxBaseHealth, Settings->SellRefundRatio * 100.f,
		Settings->PassiveIncomeInterval, Settings->PassiveIncomeAmount,
		Settings->bAutoStartFirstWave ? TEXT("开") : TEXT("关"),
		Settings->FirstWaveDelay, Settings->BetweenWavesDelay, Settings->EarlyWaveGoldPerSecond,
		Settings->EarlyWaveInstantBonus));

	Lines.Add(TEXT(""));
	Lines.Add(TEXT("--- 塔 DT_Actor_Tower（外观 / 能力 / 打法）---"));
	AddTableSection<FTDTowerDef>(Lines, GetTable(FName(TDTowerDefs::TableId)), [&Lines](const FTDTowerDef& Row)
	{
		Lines.Add(FString::Printf(TEXT("  %s | %s | 类 %s | 索敌 %s / 扫描 %.2fs | 能力 %s | 开火 %s"),
			*Row.TowerTag.ToString(), *Row.DisplayName.ToString(), *ClassNameOf(Row.TowerClass),
			Row.TargetingStrategy == ETDTargetingStrategy::Nearest ? TEXT("最近") : TEXT("最前"),
			Row.TargetScanInterval, *TagListToString(Row.BasicAbilityTags), *TagListToString(Row.AttackAbilitiesEventTags)));
	});

	Lines.Add(TEXT(""));
	Lines.Add(TEXT("--- 塔属性 DT_TowerBaseStats ---"));
	AddTableSection<FBaseStats>(Lines, GetDefault<UPA_AbilitySystemGenerics_TD_Tower>()->GetBaseStatDataTable(),
		[&Lines](const FBaseStats& Row)
	{
		Lines.Add(FString::Printf(TEXT("  %s | 伤害 %.1f | 射程 %.0f | 间隔 %.2fs | 造价 %d"),
			*Row.ActorTag.ToString(), Row.BaseAttackDamage, Row.BaseAttackRange, Row.BaseAttackInterval,
			FMath::RoundToInt(Row.BaseGold)));
	});

	Lines.Add(TEXT(""));
	Lines.Add(TEXT("--- 升级 DT_TowerUpgrade ---"));
	AddTableSection<FTDTowerUpgradeDef>(Lines, GetTable(FName(TDTowerUpgradeDefs::TableId)), [&Lines](const FTDTowerUpgradeDef& Row)
	{
		Lines.Add(FString::Printf(TEXT("  %s → %s | %d 金"), *Row.FromTag.ToString(), *Row.ToTag.ToString(), Row.UpgradeCost));
	});

	Lines.Add(TEXT(""));
	Lines.Add(TEXT("--- 敌人 DT_Actor_Enemy（外观 / 到点行为）---"));
	AddTableSection<FTDEnemyDef>(Lines, GetTable(FName(TDEnemyDefs::TableId)), [&Lines](const FTDEnemyDef& Row)
	{
		Lines.Add(FString::Printf(TEXT("  %s | %s | 类 %s | 到点 %s"),
			*Row.EnemyTag.ToString(), *Row.DisplayName.ToString(), *ClassNameOf(Row.EnemyClass),
			Row.ArriveBehavior == ETDEnemyArriveBehavior::Explode ? TEXT("自爆") : TEXT("攻击基地")));
	});

	Lines.Add(TEXT(""));
	Lines.Add(TEXT("--- 敌人属性 DT_EnemyBaseStats ---"));
	AddTableSection<FBaseStats>(Lines, GetDefault<UPA_AbilitySystemGenerics_TD_Enemy>()->GetBaseStatDataTable(),
		[&Lines](const FBaseStats& Row)
	{
		Lines.Add(FString::Printf(TEXT("  %s | 血 %.0f | 速 %.0f | 攻击 %.1f | 间隔 %.2fs | 赏金 %d"),
			*Row.ActorTag.ToString(), Row.BaseMaxHealth, Row.BaseMoveSpeed, Row.BaseAttackDamage, Row.BaseAttackInterval,
			FMath::RoundToInt(Row.BaseGold)));
	});

	Lines.Add(TEXT(""));
	Lines.Add(TEXT("--- 波次 DT_Wave ---"));
	if (const UDataTable* WaveTable = GetTable(FName(TDWaveDefs::TableId)))
	{
		TArray<const FTDWaveDef*> Waves;
		for (const TPair<FName, uint8*>& RowPair : WaveTable->GetRowMap())
		{
			if (const FTDWaveDef* Wave = reinterpret_cast<const FTDWaveDef*>(RowPair.Value))
			{
				Waves.Add(Wave);
			}
		}

		Waves.Sort([](const FTDWaveDef& A, const FTDWaveDef& B) { return A.WaveIndex < B.WaveIndex; });
		if (Waves.IsEmpty())
		{
			Lines.Add(TEXT("  （表没加载或没有行）"));
		}

		for (const FTDWaveDef* Wave : Waves)
		{
			TArray<FString> Groups;
			for (const FTDSpawnGroup& Group : Wave->SpawnGroups)
			{
				Groups.Add(FString::Printf(TEXT("%d×%s 间隔%.2fs 前%.1fs"),
					Group.Count, *Group.EnemyTag.ToString(), Group.SpawnInterval, Group.DelayBeforeGroup));
			}

			Lines.Add(FString::Printf(TEXT("  第 %d 波 | %s"), Wave->WaveIndex,
				Groups.IsEmpty() ? TEXT("（空）") : *FString::Join(Groups, TEXT(" + "))));
		}
	}
	else
	{
		Lines.Add(TEXT("  （表没加载或没有行）"));
	}

	Lines.Add(TEXT(""));
	Lines.Add(TEXT("--- 卡牌 DT_Card ---"));
	AddTableSection<FTDCardDef>(Lines, GetTable(FName(TDCardDefs::TableId)), [&Lines](const FTDCardDef& Row)
	{
		Lines.Add(FString::Printf(TEXT("  %s | 塔 %s | 冷却 %.1fs | %s"),
			*Row.CardTag.ToString(), *Row.TowerTag.ToString(), Row.CooldownSeconds, *Row.DisplayName.ToString()));
	});

	Lines.Add(TEXT(""));
	Lines.Add(TEXT("--- 能力 DT_AbilityDefs ---"));
	AddTableSection<FGeAbilityDef>(Lines, GetTable(FName(GeAbilityDefs::TableId)), [&Lines](const FGeAbilityDef& Row)
	{
		Lines.Add(FString::Printf(TEXT("  %s | 类 %s | 事件 %s | 冷却 %.2fs | 消耗 %.2f"),
			*Row.AbilityTag.ToString(), *ClassNameOf(Row.AbilityClass), *Row.TriggerEventTag.ToString(),
			Row.CooldownTime.Value, Row.CostValue.Value));
	});

	return FString::Join(Lines, TEXT("\n"));
}
