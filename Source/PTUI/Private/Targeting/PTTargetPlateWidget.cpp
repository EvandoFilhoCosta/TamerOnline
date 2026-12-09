// Copyright TamerOnline. All Rights Reserved.

#include "Targeting/PTTargetPlateWidget.h"
#include "AbilitySystemComponent.h"
#include "Attributes/PTVitalSet.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Characters/PTCreatureCharacter.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetComponent.h"
#include "Framework/PTPlayerController.h"
#include "PTUI.h"
#include "Targeting/PTTargetSelectionComponent.h"
#include "TimerManager.h"

FText UPTTargetPlateWidget::FormatName(const FText& Name)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Name"), Name);
	return FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Target.Plate")), Args);
}

APTCreatureCharacter* UPTTargetPlateWidget::PickCreature(AActor* Selected)
{
	return IsValid(Selected) ? Cast<APTCreatureCharacter>(Selected) : nullptr;
}

void UPTTargetPlateWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>();
	WidgetTree->RootWidget = Root;
	Plate = WidgetTree->ConstructWidget<UVerticalBox>();
	UOverlaySlot* PlateSlot = Root->AddChildToOverlay(Plate);
	PlateSlot->SetHorizontalAlignment(HAlign_Left);
	PlateSlot->SetVerticalAlignment(VAlign_Top);
	NameText = WidgetTree->ConstructWidget<UTextBlock>();
	PTUIStyle::SetFont(NameText, EPTFont::Text, PTUIStyle::TargetPlateFont, TEXT("Bold"));
	NameText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	NameText->SetJustification(ETextJustify::Center);
	NameText->SetShadowColorAndOpacity(FLinearColor::Black);
	NameText->SetShadowOffset(FVector2D(0.f, PTUIStyle::WorldLabelShadow));
	Plate->AddChildToVerticalBox(NameText)->SetHorizontalAlignment(HAlign_Center);
	USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>();
	BarSize->SetWidthOverride(PTUIStyle::TargetBarWidth);
	BarSize->SetHeightOverride(PTUIStyle::TargetBarHeight);
	UVerticalBoxSlot* BarSlot = Plate->AddChildToVerticalBox(BarSize);
	BarSlot->SetHorizontalAlignment(HAlign_Center);
	BarSlot->SetPadding(FMargin(0.f, PTUIStyle::TargetPlateGap, 0.f, 0.f));
	HealthBar = WidgetTree->ConstructWidget<UProgressBar>();
	FProgressBarStyle Style;
	Style.SetBackgroundImage(PTUIStyle::Round(FLinearColor(0.f, 0.f, 0.f, 0.5f), PTUIStyle::TargetBarRadius));
	Style.SetFillImage(PTUIStyle::Round(FLinearColor::White, PTUIStyle::TargetBarRadius));
	HealthBar->SetWidgetStyle(Style);
	HealthBar->SetFillColorAndOpacity(PTUIStyle::Danger());
	HealthBar->SetBorderPadding(FVector2D::ZeroVector);
	BarSize->AddChild(HealthBar);
	Plate->SetVisibility(ESlateVisibility::Collapsed);
}

void UPTTargetPlateWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	if (APTPlayerController* PC = Cast<APTPlayerController>(GetOwningPlayer()); PC && PC->IsLocalController() && PC->GetTargetSelection())
	{
		SelectionHandle = PC->GetTargetSelection()->OnSelectedChanged.AddUObject(this, &ThisClass::Select);
		Select(PC->GetTargetSelection()->GetSelected());
	}
}

void UPTTargetPlateWidget::NativeDestruct()
{
	if (APTPlayerController* PC = Cast<APTPlayerController>(GetOwningPlayer()); PC && PC->GetTargetSelection())
	{
		PC->GetTargetSelection()->OnSelectedChanged.Remove(SelectionHandle);
	}
	ReleaseTarget();
	Super::NativeDestruct();
}

void UPTTargetPlateWidget::ReleaseTarget()
{
	if (UAbilitySystemComponent* ASC = BoundAbilitySystem.Get())
	{
		ASC->GetGameplayAttributeValueChangeDelegate(UPTVitalSet::GetHealthAttribute()).Remove(HealthHandle);
		ASC->GetGameplayAttributeValueChangeDelegate(UPTVitalSet::GetMaxHealthAttribute()).Remove(MaxHealthHandle);
	}
	BoundAbilitySystem.Reset();
	if (UUserWidget* Previous = ReplacedVitalWidget.Get())
	{
		Previous->SetRenderOpacity(VitalWidgetOpacity);
	}
	ReplacedVitalWidget.Reset();
	Target.Reset();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PlaceTimer);
	}
	Plate->SetVisibility(ESlateVisibility::Collapsed);
}

