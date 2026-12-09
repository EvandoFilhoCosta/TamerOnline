// Copyright TamerOnline. All Rights Reserved.

#include "Vitals/PTVitalBarWidget.h"
#include "Attributes/PTManaSet.h"
#include "Attributes/PTVitalSet.h"
#include "Status/PTStatusChips.h"
#include "PTUI.h"
#include "AbilitySystemComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "TimerManager.h"

void UPTVitalBarWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!HealthBar && !ManaBar)
	{
		BuildPlaceholderLayout();
	}
	BuildStatusChips();
	Refresh();
}

void UPTVitalBarWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(StatusTimer, this, &ThisClass::Refresh, 0.2f, true, 0.f);
	}
}

void UPTVitalBarWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StatusTimer);
	}
	Unbind();
	Super::NativeDestruct();
}

void UPTVitalBarWidget::BuildPlaceholderLayout()
{
	// A native widget gets an empty tree in Initialize(); fill it before it is first built into Slate.
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	// Name on top (centered, small, outlined), then the bars at a fixed size.
	UVerticalBox* Root = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;

	NameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NameText"));
	FSlateFontInfo Font = NameText->GetFont();
	Font.Size = NameFontSize;
	Font.OutlineSettings.OutlineSize = 1;
	NameText->SetFont(Font);
	NameText->SetJustification(ETextJustify::Center);
	NameText->SetVisibility(ESlateVisibility::Collapsed); // until a name arrives
	if (UVerticalBoxSlot* NameSlot = Root->AddChildToVerticalBox(NameText))
	{
		NameSlot->SetHorizontalAlignment(HAlign_Center);
	}

	USizeBox* BarsSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("BarsSize"));
	BarsSize->SetWidthOverride(PlaceholderSize.X);
	BarsSize->SetHeightOverride(PlaceholderSize.Y);
	if (UVerticalBoxSlot* BarsSlot = Root->AddChildToVerticalBox(BarsSize))
	{
		BarsSlot->SetHorizontalAlignment(HAlign_Center);
	}

	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Bars"));
	BarsSize->AddChild(Box);

	auto AddBar = [this, Box](const TCHAR* Name, const FLinearColor& Color, float FillWeight)
	{
		UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), Name);
		Bar->SetFillColorAndOpacity(Color);
		Bar->SetPercent(1.f);
		if (UVerticalBoxSlot* BarSlot = Box->AddChildToVerticalBox(Bar))
		{
			FSlateChildSize Size(ESlateSizeRule::Fill);
			Size.Value = FillWeight;
			BarSlot->SetSize(Size);
		}
		return Bar;
	};
	HealthBar = AddBar(TEXT("HealthBar"), HealthColor, 2.f);
	ManaBar = AddBar(TEXT("ManaBar"), ManaColor, 1.f);

	StatusRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("StatusRow"));
	if (UVerticalBoxSlot* StatusRowSlot = Root->AddChildToVerticalBox(StatusRow))
	{
		StatusRowSlot->SetHorizontalAlignment(HAlign_Center);
		StatusRowSlot->SetPadding(FMargin(0.f, 2.f, 0.f, 0.f));
	}
}

void UPTVitalBarWidget::BuildStatusChips()
{
	if (!StatusRow || !StatusPills.IsEmpty())
	{
		return;
	}
	for (const FPTStatusChip& Chip : PTStatusChips::Definitions())
	{
		UBorder* Pill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Pill->SetBrush(PTUIStyle::Round(Chip.Color.CopyWithNewOpacity(0.92f), 5.f, PTUIStyle::Ink(0.9f), 1.f));
		Pill->SetPadding(FMargin(3.f, 0.f));
		Pill->SetVisibility(ESlateVisibility::Collapsed);
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetColorAndOpacity(FSlateColor(PTUIStyle::Ink()));
		PTUIStyle::SetFont(Label, EPTFont::Mono, 7, TEXT("Bold"));
		Pill->SetContent(Label);
		if (UHorizontalBoxSlot* PillPanelSlot = StatusRow->AddChildToHorizontalBox(Pill))
		{
			PillPanelSlot->SetPadding(FMargin(1.f, 0.f));
		}
		StatusPills.Add(Pill);
		StatusTexts.Add(Label);
	}
}

