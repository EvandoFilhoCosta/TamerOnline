// Copyright TamerOnline. All Rights Reserved.

#include "Party/PTPartyBarWidget.h"
#include "Input/PTInputConfig.h"
#include "Components/Image.h"
#include "Creatures/PTCreatureArt.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Combat/PTCombatSettings.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Creatures/PTCreatureStats.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureInstance.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTSpeciesData.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/StreamableManager.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTItemTypes.h"
#include "TimerManager.h"

FText UPTPartyBarWidget::FormatState(bool bOut, float CurrentHP)
{
	if (bOut)
	{
		return FText::FromStringTable(PTUIStringTables::UI, TEXT("PartyBar.Out"));
	}
	if (CurrentHP <= 0.f)
	{
		return FText::FromStringTable(PTUIStringTables::UI, TEXT("PartyBar.Fainted"));
	}
	return FText::GetEmpty(); // a healthy creature in the ball has no tag (screen 2.1): its bar says how it is
}

FString UPTPartyBarWidget::HintKey(bool bGamepad, bool bTouch)
{
	return bTouch ? TEXT("PartyBar.Hint.Touch") : bGamepad ? TEXT("PartyBar.Hint.Pad") : TEXT("PartyBar.Hint.Keys");
}

FText UPTPartyBarWidget::FormatOutState(EPTPartnerOrder Order)
{
	const TCHAR* Key = Order == EPTPartnerOrder::Stay ? TEXT("PartyBar.Staying") : Order == EPTPartnerOrder::Attack ? TEXT("PartyBar.Attacking") : TEXT("PartyBar.Out");
	return FText::FromStringTable(PTUIStringTables::UI, Key);
}

float UPTPartyBarWidget::HealthFraction(float CurrentHP, float MaxHP)
{
	return MaxHP > 0.f ? FMath::Clamp(CurrentHP / MaxHP, 0.f, 1.f) : 0.f;
}

FText UPTPartyBarWidget::FormatBall(const FText& Name, int32 Count)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Name"), Name);
	Args.Add(TEXT("Count"), FText::AsNumber(Count));
	return FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("PartyBar.Ball")), Args);
}

void UPTPartyBarWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTPartyBarWidget::BuildLayout()
{
	// A native widget gets an empty tree in Initialize(); fill it before it is first built into Slate.
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	if (UOverlaySlot* ColumnSlot = Root->AddChildToOverlay(Column))
	{
		// Screen 2.1: the team is a column of pills on the left, at mid height.
		ColumnSlot->SetHorizontalAlignment(HAlign_Left);
		ColumnSlot->SetVerticalAlignment(VAlign_Center);
		ColumnSlot->SetPadding(FMargin(ScreenPadding.Left, 0.f, 0.f, 0.f));
	}
	const FName Handlers[MaxSlots] = { GET_FUNCTION_NAME_CHECKED(ThisClass, OnSlot0Clicked), GET_FUNCTION_NAME_CHECKED(ThisClass, OnSlot1Clicked),
		GET_FUNCTION_NAME_CHECKED(ThisClass, OnSlot2Clicked), GET_FUNCTION_NAME_CHECKED(ThisClass, OnSlot3Clicked),
		GET_FUNCTION_NAME_CHECKED(ThisClass, OnSlot4Clicked), GET_FUNCTION_NAME_CHECKED(ThisClass, OnSlot5Clicked) };
	for (int32 SlotIndex = 0; SlotIndex < MaxSlots; ++SlotIndex)
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		Button->SetBackgroundColor(FLinearColor(0.05f, 0.05f, 0.05f, 0.75f));
		// A click must not take keyboard focus from the game. The setter is protected (InitIsFocusable) and the field's
		// direct access deprecated, so set the property before the Slate widget exists.
		if (FBoolProperty* Focusable = FindFProperty<FBoolProperty>(UButton::StaticClass(), TEXT("IsFocusable")))
		{
			Focusable->SetPropertyValue_InContainer(Button, false);
		}
		FScriptDelegate Delegate;
		Delegate.BindUFunction(this, Handlers[SlotIndex]);
		Button->OnClicked.Add(Delegate);

		// The pill of the canvas: the round face, then the name with its state on the right, and the thin health bar.
		USizeBox* PillSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		PillSize->SetWidthOverride(PillWidth);
		UHorizontalBox* Pill = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		PillSize->SetContent(Pill);
		USizeBox* FaceSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		FaceSize->SetWidthOverride(FaceDiameter);
		FaceSize->SetHeightOverride(FaceDiameter);
		UBorder* Face = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Face->SetBrush(PTUIStyle::Round(PTUIStyle::Cyan(), FaceDiameter / 2.f));
		Face->SetHorizontalAlignment(HAlign_Center);
		Face->SetVerticalAlignment(VAlign_Center);
		UImage* Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Icon->SetDesiredSizeOverride(FVector2D(FaceDiameter - 2.f, FaceDiameter - 2.f));
		Icon->SetVisibility(ESlateVisibility::Collapsed);
		Face->SetContent(Icon);
		SlotIcons.Add(Icon);
		SlotSizes.Add(PillSize);
		FaceSize->SetContent(Face);
		if (UHorizontalBoxSlot* FaceSlot = Pill->AddChildToHorizontalBox(FaceSize))
		{
			FaceSlot->SetVerticalAlignment(VAlign_Center);
			FaceSlot->SetPadding(FMargin(0.f, 0.f, 9.f, 0.f));
		}
		UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UHorizontalBox* Head = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UTextBlock* Name = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Name->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		UTextBlock* State = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		State->SetColorAndOpacity(FSlateColor(PTUIStyle::Label()));
		PTUIStyle::SetFont(Name, EPTFont::Text, 10, TEXT("SemiBold")); // 13.5 px of the canvas
		PTUIStyle::SetFont(State, EPTFont::Mono, 7, TEXT("Bold")); // 9 px of the canvas
		if (UHorizontalBoxSlot* NameSlot = Head->AddChildToHorizontalBox(Name))
		{
			NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
		if (UHorizontalBoxSlot* StateSlot = Head->AddChildToHorizontalBox(State))
		{
			StateSlot->SetVerticalAlignment(VAlign_Bottom);
		}
		Content->AddChildToVerticalBox(Head);
		USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		BarSize->SetHeightOverride(3.f);
		UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
		FProgressBarStyle BarStyle;
		BarStyle.SetBackgroundImage(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.12f), 2.f));
		BarStyle.SetFillImage(PTUIStyle::Round(FLinearColor::White, 2.f));
		Bar->SetWidgetStyle(BarStyle);
		Bar->SetFillColorAndOpacity(PTUIStyle::HealthGreen());
		BarSize->SetContent(Bar);
		if (UVerticalBoxSlot* BarSlot = Content->AddChildToVerticalBox(BarSize))
		{
			BarSlot->SetPadding(FMargin(0.f, 5.f, 0.f, 0.f));
		}
		if (UHorizontalBoxSlot* ContentSlot = Pill->AddChildToHorizontalBox(Content))
		{
			ContentSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			ContentSlot->SetVerticalAlignment(VAlign_Center);
		}
		Button->SetContent(PillSize);
		SlotFaces.Add(Face);
		SlotBars.Add(Bar);
		if (UVerticalBoxSlot* ButtonSlot = Column->AddChildToVerticalBox(Button))
		{
			ButtonSlot->SetPadding(FMargin(0.f, 2.f));
		}
		SlotButtons.Add(Button);
		SlotNames.Add(Name);
		SlotStates.Add(State);
	}
	BallText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("BallText"));
	// Under the column: how to swap, on the device in use (the ball moved to the quick items under the move bar).
	BallText->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xd4, 0xdb, 0xea)));
	BallText->SetShadowOffset(FVector2D(0.0, 1.0));
	BallText->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));
	PTUIStyle::SetFont(BallText, EPTFont::Text, 10, TEXT("Medium"));
	if (UVerticalBoxSlot* BallSlot = Column->AddChildToVerticalBox(BallText))
	{
		BallSlot->SetPadding(FMargin(10.f, 4.f, 0.f, 0.f));
	}
}

void UPTPartyBarWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(Timer, this, &ThisClass::Refresh, FMath::Max(UpdateInterval, 0.1f), true, 0.f);
	}
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnPartyCursorChanged.AddUObject(this, &ThisClass::Refresh); // the gamepad's cursor moves at once
		Owner->OnPartnerOrderChanged.AddUObject(this, &ThisClass::Refresh); // stay, attack, follow
		Owner->OnSelectedBallChanged.AddUObject(this, &ThisClass::Refresh);
	}
}

void UPTPartyBarWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::NativeDestruct();
}

void UPTPartyBarWidget::Refresh()
{
	// Hidden behind a full screen (the controller collapses it): nothing to draw until the screen closes.
	if (const APTPlayerController* Hider = Cast<APTPlayerController>(GetOwningPlayer()); Hider && Hider->IsFullPanelOpen())
	{
		return;
	}
	const APlayerController* Owner = GetOwningPlayer();
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	const TArray<FPTCreatureInstance> Records = Team ? Team->GetRecords() : TArray<FPTCreatureInstance>();
	if (Records.IsEmpty() || !Owner->GetPawn())
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	// The names need the species data on this machine (asynchronous, rule 6): ask once for what is missing.
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	TArray<int32> Missing;
	for (const FPTCreatureInstance& Record : Records)
	{
		if (Catalog && !Catalog->FindLoadedSpecies(Record.SpeciesId))
		{
			Missing.AddUnique(Record.SpeciesId);
		}
	}
	if (Catalog && !Missing.IsEmpty() && !SpeciesHandle.IsValid())
	{
		SpeciesHandle = Catalog->RequestSpecies(Missing, [WeakThis = TWeakObjectPtr<ThisClass>(this)]()
		{
			if (ThisClass* Self = WeakThis.Get())
			{
				Self->SpeciesHandle.Reset();
				Self->Refresh();
			}
		});
	}

	// The ball the next throw uses.
	const APTPlayerController* BallOwner = Cast<APTPlayerController>(Owner);
	const int32 BallKind = BallOwner ? BallOwner->GetSelectedBallKind() : 0;
	const UPTItemSubsystem* Items = UPTItemSubsystem::Get(this);
	const FPTItemDefinition* Ball = Items && BallKind > 0 ? Items->FindItem(BallKind) : nullptr;
	if (BallText)
	{
		const bool bTouchHint = FSlateApplication::IsInitialized() && FSlateApplication::Get().IsFakingTouchEvents();
		BallText->SetText(FText::FromStringTable(PTUIStringTables::UI, HintKey(BallOwner && BallOwner->IsUsingGamepad(), bTouchHint)));
		if (const UPTInputConfig* Input = BallOwner ? BallOwner->GetInputConfig() : nullptr;
			Input && !bTouchHint && !BallOwner->IsUsingGamepad() && Input->PartySlots.Num() >= 6)
		{
			TArray<FText> Keys;
			for (const UInputAction* Action : Input->PartySlots)
			{
				Keys.Add(BallOwner->GetKeyboardKey(Action).GetDisplayName(false));
			}
			BallText->SetText(FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Options.PartyKeys")),
				FText::Join(FText::FromStringTable(PTUIStringTables::UI, TEXT("Options.KeySeparator")), Keys),
				BallOwner->GetKeyboardKey(Input->TogglePartner).GetDisplayName(false)));
		}
		BallText->SetVisibility(Records.Num() > 1 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	for (int32 SlotIndex = 0; SlotIndex < MaxSlots; ++SlotIndex)
	{
		UButton* Button = SlotButtons.IsValidIndex(SlotIndex) ? SlotButtons[SlotIndex].Get() : nullptr;
		if (!Button)
		{
			continue;
		}
		if (!Records.IsValidIndex(SlotIndex))
		{
			Button->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		const FPTCreatureInstance& Record = Records[SlotIndex];
		const bool bOut = Record.InstanceId == PS->GetActiveInstanceId();
		const UPTSpeciesData* Species = Catalog ? Catalog->FindLoadedSpecies(Record.SpeciesId) : nullptr;
		SlotNames[SlotIndex]->SetText(Species ? Species->GetDisplayName() : FText::AsNumber(Record.SpeciesId));
		// Out: highlighted; fainted: dimmed. Both stay visible (equipe.md §3: a fainted one shows, greyed).
		// The gamepad's cursor (D-pad up / down, ADR-025): the slot RT will release or swap to.
		const APTPlayerController* PartyOwner = Cast<APTPlayerController>(Owner);
		// The one that is out says what it is doing: staying (blue-green) and attacking (red) are seen at a glance.
		const EPTPartnerOrder Order = bOut && PartyOwner ? PartyOwner->GetPartnerOrder() : EPTPartnerOrder::Follow;
		SlotStates[SlotIndex]->SetText(bOut ? FormatOutState(Order) : FormatState(false, Record.CurrentHP));
		const bool bFainted = Record.CurrentHP <= 0.f && !bOut;
		SlotStates[SlotIndex]->SetColorAndOpacity(FSlateColor(bFainted ? PTUIStyle::Hex(0xff, 0x9a, 0x9a) : Order == EPTPartnerOrder::Stay ? FLinearColor(0.45f, 0.9f, 1.f)
			: Order == EPTPartnerOrder::Attack ? FLinearColor(1.f, 0.4f, 0.3f) : PTUIStyle::Gold()));
		const bool bCursor = PartyOwner && PartyOwner->IsUsingGamepad() && PartyOwner->GetPartyCursor() == SlotIndex;
		// The pill: glass, with the gold edge on the one that is out and the cyan edge under the gamepad's cursor.
		const FLinearColor Edge = bOut ? PTUIStyle::Gold(0.75f) : bCursor ? PTUIStyle::Cyan(0.9f) : FLinearColor(1.f, 1.f, 1.f, 0.1f);
		// The one that is out: wider, with a gold cast on its glass (the canvas's glow, as one flat tone).
		const FLinearColor Fill = bOut ? PTUIStyle::Hex(0x2b, 0x27, 0x1d, 0.9f) : PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.62f);
		const FSlateBrush PillBrush = PTUIStyle::Round(Fill, PillRadius, Edge, bOut || bCursor ? 2.f : 1.f);
		SlotSizes[SlotIndex]->SetWidthOverride(bOut ? ActivePillWidth : PillWidth);
		FButtonStyle PillStyle;
		PillStyle.SetNormal(PillBrush).SetHovered(PillBrush).SetPressed(PillBrush).SetDisabled(PillBrush);
		PillStyle.SetNormalPadding(FMargin(4.f, 4.f, 12.f, 4.f)).SetPressedPadding(FMargin(4.f, 4.f, 12.f, 4.f));
		Button->SetStyle(PillStyle);
		Button->SetBackgroundColor(FLinearColor::White);
		const FGameplayTag FirstType = Species && !Species->Types.IsEmpty() ? Species->Types.First() : FGameplayTag();
		const FColor* TypeColor = GetDefault<UPTCombatSettings>()->TypeColors.Find(FirstType);
		SlotFaces[SlotIndex]->SetBrush(PTUIStyle::Round(bFainted ? PTUIStyle::Hex(0x6b, 0x72, 0x85) : TypeColor ? FLinearColor::FromSRGBColor(*TypeColor) : PTUIStyle::Label(),
			FaceDiameter / 2.f));
		UTexture2D* IconTexture = PTCreatureArt::Get(Record.SpeciesId, Species, EPTCreatureArt::Icon);
		if (IconTexture && SlotIcons[SlotIndex]->GetBrush().GetResourceObject() != IconTexture)
		{
			SlotIcons[SlotIndex]->SetBrushFromTexture(IconTexture, /*bMatchSize*/ false);
		}
		SlotIcons[SlotIndex]->SetVisibility(IconTexture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		float MaxHP = 0.f;
		float MaxMP = 0.f;
		if (Species)
		{
			PTCreatureStats::ComputeMaxVitals(*Species, Record, MaxHP, MaxMP);
		}
		const float Fraction = HealthFraction(Record.CurrentHP, MaxHP);
		SlotBars[SlotIndex]->SetPercent(Fraction);
		SlotBars[SlotIndex]->SetFillColorAndOpacity(PTUIStyle::HealthColor(Fraction));
		// A fainted one: grey, at 60 %, and it does not answer a click (screen 2.1).
		Button->SetRenderOpacity(bFainted ? 0.6f : 1.f);
		Button->SetVisibility(bFainted ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Visible);
	}
}

void UPTPartyBarWidget::Pick(int32 SlotIndex)
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->RequestSwapPartner(SlotIndex);
	}
}
