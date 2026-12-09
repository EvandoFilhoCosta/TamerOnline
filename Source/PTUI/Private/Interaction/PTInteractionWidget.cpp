// Copyright TamerOnline. All Rights Reserved.

#include "Interaction/PTInteractionWidget.h"
#include "Components/Image.h"
#include "Components/TextRenderComponent.h"
#include "Interaction/PTNpcActor.h"
#include "Input/PTButtonIcons.h"
#include "Items/PTItemCatalog.h"
#include "Creatures/PTCapture.h"
#include "Creatures/PTEvolution.h"
#include "Creatures/PTDexComponent.h"
#include "Creatures/PTGrowth.h"
#include "Creatures/PTMoveUpgrades.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTSpeciesData.h"
#include "Creatures/PTPartner.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Input/PTInputConfig.h"
#include "Interaction/PTInteractableComponent.h"
#include "Interaction/PTInteractionSettings.h"
#include "Targeting/PTFocusComponent.h"
#include "Touch/PTTouchInput.h"
#include "PTUI.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "CommonInputSubsystem.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "TimerManager.h"

FText UPTInteractionWidget::FormatPrompt(bool bTouch, const FText& KeyLabel, const FText& Action)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Key"), KeyLabel);
	Args.Add(TEXT("Action"), Action);
	return FText::Format(FText::FromStringTable(PTUIStringTables::UI, bTouch ? TEXT("Interact.Prompt.Touch") : TEXT("Interact.Prompt.Key")), Args);
}

FVector2D UPTInteractionWidget::PromptPosition(const FVector2D& ThingOnScreen, const FVector2D& PromptSize, const FVector2D& ScreenSize)
{
	const double Gap = 36.0;
	const double Margin = 8.0;
	double X = ThingOnScreen.X + Gap;
	if (X + PromptSize.X > ScreenSize.X - Margin)
	{
		X = ThingOnScreen.X - Gap - PromptSize.X; // the other side
	}
	const double Y = ThingOnScreen.Y - PromptSize.Y * 0.5 - 12.0;
	return FVector2D(FMath::Clamp(X, Margin, FMath::Max(ScreenSize.X - PromptSize.X - Margin, Margin)),
		FMath::Clamp(Y, Margin, FMath::Max(ScreenSize.Y - PromptSize.Y - Margin, Margin)));
}

FText UPTInteractionWidget::GetKeyLabel(const FKey& Key)
{
	const FString Entry = TEXT("Key.") + Key.GetFName().ToString();
	FString Unused;
	if (const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(PTUIStringTables::UI))
	{
		if (Table->GetSourceString(Entry, Unused))
		{
			return FText::FromStringTable(PTUIStringTables::UI, Entry);
		}
	}
	return Key.GetDisplayName(/*bLongDisplayName*/ false);
}

void UPTInteractionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!PromptButton && !PromptLabel && !MessagePanel && !MessageText)
	{
		BuildPlaceholderLayout();
	}
	if (PromptButton)
	{
		PromptButton->OnPressed.AddDynamic(this, &ThisClass::HandlePromptPressed);
	}
}