void UPTTargetPlateWidget::Select(AActor* Selected)
{
	ReleaseTarget();
	Target = PickCreature(Selected);
	if (Target.IsValid())
	{
		Place();
		GetWorld()->GetTimerManager().SetTimer(PlaceTimer, this, &ThisClass::Place, PTUIStyle::WorldHudInterval, true);
	}
}

void UPTTargetPlateWidget::RefreshHealth()
{
	const UAbilitySystemComponent* ASC = BoundAbilitySystem.Get();
	const float Max = ASC ? ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()) : 0.f;
	HealthBar->SetPercent(Max > 0.f ? FMath::Clamp(ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) / Max, 0.f, 1.f) : 0.f);
}

void UPTTargetPlateWidget::Place()
{
	APTCreatureCharacter* Creature = Target.Get();
	if (!Creature)
	{
		ReleaseTarget();
		return;
	}
	// Hide the Slate view itself: late ASC/death replication can re-show the component after selection.
	// Opacity is independent of the vital widget's own visibility refresh, and is restored exactly on release.
	UUserWidget* WorldView = Creature->GetVitalBar() ? Creature->GetVitalBar()->GetUserWidgetObject() : nullptr;
	if (WorldView && ReplacedVitalWidget.Get() != WorldView)
	{
		if (UUserWidget* Previous = ReplacedVitalWidget.Get())
		{
			Previous->SetRenderOpacity(VitalWidgetOpacity);
		}
		ReplacedVitalWidget = WorldView;
		VitalWidgetOpacity = WorldView->GetRenderOpacity();
		WorldView->SetRenderOpacity(0.f);
	}
	// The visual/name and the ASC can arrive after selection replication. Bind once they arrive.
	if (UAbilitySystemComponent* ASC = Creature->GetAbilitySystemComponent(); ASC && BoundAbilitySystem.Get() != ASC)
	{
		if (UAbilitySystemComponent* Previous = BoundAbilitySystem.Get())
		{
			Previous->GetGameplayAttributeValueChangeDelegate(UPTVitalSet::GetHealthAttribute()).Remove(HealthHandle);
			Previous->GetGameplayAttributeValueChangeDelegate(UPTVitalSet::GetMaxHealthAttribute()).Remove(MaxHealthHandle);
		}
		BoundAbilitySystem = ASC;
		HealthHandle = ASC->GetGameplayAttributeValueChangeDelegate(UPTVitalSet::GetHealthAttribute()).AddWeakLambda(this,
			[this](const FOnAttributeChangeData&) { RefreshHealth(); });
		MaxHealthHandle = ASC->GetGameplayAttributeValueChangeDelegate(UPTVitalSet::GetMaxHealthAttribute()).AddWeakLambda(this,
			[this](const FOnAttributeChangeData&) { RefreshHealth(); });
		RefreshHealth();
	}
	NameText->SetText(FormatName(Creature->GetDisplayName()));
	ForceLayoutPrepass();
	const FVector Anchor = Creature->GetVitalBar() ? Creature->GetVitalBar()->GetComponentLocation() : Creature->GetActorLocation();
	FVector2D Point;
	const bool bProjected = UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetOwningPlayer(), Anchor, Point, false);
	Plate->SetVisibility(bProjected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (bProjected)
	{
		const FVector2D Size = Plate->GetDesiredSize();
		const float Scale = FMath::Max(UWidgetLayoutLibrary::GetViewportScale(this), UE_KINDA_SMALL_NUMBER);
		const FVector2D Screen = UWidgetLayoutLibrary::GetViewportSize(this) / Scale;
		Plate->SetRenderTranslation(FVector2D(FMath::Clamp(Point.X - Size.X * 0.5, 0.0, FMath::Max(0.0, Screen.X - Size.X)),
			FMath::Clamp(Point.Y - Size.Y, 0.0, FMath::Max(0.0, Screen.Y - Size.Y))));
	}
}