void UPTVitalBarWidget::SetDisplayName(const FText& Name)
{
	if (NameText)
	{
		NameText->SetText(Name);
		bHasName = !Name.IsEmpty();
		NameText->SetVisibility(bHasName && bNameVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
}

void UPTVitalBarWidget::SetNameVisible(bool bVisible)
{
	bNameVisible = bVisible;
	if (NameText)
	{
		// Hidden, not Collapsed: the bar keeps its place when the name comes and goes.
		NameText->SetVisibility(bHasName && bNameVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
}

void UPTVitalBarWidget::SetAbilitySystem(UAbilitySystemComponent* InAbilitySystem)
{
	if (AbilitySystem.Get() == InAbilitySystem)
	{
		return;
	}
	Unbind();
	AbilitySystem = InAbilitySystem;
	Bind();
	Refresh();
}

void UPTVitalBarWidget::Bind()
{
	UAbilitySystemComponent* ASC = AbilitySystem.Get();
	if (!ASC)
	{
		return;
	}
	TArray<FGameplayAttribute> Attributes = { UPTVitalSet::GetHealthAttribute(), UPTVitalSet::GetMaxHealthAttribute() };
	// Only creatures have MP (ADR-011); a trainer's bar is health only.
	if (ASC->HasAttributeSetForAttribute(UPTManaSet::GetManaAttribute()))
	{
		Attributes.Append({ UPTManaSet::GetManaAttribute(), UPTManaSet::GetMaxManaAttribute() });
	}
	for (const FGameplayAttribute& Attribute : Attributes)
	{
		Bindings.Emplace(Attribute, ASC->GetGameplayAttributeValueChangeDelegate(Attribute).AddUObject(this, &ThisClass::OnVitalChanged));
	}
}

void UPTVitalBarWidget::Unbind()
{
	if (UAbilitySystemComponent* ASC = AbilitySystem.Get())
	{
		for (const TPair<FGameplayAttribute, FDelegateHandle>& Binding : Bindings)
		{
			ASC->GetGameplayAttributeValueChangeDelegate(Binding.Key).Remove(Binding.Value);
		}
	}
	Bindings.Reset();
}

void UPTVitalBarWidget::OnVitalChanged(const FOnAttributeChangeData& /*Data*/)
{
	Refresh();
}

void UPTVitalBarWidget::Refresh()
{
	const UAbilitySystemComponent* ASC = AbilitySystem.Get();
	auto Ratio = [ASC](const FGameplayAttribute& Current, const FGameplayAttribute& Max)
	{
		const float MaxValue = ASC ? ASC->GetNumericAttribute(Max) : 0.f;
		return MaxValue > 0.f ? FMath::Clamp(ASC->GetNumericAttribute(Current) / MaxValue, 0.f, 1.f) : 0.f;
	};
	if (HealthBar)
	{
		HealthBar->SetPercent(Ratio(UPTVitalSet::GetHealthAttribute(), UPTVitalSet::GetMaxHealthAttribute()));
	}
	if (ManaBar)
	{
		// Shown only for a body with MP that reaches this machine: MP replicates to the owner only (a partner's trainer).
		const bool bHasMana = ASC && ASC->HasAttributeSetForAttribute(UPTManaSet::GetManaAttribute())
			&& ASC->GetNumericAttribute(UPTManaSet::GetMaxManaAttribute()) > 0.f;
		ManaBar->SetVisibility(bHasMana ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bHasMana)
		{
			ManaBar->SetPercent(Ratio(UPTManaSet::GetManaAttribute(), UPTManaSet::GetMaxManaAttribute()));
		}
	}
	const TArray<FPTStatusChip> Chips = ASC ? PTStatusChips::List(*ASC) : TArray<FPTStatusChip>();
	const TArray<FPTStatusChip> Definitions = PTStatusChips::Definitions();
	for (int32 Index = 0; Index < StatusPills.Num() && StatusTexts.IsValidIndex(Index) && Definitions.IsValidIndex(Index); ++Index)
	{
		const FPTStatusChip* Chip = Chips.FindByPredicate([&Definitions, Index](const FPTStatusChip& Candidate)
		{
			return Candidate.Tag == Definitions[Index].Tag;
		});
		StatusPills[Index]->SetVisibility(Chip ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (Chip)
		{
			StatusTexts[Index]->SetText(PTStatusChips::ChipText(*Chip));
		}
	}
	if (StatusRow)
	{
		StatusRow->SetVisibility(Chips.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	// Nothing to show until the body has an ability system with values.
	SetVisibility(ASC ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}