void UPTInteractionWidget::BuildPlaceholderLayout()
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
	Column->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (UOverlaySlot* ColumnSlot = Root->AddChildToOverlay(Column))
	{
		ColumnSlot->SetHorizontalAlignment(HAlign_Center);
		ColumnSlot->SetVerticalAlignment(VAlign_Bottom);
		ColumnSlot->SetPadding(FMargin(0.f, 0.f, 0.f, PlaceholderBottomOffset));
	}

	USizeBox* MessageBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("MessageBox"));
	MessageBox->SetMaxDesiredWidth(PlaceholderMessageWidth);
	MessagePanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("MessagePanel"));
	// Above the move bar and its orb (they reach about 215 from the bottom), in the HUD's glass: never behind them.
	MessagePanel->SetBrush(PTUIStyle::GlassPanel(12.f, PTUIStyle::Gold(0.5f)));
	MessagePanel->SetPadding(FMargin(16.f, 10.f));
	MessageText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MessageText"));
	MessageText->SetAutoWrapText(true);
	MessageText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	PTUIStyle::SetFontSize(MessageText, PTUIStyle::Title);
	MessagePanel->SetContent(MessageText);
	MessageBox->AddChild(MessagePanel);
	if (UVerticalBoxSlot* MessageSlot = Column->AddChildToVerticalBox(MessageBox))
	{
		MessageSlot->SetHorizontalAlignment(HAlign_Center);
		MessageSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
	}

	// The prompt of the canvas (ui.md 2.3, Interact.dc.html): a dark pill with a gold line beside the thing itself, the
	// key in a chip and the verb after it. It is a button: a click or a tap on it is the Interact action.
	PromptButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("PromptButton"));
	{
		const FSlateBrush Pill = PTUIStyle::Round(PTUIStyle::PromptGlass(), PTUIStyle::PromptRadius, PTUIStyle::Gold(0.6f), PTUIStyle::PromptBorder);
		FButtonStyle Style;
		Style.SetNormal(Pill);
		Style.SetHovered(PTUIStyle::Round(PTUIStyle::PromptGlass(0.95f), PTUIStyle::PromptRadius, PTUIStyle::Gold(), PTUIStyle::PromptBorder));
		Style.SetPressed(PTUIStyle::Round(PTUIStyle::PromptGlass(0.95f), PTUIStyle::PromptRadius, PTUIStyle::Gold(), PTUIStyle::PromptBorder));
		Style.SetNormalPadding(FMargin(PTUIStyle::PromptInset, PTUIStyle::PromptInset, PTUIStyle::PromptEndInset, PTUIStyle::PromptInset));
		Style.SetPressedPadding(FMargin(PTUIStyle::PromptInset, PTUIStyle::PromptInset, PTUIStyle::PromptEndInset, PTUIStyle::PromptInset));
		PromptButton->SetStyle(Style);
	}
	UHorizontalBox* PromptRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("PromptRow"));
	PromptKeyChip = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PromptKeyChip"));
	PromptKeyChip->SetPadding(FMargin(PTUIStyle::PromptKeyInset, 0.f));
	PromptKeyChip->SetHorizontalAlignment(HAlign_Center);
	PromptKeyChip->SetVerticalAlignment(VAlign_Center);
	PromptKeyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("PromptKeyText"));
	PromptKeyText->SetColorAndOpacity(FSlateColor(PTUIStyle::PromptKeyInk()));
	PTUIStyle::SetFont(PromptKeyText, EPTFont::Mono, PTUIStyle::PromptKeyFont, TEXT("Bold"));
	// The letter and, over it, the device's icon (night item 11): one shows at a time.
	UOverlay* KeyStack = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("PromptKeyStack"));
	if (UOverlaySlot* TextSlot = KeyStack->AddChildToOverlay(PromptKeyText))
	{
		TextSlot->SetHorizontalAlignment(HAlign_Center);
		TextSlot->SetVerticalAlignment(VAlign_Center);
	}
	PromptKeyIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("PromptKeyIcon"));
	PromptKeyIcon->SetDesiredSizeOverride(FVector2D(PTUIStyle::PromptKeySize, PTUIStyle::PromptKeySize));
	PromptKeyIcon->SetVisibility(ESlateVisibility::Collapsed);
	if (UOverlaySlot* IconSlot = KeyStack->AddChildToOverlay(PromptKeyIcon))
	{
		IconSlot->SetHorizontalAlignment(HAlign_Center);
		IconSlot->SetVerticalAlignment(VAlign_Center);
	}
	PromptKeyChip->SetContent(KeyStack);
	USizeBox* ChipSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PromptKeySize"));
	ChipSize->SetMinDesiredWidth(PTUIStyle::PromptKeySize);
	ChipSize->SetHeightOverride(PTUIStyle::PromptKeySize);
	ChipSize->AddChild(PromptKeyChip);
	if (UHorizontalBoxSlot* ChipSlot = PromptRow->AddChildToHorizontalBox(ChipSize))
	{
		ChipSlot->SetVerticalAlignment(VAlign_Center);
		ChipSlot->SetPadding(FMargin(0.f, 0.f, PTUIStyle::PromptGap, 0.f));
	}
	PromptLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("PromptLabel"));
	PromptLabel->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	PTUIStyle::SetFont(PromptLabel, EPTFont::Text, PTUIStyle::PromptFont, TEXT("Bold"));
	if (UHorizontalBoxSlot* LabelSlot = PromptRow->AddChildToHorizontalBox(PromptLabel))
	{
		LabelSlot->SetVerticalAlignment(VAlign_Center);
	}
	PromptButton->AddChild(PromptRow);
	NpcLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NpcLabel"));
	PTUIStyle::SetFont(NpcLabel, EPTFont::Mono, PTUIStyle::NpcLabelFont, TEXT("Bold"));
	FSlateFontInfo NpcFont = NpcLabel->GetFont();
	NpcFont.LetterSpacing = PTUIStyle::NpcLabelSpacing;
	NpcLabel->SetFont(NpcFont);
	NpcLabel->SetTextTransformPolicy(ETextTransformPolicy::ToUpper);
	NpcLabel->SetShadowColorAndOpacity(FLinearColor::Black);
	NpcLabel->SetShadowOffset(FVector2D(0.f, PTUIStyle::WorldLabelShadow));
	NpcLabel->SetVisibility(ESlateVisibility::Collapsed);
	if (UOverlaySlot* NameSlot = Root->AddChildToOverlay(NpcLabel))
	{
		NameSlot->SetHorizontalAlignment(HAlign_Left);
		NameSlot->SetVerticalAlignment(VAlign_Top);
	}
	// Over the whole screen, from its top left corner: PlacePrompt moves it beside the thing.
	if (UOverlaySlot* PromptSlot = Root->AddChildToOverlay(PromptButton))
	{
		PromptSlot->SetHorizontalAlignment(HAlign_Left);
		PromptSlot->SetVerticalAlignment(VAlign_Top);
	}
}

void UPTInteractionWidget::NativeConstruct()
{
	Super::NativeConstruct();
	// Only the prompt takes clicks and taps; the rest of the screen stays free for the game and the touch controls.
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	HideMessage();
	Bind();
	RefreshPrompt();
	UE_LOG(LogPTUI, Verbose, TEXT("%s constructed: root %s, prompt %s, in viewport %d"), *GetName(),
		*GetNameSafe(WidgetTree ? WidgetTree->RootWidget.Get() : nullptr), *GetNameSafe(PromptButton), IsInViewport() ? 1 : 0);
}

void UPTInteractionWidget::NativeDestruct()
{
	Unbind();
	RestoreNpcName();
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MessageTimer);
		World->GetTimerManager().ClearTimer(PlaceTimer);
	}
	Super::NativeDestruct();
}

void UPTInteractionWidget::Bind()
{
	APTPlayerController* PC = Cast<APTPlayerController>(GetOwningPlayer());
	if (PC && PC->GetFocus())
	{
		FocusChangedHandle = PC->GetFocus()->OnFocusChanged.AddUObject(this, &ThisClass::HandleFocusChanged);
		Focused = PC->GetFocus()->GetFocus<UPTInteractableComponent>(EPTFocusChannel::Interact);
	}
	if (PC)
	{
		InteractionResultHandle = PC->OnInteractionResult.AddUObject(this, &ThisClass::HandleInteractionResult);
		LootHandle = PC->OnLootReceived.AddUObject(this, &ThisClass::HandleLootReceived);
		CaptureHandle = PC->OnCaptureResult.AddUObject(this, &ThisClass::HandleCaptureResult);
		PartnerNoticeHandle = PC->OnPartnerNotice.AddWeakLambda(this, [this](EPTPartnerNotice Notice)
		{
			ShowMessage(FText::FromStringTable(PTUIStringTables::UI, FString::Printf(TEXT("Partner.%s"), PTPartner::LexToString(Notice))), nullptr);
		});
		EvolveHandle = PC->OnEvolveResult.AddUObject(this, &ThisClass::HandleEvolveResult);
		CreatureMoveHandle = PC->OnCreatureMoveResult.AddUObject(this, &ThisClass::HandleCreatureMoveResult);
		MoveChangeHandle = PC->OnMoveChangeResult.AddUObject(this, &ThisClass::HandleMoveChangeResult);
	}
	if (UCommonInputSubsystem* CommonInput = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
	{
		InputMethodChangedHandle = CommonInput->OnInputMethodChangedNative.AddUObject(this, &ThisClass::HandleInputMethodChanged);
		HandleInputMethodChanged(CommonInput->GetCurrentInputType());
	}
}

void UPTInteractionWidget::Unbind()
{
	if (APTPlayerController* PC = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		if (PC->GetFocus())
		{
			PC->GetFocus()->OnFocusChanged.Remove(FocusChangedHandle);
		}
		PC->OnInteractionResult.Remove(InteractionResultHandle);
		PC->OnLootReceived.Remove(LootHandle);
		PC->OnCaptureResult.Remove(CaptureHandle);
		PC->OnPartnerNotice.Remove(PartnerNoticeHandle);
		PC->OnEvolveResult.Remove(EvolveHandle);
		PC->OnCreatureMoveResult.Remove(CreatureMoveHandle);
		PC->OnMoveChangeResult.Remove(MoveChangeHandle);
	}
	if (UCommonInputSubsystem* CommonInput = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
	{
		CommonInput->OnInputMethodChangedNative.Remove(InputMethodChangedHandle);
	}
	FocusChangedHandle.Reset();
	InteractionResultHandle.Reset();
	InputMethodChangedHandle.Reset();
}

void UPTInteractionWidget::HandleFocusChanged(EPTFocusChannel Channel, UObject* OldFocus, UObject* NewFocus)
{
	if (Channel != EPTFocusChannel::Interact)
	{
		return;
	}
	RestoreNpcName();
	Focused = Cast<UPTInteractableComponent>(NewFocus);
	bPromptShowing = false;
	// Walked away from (or switched off) what the text belongs to: close it.
	if (MessageSource.IsValid() && MessageSource.Get() != NewFocus)
	{
		HideMessage();
	}
	RefreshPrompt();
}

void UPTInteractionWidget::HandleInputMethodChanged(ECommonInputType NewInputType)
{
	bTouchInput = NewInputType == ECommonInputType::Touch;
	bGamepadInput = NewInputType == ECommonInputType::Gamepad;
	RefreshPrompt();
}

FText UPTInteractionWidget::FormatLoot(const TArray<FText>& ItemLines, int64 Money, int32 MailedUnits)
{
	TArray<FText> Parts = ItemLines;
	if (Money > 0)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Money"), FText::AsNumber(Money));
		Parts.Add(FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Loot.Money")), Args));
	}
	if (Parts.IsEmpty())
	{
		return FText::FromStringTable(PTUIStringTables::UI, TEXT("Loot.Nothing"));
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("List"), FText::Join(FText::FromStringTable(PTUIStringTables::UI, TEXT("Loot.Separator")), Parts));
	const FText Line = FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Loot.Line")), Args);
	if (MailedUnits <= 0)
	{
		return Line;
	}
	// Honest about where it went: the bag was full.
	FFormatNamedArguments MailArgs;
	MailArgs.Add(TEXT("Line"), Line);
	MailArgs.Add(TEXT("Units"), FText::AsNumber(MailedUnits));
	return FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Loot.Mailed")), MailArgs);
}

void UPTInteractionWidget::HandleLootReceived(const TArray<FPTItemGrant>& Items, int64 Money, int32 MailedUnits)
{
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	TArray<FText> Lines;
	for (const FPTItemGrant& Grant : Items)
	{
		const FPTItemDefinition* Def = Catalog ? Catalog->FindItem(Grant.ItemId) : nullptr;
		FFormatNamedArguments Args;
		Args.Add(TEXT("Name"), Def ? Def->GetDisplayName() : FText::AsNumber(Grant.ItemId));
		Args.Add(TEXT("Count"), FText::AsNumber(Grant.Count));
		Lines.Add(FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Bag.Item")), Args));
	}
	ShowMessage(FormatLoot(Lines, Money, MailedUnits), nullptr);
}

void UPTInteractionWidget::HandleCaptureResult(EPTCaptureResult Result, int32 SpeciesId)
{
	// "Capture.Captured", "Capture.Failed"...: one line per answer, with the species' name where it helps.
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	const UPTSpeciesData* Species = Catalog && SpeciesId > 0 ? Catalog->FindLoadedSpecies(SpeciesId) : nullptr;
	FFormatNamedArguments Args;
	Args.Add(TEXT("Name"), Species ? Species->GetDisplayName() : FText::FromStringTable(PTUIStringTables::UI, TEXT("Capture.Creature")));
	const FString Key = FString::Printf(TEXT("Capture.%s"), *StaticEnum<EPTCaptureResult>()->GetNameStringByValue(static_cast<int64>(Result)));
	ShowMessage(FText::Format(FText::FromStringTable(PTUIStringTables::UI, Key), Args), nullptr);
}

void UPTInteractionWidget::HandleEvolveResult(EPTEvolveResult Result, int32 FromSpeciesId, int32 ToSpeciesId)
{
	// "Evolve.Evolved", "Evolve.LevelTooLow"...: one line per answer, with the species' names where it helps.
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	const auto NameOf = [Catalog](int32 SpeciesId)
	{
		const UPTSpeciesData* Species = Catalog && SpeciesId > 0 ? Catalog->FindLoadedSpecies(SpeciesId) : nullptr;
		return Species ? Species->GetDisplayName() : FText::FromStringTable(PTUIStringTables::UI, TEXT("Capture.Creature"));
	};
	FFormatNamedArguments Args;
	Args.Add(TEXT("From"), NameOf(FromSpeciesId));
	Args.Add(TEXT("To"), NameOf(ToSpeciesId));
	const APlayerController* Owner = GetOwningPlayer();
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	const TArray<FPTCreatureInstance> Team = PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->GetRecords() : TArray<FPTCreatureInstance>();
	const FPTCreatureInstance* Record = Team.FindByPredicate([FromSpeciesId](const FPTCreatureInstance& Each) { return Each.SpeciesId == FromSpeciesId; });
	const UPTGrowthSettings* Growth = GetDefault<UPTGrowthSettings>();
	const int32 StageIndex = GetDefault<UPTDexSettings>()->GetStage(ToSpeciesId) - 2;
	Args.Add(TEXT("Step"), FText::AsNumber(Record ? Record->GrowthStep : 0));
	Args.Add(TEXT("Needed"), FText::AsNumber(Growth->EvolveSteps.IsValidIndex(StageIndex) ? Growth->EvolveSteps[StageIndex] : 0));
	const FString Key = FString::Printf(TEXT("Evolve.%s"), *StaticEnum<EPTEvolveResult>()->GetNameStringByValue(static_cast<int64>(Result)));
	ShowMessage(FText::Format(FText::FromStringTable(PTUIStringTables::UI, Key), Args), nullptr);
}

void UPTInteractionWidget::HandleMoveChangeResult(EPTMoveChangeResult Result, int32 /*MoveId*/)
{
	// "MoveChange.Ok", "MoveChange.NoPoints"...: one line per answer.
	const FString Key = FString::Printf(TEXT("MoveChange.%s"), *StaticEnum<EPTMoveChangeResult>()->GetNameStringByValue(static_cast<int64>(Result)));
	ShowMessage(FText::FromStringTable(PTUIStringTables::UI, Key), nullptr);
}

void UPTInteractionWidget::HandleCreatureMoveResult(EPTCreatureMoveResult Result, int32 /*SpeciesId*/)
{
	// "CreatureMove.NotAtDepot", "CreatureMove.LastCreature"...: one line per refusal; a move that happened shows in the panel.
	if (Result != EPTCreatureMoveResult::Ok)
	{
		const FString Key = FString::Printf(TEXT("CreatureMove.%s"), *StaticEnum<EPTCreatureMoveResult>()->GetNameStringByValue(static_cast<int64>(Result)));
		ShowMessage(FText::FromStringTable(PTUIStringTables::UI, Key), nullptr);
	}
}

void UPTInteractionWidget::HandleInteractionResult(UPTInteractableComponent* Interactable, EPTInteractionOutcome Outcome, const FText& Message)
{
	// Using the same target again closes its text (a sign read twice).
	if (MessagePanel && MessagePanel->IsVisible() && MessageSource.Get() == Interactable)
	{
		HideMessage();
		return;
	}
	if (!Message.IsEmpty())
	{
		ShowMessage(Message, Interactable);
	}
	RefreshPrompt();
}

void UPTInteractionWidget::HandlePromptPressed()
{
	const APTPlayerController* PC = Cast<APTPlayerController>(GetOwningPlayer());
	const UPTInputConfig* Config = PC ? PC->GetInputConfig() : nullptr;
	if (Config)
	{
		// The same action as E / D-pad Down: HandleInteract on the controller does the rest.
		PTTouchInput::InjectAction(PC, Config->Interact, FInputActionValue(true));
	}
}

FText UPTInteractionWidget::GetInteractKeyLabel() const
{
	FKey Key;
	return GetInteractKey(Key) ? GetKeyLabel(Key) : FText::GetEmpty();
}

bool UPTInteractionWidget::GetInteractKey(FKey& OutKey) const
{
	const APTPlayerController* PC = Cast<APTPlayerController>(GetOwningPlayer());
	const UPTInputConfig* Config = PC ? PC->GetInputConfig() : nullptr;
	const UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetOwningLocalPlayer());
	if (!Config || !Config->Interact || !Input)
	{
		return false;
	}
	// Only the active device's context is applied, so these are that device's keys, in mapping order.
	const TArray<FKey> Keys = Input->QueryKeysMappedToAction(Config->Interact);
	const FKey* Chosen = Keys.FindByPredicate([this](const FKey& Key)
	{
		return bGamepadInput ? Key.IsGamepadKey() : (!Key.IsGamepadKey() && !Key.IsMouseButton() && !Key.IsTouch());
	});
	if (!Chosen)
	{
		Chosen = Keys.FindByPredicate([this](const FKey& Key) { return bGamepadInput == Key.IsGamepadKey(); });
	}
	if (Chosen)
	{
		OutKey = *Chosen;
	}
	return Chosen != nullptr;
}

void UPTInteractionWidget::RefreshPrompt()
{
	if (!PromptButton && !PromptLabel)
	{
		return;
	}
	const UPTInteractableComponent* Target = Focused.Get();
	const FText KeyLabel = bTouchInput ? FText::GetEmpty() : GetInteractKeyLabel();
	const bool bShow = Target && (bTouchInput || !KeyLabel.IsEmpty());
	if (bShow && !bPromptShowing)
	{
		PromptAppearedAt = GetWorld()->GetTimeSeconds();
	}
	bPromptShowing = bShow;
	if (PromptLabel && bShow)
	{
		if (PromptKeyChip && PromptKeyText)
		{
			// The key in its chip and the verb after it; on touch there is no key, the pill itself is the button.
			PromptKeyChip->SetVisibility(ESlateVisibility::HitTestInvisible);
			// The device's icon when it has one (night item 11), else the letter on the chip.
			FKey Key;
			UTexture2D* Icon = !bTouchInput && GetInteractKey(Key) ? PTButtonIcons::Get(Key) : nullptr;
			if (Icon && PromptKeyIcon)
			{
				PromptKeyChip->SetBrush(PTUIStyle::Round(bGamepadInput ? PTUIStyle::HealthGreen() : PTUIStyle::KeyboardKey(), PTUIStyle::PromptKeySize * 0.5f));
				PromptKeyChip->SetPadding(FMargin(0.f));
				if (PromptKeyIcon->GetBrush().GetResourceObject() != Icon)
				{
					PromptKeyIcon->SetBrushFromTexture(Icon, /*bMatchSize*/ false);
					PromptKeyIcon->SetDesiredSizeOverride(FVector2D(PTUIStyle::PromptKeySize, PTUIStyle::PromptKeySize));
				}
				PromptKeyIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
				PromptKeyText->SetVisibility(ESlateVisibility::Collapsed);
			}
			else
			{
				PromptKeyChip->SetBrush(bTouchInput ? PTUIStyle::Round(PTUIStyle::Gold(), PTUIStyle::PromptKeySize * 0.5f) : bGamepadInput ? PTUIStyle::Round(PTUIStyle::HealthGreen(), PTUIStyle::PromptKeySize * 0.5f) : PTUIStyle::Round(PTUIStyle::KeyboardKey(), PTUIStyle::PromptKeySize * 0.5f));
				PromptKeyChip->SetPadding(FMargin(PTUIStyle::PromptKeyInset, 0.f));
				if (PromptKeyIcon)
				{
					PromptKeyIcon->SetVisibility(ESlateVisibility::Collapsed);
				}
				PromptKeyText->SetVisibility(ESlateVisibility::HitTestInvisible);
			}
			PromptKeyText->SetText(bTouchInput ? FText::FromStringTable(PTUIStringTables::UI, TEXT("Interact.TouchBadge")) : KeyLabel);
			PromptLabel->SetText(Target->GetPromptText());
		}
		else
		{
			PromptLabel->SetText(FormatPrompt(bTouchInput, KeyLabel, Target->GetPromptText())); // a Blueprint layout with one label
		}
	}
	UWidget* PromptRoot = PromptButton ? static_cast<UWidget*>(PromptButton) : static_cast<UWidget*>(PromptLabel);
	PromptRoot->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (UWorld* World = PromptKeyChip ? GetWorld() : nullptr)
	{
		if (bShow)
		{
			ForceLayoutPrepass();
			PlacePrompt();
			World->GetTimerManager().SetTimer(PlaceTimer, this, &ThisClass::PlacePrompt, PTUIStyle::WorldHudInterval, true);
		}
		else
		{
			World->GetTimerManager().ClearTimer(PlaceTimer);
			RestoreNpcName();
		}
	}
	UE_LOG(LogPTUI, Verbose, TEXT("%s: prompt %s (target %s, key '%s', touch %d)"), *GetName(), bShow ? TEXT("shown") : TEXT("hidden"),
		*GetNameSafe(Target ? Target->GetOwner() : nullptr), *KeyLabel.ToString(), bTouchInput ? 1 : 0);
}

void UPTInteractionWidget::PlacePrompt()
{
	const UPTInteractableComponent* Target = Focused.Get();
	const AActor* Thing = Target ? Target->GetOwner() : nullptr;
	APlayerController* Owner = GetOwningPlayer();
	if (!Thing || !Owner || !PromptButton)
	{
		if (PromptButton)
		{
			PromptButton->SetVisibility(ESlateVisibility::Collapsed);
		}
		RestoreNpcName();
		GetWorld()->GetTimerManager().ClearTimer(PlaceTimer);
		return;
	}
	PromptButton->SetVisibility(ESlateVisibility::Visible);
	PromptButton->SetRenderOpacity(FMath::Clamp((GetWorld()->GetTimeSeconds() - PromptAppearedAt) / PTUIStyle::PromptFadeSeconds, 0.f, 1.f));
	// The middle of the thing, in the widget's own units (the screen's pixels over the interface scale).
	FVector Origin;
	FVector Extent;
	Thing->GetActorBounds(/*bOnlyCollidingComponents*/ false, Origin, Extent);
	FVector2D OnScreen;
	if (!UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(Owner, Origin, OnScreen, /*bPlayerViewportRelative*/ false))
	{
		PromptButton->SetVisibility(ESlateVisibility::Collapsed);
		if (NpcLabel)
		{
			NpcLabel->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}
	const float Scale = FMath::Max(UWidgetLayoutLibrary::GetViewportScale(this), UE_KINDA_SMALL_NUMBER);
	const FVector2D Screen = UWidgetLayoutLibrary::GetViewportSize(this) / Scale;
	PromptButton->SetRenderTranslation(PromptPosition(OnScreen, PromptButton->GetDesiredSize(), Screen));
	const APTNpcActor* Npc = Cast<APTNpcActor>(Thing);
	if (Npc && NpcLabel && Npc->GetNameLabel())
	{
		UTextRenderComponent* WorldName = Npc->GetNameLabel();
		if (!ReplacedNpcName.IsValid())
		{
			ReplacedNpcName = WorldName;
			bNpcNameWasVisible = WorldName->IsVisible();
		}
		WorldName->SetVisibility(false);
		NpcLabel->SetText(WorldName->Text);
		NpcLabel->SetVisibility(ESlateVisibility::HitTestInvisible);
		FVector2D Feet;
		if (UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(Owner, Thing->GetActorLocation(), Feet, false))
		{
			const FVector2D Size = NpcLabel->GetDesiredSize();
			NpcLabel->SetRenderTranslation(FVector2D(FMath::Clamp(Feet.X - Size.X * 0.5, 0.0, FMath::Max(0.0, Screen.X - Size.X)),
				FMath::Clamp(Feet.Y, 0.0, FMath::Max(0.0, Screen.Y - Size.Y))));
		}
	}
}

void UPTInteractionWidget::RestoreNpcName()
{
	if (UTextRenderComponent* Name = ReplacedNpcName.Get())
	{
		Name->SetVisibility(bNpcNameWasVisible);
	}
	ReplacedNpcName.Reset();
	if (NpcLabel)
	{
		NpcLabel->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UPTInteractionWidget::ShowMessage(const FText& Text, UPTInteractableComponent* Source)
{
	if (!MessagePanel || !MessageText)
	{
		return;
	}
	MessageText->SetText(Text);
	MessagePanel->SetVisibility(ESlateVisibility::HitTestInvisible);
	MessageSource = Source;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(MessageTimer, this, &ThisClass::HideMessage, GetDefault<UPTInteractionSettings>()->MessageDuration, false);
	}
}

void UPTInteractionWidget::HideMessage()
{
	if (MessagePanel)
	{
		MessagePanel->SetVisibility(ESlateVisibility::Collapsed);
	}
	MessageSource.Reset();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MessageTimer);
	}
}
