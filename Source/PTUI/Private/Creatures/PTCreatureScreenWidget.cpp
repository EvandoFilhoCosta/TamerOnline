// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureScreenWidget.h"
#include "Creatures/PTStarter.h"
#include "Abilities/PTGE_Layer_TrainerLevel.h"
#include "Attributes/PTDefenseSet.h"
#include "Attributes/PTOffenseSet.h"
#include "Attributes/PTVitalSet.h"
#include "Combat/PTCombatSettings.h"
#include "Common/PTIndexedButton.h"
#include "Creatures/PTCreatureArt.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTCreatureStats.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTCreatureVariants.h"
#include "Creatures/PTDexComponent.h"
#include "Creatures/PTEvolution.h"
#include "Creatures/PTGrowth.h"
#include "Creatures/PTMoveData.h"
#include "Creatures/PTMoveUpgrades.h"
#include "Creatures/PTSpeciesData.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTItemTypes.h"
#include "Progression/PTProgressionSettings.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace PTCreatureScreenPrivate
{
	const FLinearColor White = PTUIStyle::Hex(0xf1, 0xf3, 0xf8);
	const FLinearColor Soft = PTUIStyle::Hex(0xc7, 0xd2, 0xec);
	const FLinearColor Panel = PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.92f);

	FText Text(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}

	FButtonStyle ClearButton()
	{
		FSlateBrush None;
		None.DrawAs = ESlateBrushDrawType::NoDrawType;
		FButtonStyle Style;
		Style.SetNormal(None).SetHovered(None).SetPressed(None).SetDisabled(None);
		Style.SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f, 1.f, 0.f, -1.f));
		return Style;
	}

	FText PotentialName(EPTPotentialTier Tier)
	{
		switch (Tier)
		{
		case EPTPotentialTier::Good: return Text(TEXT("Creature.Potential.Good"));
		case EPTPotentialTier::Great: return Text(TEXT("Creature.Potential.Great"));
		case EPTPotentialTier::Perfect: return Text(TEXT("Creature.Potential.Perfect"));
		default: return Text(TEXT("Creature.Potential.Regular"));
		}
	}

	struct FStats
	{
		float CurrentHealth = 0.f;
		float MaximumHealth = 0.f;
		float Attack = 0.f;
		float Defense = 0.f;
	};

	FStats ComputeStats(const UPTSpeciesData& Species, const FPTCreatureInstance& Record, int32 TrainerLevel)
	{
		const UPTCreatureSettings* CreatureSettings = GetDefault<UPTCreatureSettings>();
		const UPTGrowthSettings* GrowthSettings = GetDefault<UPTGrowthSettings>();
		const UCurveTable* LevelCurve = GetDefault<UPTProgressionSettings>()->GetTrainerLevelCurve();
		const float Growth = PTGrowth::StatMultiplier(Record.GrowthStep, GrowthSettings->StatBonusPerStep);
		float ShinyHealth = 1.f;
		float ShinyOffense = 1.f;
		PTCreatureVariants::GetLayerMultipliers(EPTCreatureVariant::Normal, Record.bShiny, /*bIsPartner*/ true, ShinyHealth, ShinyOffense);
		const float HealthPotential = CreatureSettings->GetPotentialMultiplier(Record.GetPotential(EPTPotentialStat::Health));
		const float AttackPotential = CreatureSettings->GetPotentialMultiplier(Record.GetPotential(EPTPotentialStat::Attack));
		const float DefensePotential = CreatureSettings->GetPotentialMultiplier(Record.GetPotential(EPTPotentialStat::Defense));
		const float HealthEnhancement = CreatureSettings->GetEnhancementMultiplier(Record.GetEnhancement(EPTEnhancementStat::Health));
		const float AttackEnhancement = CreatureSettings->GetEnhancementMultiplier(Record.GetEnhancement(EPTEnhancementStat::Attack));
		const float DefenseEnhancement = CreatureSettings->GetEnhancementMultiplier(Record.GetEnhancement(EPTEnhancementStat::Defense));
		const float HealthLevel = UPTGE_Layer_TrainerLevel::GetMultiplier(LevelCurve, UPTVitalSet::GetMaxHealthAttribute(), TrainerLevel);
		const float AttackLevel = UPTGE_Layer_TrainerLevel::GetMultiplier(LevelCurve, UPTOffenseSet::GetAttackAttribute(), TrainerLevel);
		const float DefenseLevel = UPTGE_Layer_TrainerLevel::GetMultiplier(LevelCurve, UPTDefenseSet::GetDefenseAttribute(), TrainerLevel);
		FStats Result;
		Result.MaximumHealth = Species.BaseStats.MaxHealth * ShinyHealth * HealthPotential * HealthEnhancement * Growth * HealthLevel;
		Result.Attack = Species.BaseStats.Attack * ShinyOffense * AttackPotential * AttackEnhancement * Growth * AttackLevel;
		Result.Defense = Species.BaseStats.Defense * DefensePotential * DefenseEnhancement * Growth * DefenseLevel;
		float RecordMaximum = 0.f;
		float RecordMana = 0.f;
		PTCreatureStats::ComputeMaxVitals(Species, Record, RecordMaximum, RecordMana);
		Result.CurrentHealth = RecordMaximum > 0.f ? FMath::Clamp(Record.CurrentHP / RecordMaximum, 0.f, 1.f) * Result.MaximumHealth : 0.f;
		return Result;
	}
}

FText UPTCreatureScreenWidget::TeamCountLine(int32 Count, int32 Capacity)
{
	return FText::Format(PTCreatureScreenPrivate::Text(TEXT("Creature.TeamCount")), FText::AsNumber(Count), FText::AsNumber(Capacity));
}

FText UPTCreatureScreenWidget::HealthLine(float Current, float Maximum)
{
	return FText::Format(PTCreatureScreenPrivate::Text(TEXT("Creature.HealthLine")), FText::AsNumber(FMath::RoundToInt(Current)), FText::AsNumber(FMath::RoundToInt(Maximum)));
}

FText UPTCreatureScreenWidget::StatLine(const FText& Label, float Value)
{
	return FText::Format(PTCreatureScreenPrivate::Text(TEXT("Creature.StatLine")), Label, FText::AsNumber(FMath::RoundToInt(Value)));
}

FText UPTCreatureScreenWidget::GrowthLine(int32 Step, int32 Maximum, int32 Cost, int32 Held, const FText& CubeName)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Step"), FText::AsNumber(Step));
	Args.Add(TEXT("Maximum"), FText::AsNumber(Maximum));
	Args.Add(TEXT("Cost"), FText::AsNumber(Cost));
	Args.Add(TEXT("Held"), FText::AsNumber(Held));
	Args.Add(TEXT("Cube"), CubeName);
	return FText::Format(PTCreatureScreenPrivate::Text(TEXT("Creature.GrowthLine")), Args);
}

FText UPTCreatureScreenWidget::MoveLine(const FText& Name, int32 UpgradeLevel, int32 EquippedPosition, int32 TrainerLevel, int32 GrowthStep, bool bTaught)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Name"), Name);
	Args.Add(TEXT("Upgrade"), FText::AsNumber(UpgradeLevel));
	Args.Add(TEXT("Position"), FText::AsNumber(EquippedPosition));
	Args.Add(TEXT("Trainer"), FText::AsNumber(TrainerLevel));
	Args.Add(TEXT("Growth"), FText::AsNumber(GrowthStep));
	const TCHAR* Key = bTaught ? TEXT("Creature.Move.Taught") : EquippedPosition > 0 ? TEXT("Creature.Move.Equipped")
		: GrowthStep > 0 ? TEXT("Creature.Move.UnlockBoth") : TEXT("Creature.Move.UnlockTrainer");
	return FText::Format(PTCreatureScreenPrivate::Text(Key), Args);
}

FText UPTCreatureScreenWidget::EvolutionLine(int32 RequiredLevel, int32 CurrentLevel, const FText& ItemName, bool bHasItem, int32 RequiredGrowth, int32 CurrentGrowth)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("RequiredLevel"), FText::AsNumber(RequiredLevel));
	Args.Add(TEXT("CurrentLevel"), FText::AsNumber(CurrentLevel));
	Args.Add(TEXT("Item"), ItemName.IsEmpty() ? PTCreatureScreenPrivate::Text(TEXT("Creature.Evolution.NoItem")) : ItemName);
	Args.Add(TEXT("ItemState"), PTCreatureScreenPrivate::Text(bHasItem ? TEXT("Creature.Evolution.Have") : TEXT("Creature.Evolution.Missing")));
	Args.Add(TEXT("RequiredGrowth"), FText::AsNumber(RequiredGrowth));
	Args.Add(TEXT("CurrentGrowth"), FText::AsNumber(CurrentGrowth));
	return FText::Format(PTCreatureScreenPrivate::Text(TEXT("Creature.Evolution.Line")), Args);
}

void UPTCreatureScreenWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTCreatureScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		ToggleHandle = Owner->OnCreatureScreenToggle.AddUObject(this, &ThisClass::Toggle);
		PanelCloseHandle = Owner->OnPanelShouldClose.AddUObject(this, &ThisClass::HandlePanelShouldClose);
	}
	if (!bLayered && GetWorld())
	{
		bLayered = true;
		GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (IsInViewport())
			{
				RemoveFromParent();
				AddToViewport(ScreenZOrder);
			}
		}));
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("PTCreatureScreenPreview")) && GetWorld())
	{
		SetOpen(true);
		// -PTKeyboardPreview: the nickname box over the screen, with the keys a gamepad player gets.
		if (FParse::Param(FCommandLine::Get(), TEXT("PTKeyboardPreview")))
		{
			FTimerHandle AskTimer;
			GetWorld()->GetTimerManager().SetTimer(AskTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { AskNickname(); }), 3.f, false);
		}
		FTimerHandle ShotTimer;
		GetWorld()->GetTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateWeakLambda(this, []()
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/TamerOnline_Local/CreatureScreen/0.png"), true, false);
		}), 6.f, false);
		FTimerHandle ExitTimer;
		GetWorld()->GetTimerManager().SetTimer(ExitTimer, FTimerDelegate::CreateWeakLambda(this, []() { FPlatformMisc::RequestExit(false); }), 9.f, false);
	}
}

void UPTCreatureScreenWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnCreatureScreenToggle.Remove(ToggleHandle);
		Owner->OnPanelShouldClose.Remove(PanelCloseHandle);
		Owner->PopUiList(this);
		Owner->SetFullScreenUi(this, false);
		Owner->NotifyPanelClosed(this);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	Super::NativeDestruct();
}

void UPTCreatureScreenWidget::BuildLayout()
{
	using namespace PTCreatureScreenPrivate;
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	const auto MakeText = [this](const FText& Content, EPTFont Face, int32 Size, const FLinearColor& Color, FName Weight = TEXT("SemiBold"))
	{
		UTextBlock* Result = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Result->SetText(Content);
		Result->SetColorAndOpacity(FSlateColor(Color));
		PTUIStyle::SetFont(Result, Face, Size, Weight);
		return Result;
	};
	const auto MakeBox = [this](float Width, float Height, UWidget* Content)
	{
		USizeBox* Result = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		if (Width > 0.f) Result->SetWidthOverride(Width);
		if (Height > 0.f) Result->SetHeightOverride(Height);
		if (Content) Result->AddChild(Content);
		return Result;
	};

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	UBorder* Back = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Back->SetBrushColor(PTUIStyle::Hex(0x0b, 0x0f, 0x1a, 0.98f));
	if (UOverlaySlot* BackPlacement = Root->AddChildToOverlay(Back))
	{
		BackPlacement->SetHorizontalAlignment(HAlign_Fill);
		BackPlacement->SetVerticalAlignment(VAlign_Fill);
	}
	UHorizontalBox* Page = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UOverlaySlot* PagePlacement = Root->AddChildToOverlay(Page))
	{
		PagePlacement->SetHorizontalAlignment(HAlign_Fill);
		PagePlacement->SetVerticalAlignment(VAlign_Fill);
		PagePlacement->SetPadding(FMargin(60.f, 44.f));
	}

	UVerticalBox* TeamColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* TeamPlacement = Page->AddChildToHorizontalBox(MakeBox(380.f, 0.f, TeamColumn)))
	{
		TeamPlacement->SetPadding(FMargin(0.f, 0.f, 28.f, 0.f));
	}
	TeamColumn->AddChildToVerticalBox(MakeText(Text(TEXT("Creature.Title")).ToUpper(), EPTFont::Display, 40, White, TEXT("Bold")));
	CountText = MakeText(FText::GetEmpty(), EPTFont::Mono, 9, PTUIStyle::Label(), TEXT("Bold"));
	if (UVerticalBoxSlot* CountPlacement = TeamColumn->AddChildToVerticalBox(CountText))
	{
		CountPlacement->SetPadding(FMargin(0.f, 0.f, 0.f, 18.f));
	}
	const int32 TeamCapacity = GetDefault<UPTCreatureSettings>()->MaxTeamSize;
	for (int32 Index = 0; Index < TeamCapacity; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(ClearButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetPadding(FMargin(12.f, 9.f));
		Button->SetContent(MakeBox(0.f, 92.f, Frame));
		UHorizontalBox* Card = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Frame->SetContent(Card);
		UBorder* Face = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Face->SetHorizontalAlignment(HAlign_Center);
		Face->SetVerticalAlignment(VAlign_Center);
		UImage* Picture = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Picture->SetDesiredSizeOverride(FVector2D(58.f, 58.f));
		Face->SetContent(Picture);
		if (UHorizontalBoxSlot* FacePlacement = Card->AddChildToHorizontalBox(MakeBox(64.f, 64.f, Face)))
		{
			FacePlacement->SetVerticalAlignment(VAlign_Center);
		}
		UVerticalBox* Words = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		if (UHorizontalBoxSlot* WordsPlacement = Card->AddChildToHorizontalBox(Words))
		{
			WordsPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			WordsPlacement->SetVerticalAlignment(VAlign_Center);
			WordsPlacement->SetPadding(FMargin(12.f, 0.f));
		}
		UTextBlock* CardName = MakeText(FText::GetEmpty(), EPTFont::Text, 13, White, TEXT("Bold"));
		Words->AddChildToVerticalBox(CardName);
		UTextBlock* CardHealth = MakeText(FText::GetEmpty(), EPTFont::Mono, 8, Soft, TEXT("Bold"));
		Words->AddChildToVerticalBox(CardHealth);
		UOverlay* Bar = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		UBorder* BarBack = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		BarBack->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.1f), 4.f));
		Bar->AddChildToOverlay(BarBack);
		UBorder* Fill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Fill->SetBrush(PTUIStyle::Round(PTUIStyle::HealthGreen(), 4.f));
		USizeBox* FillBox = MakeBox(0.f, 7.f, Fill);
		if (UOverlaySlot* FillPlacement = Bar->AddChildToOverlay(FillBox)) FillPlacement->SetHorizontalAlignment(HAlign_Left);
		if (UVerticalBoxSlot* BarPlacement = Words->AddChildToVerticalBox(MakeBox(210.f, 7.f, Bar))) BarPlacement->SetPadding(FMargin(0.f, 5.f, 0.f, 0.f));
		if (UVerticalBoxSlot* ButtonPlacement = TeamColumn->AddChildToVerticalBox(Button)) ButtonPlacement->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
		TeamButtons.Add(Button);
		TeamFrames.Add(Frame);
		TeamPictures.Add(Picture);
		TeamNames.Add(CardName);
		TeamHealthTexts.Add(CardHealth);
		TeamHealthFills.Add(FillBox);
	}

	UBorder* DetailPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	DetailPanel->SetBrush(PTUIStyle::Round(Panel, 24.f, PTUIStyle::Cyan(0.3f), 1.f));
	DetailPanel->SetPadding(FMargin(28.f, 22.f));
	if (UHorizontalBoxSlot* DetailPlacement = Page->AddChildToHorizontalBox(DetailPanel)) DetailPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	DetailPanel->SetContent(Scroll);
	UVerticalBox* Detail = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Scroll->AddChild(Detail);

	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Detail->AddChildToVerticalBox(Header);
	PortraitDisc = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	PortraitDisc->SetHorizontalAlignment(HAlign_Center);
	PortraitDisc->SetVerticalAlignment(VAlign_Center);
	Portrait = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	Portrait->SetDesiredSizeOverride(FVector2D(190.f, 190.f));
	PortraitDisc->SetContent(Portrait);
	Header->AddChildToHorizontalBox(MakeBox(220.f, 220.f, PortraitDisc));
	UVerticalBox* Identity = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* IdentityPlacement = Header->AddChildToHorizontalBox(Identity))
	{
		IdentityPlacement->SetVerticalAlignment(VAlign_Center);
		IdentityPlacement->SetPadding(FMargin(22.f, 0.f));
		IdentityPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	NameText = MakeText(FText::GetEmpty(), EPTFont::Display, 34, White, TEXT("Bold"));
	NicknameText = MakeText(FText::GetEmpty(), EPTFont::Text, 11, Soft);
	TypesText = MakeText(FText::GetEmpty(), EPTFont::Mono, 9, PTUIStyle::Gold(), TEXT("Bold"));
	Identity->AddChildToVerticalBox(NameText);
	Identity->AddChildToVerticalBox(NicknameText);
	Identity->AddChildToVerticalBox(TypesText);
	Header->AddChildToHorizontalBox(PTUIStyle::MakeCloseButton(WidgetTree, CloseButtonIndex, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked)));

	HealthText = MakeText(FText::GetEmpty(), EPTFont::Text, 13, White);
	AttackText = MakeText(FText::GetEmpty(), EPTFont::Text, 13, White);
	DefenseText = MakeText(FText::GetEmpty(), EPTFont::Text, 13, White);
	PotentialText = MakeText(FText::GetEmpty(), EPTFont::Text, 11, Soft);
	for (UTextBlock* Line : { HealthText.Get(), AttackText.Get(), DefenseText.Get(), PotentialText.Get() })
	{
		if (UVerticalBoxSlot* LinePlacement = Detail->AddChildToVerticalBox(Line)) LinePlacement->SetPadding(FMargin(0.f, 7.f));
	}

	GrowthText = MakeText(FText::GetEmpty(), EPTFont::Text, 12, White);
	GrowthReasonText = MakeText(FText::GetEmpty(), EPTFont::Text, 9, PTUIStyle::Label());
	Detail->AddChildToVerticalBox(GrowthText);
	Detail->AddChildToVerticalBox(GrowthReasonText);
	MovesText = MakeText(FText::GetEmpty(), EPTFont::Text, 11, Soft);
	MovesText->SetAutoWrapText(true);
	if (UVerticalBoxSlot* MovesPlacement = Detail->AddChildToVerticalBox(MovesText)) MovesPlacement->SetPadding(FMargin(0.f, 16.f));
	EvolutionText = MakeText(FText::GetEmpty(), EPTFont::Text, 12, White);
	EvolutionReasonText = MakeText(FText::GetEmpty(), EPTFont::Text, 9, PTUIStyle::Label());
	Detail->AddChildToVerticalBox(EvolutionText);
	Detail->AddChildToVerticalBox(EvolutionReasonText);

	UHorizontalBox* Actions = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* ActionsPlacement = Detail->AddChildToVerticalBox(Actions)) ActionsPlacement->SetPadding(FMargin(0.f, 18.f, 0.f, 0.f));
	const auto AddAction = [this, Actions, &MakeText](int32 Index, const TCHAR* Key, TObjectPtr<UPTIndexedButton>& OutButton)
	{
		OutButton = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		OutButton->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		OutButton->SetStyle(PTCreatureScreenPrivate::ClearButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrush(PTUIStyle::Round(PTUIStyle::Gold(), 12.f));
		Frame->SetPadding(FMargin(18.f, 11.f));
		Frame->SetContent(MakeText(PTCreatureScreenPrivate::Text(Key), EPTFont::Text, 11, PTUIStyle::Hex(0x1d, 0x15, 0x00), TEXT("Bold")));
		OutButton->SetContent(Frame);
		if (UHorizontalBoxSlot* ActionPlacement = Actions->AddChildToHorizontalBox(OutButton)) ActionPlacement->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
	};
	AddAction(GrowButtonIndex, TEXT("Creature.Grow"), GrowButton);
	AddAction(EvolveButtonIndex, TEXT("Creature.Evolve"), EvolveButton);
	AddAction(MovesButtonIndex, TEXT("Creature.Moves"), MovesButton);
	AddAction(DepotButtonIndex, TEXT("Creature.OpenDepot"), DepotButton);
	AddAction(RenameButtonIndex, TEXT("Creature.Rename"), RenameButton);
}

void UPTCreatureScreenWidget::AskNickname()
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	FPTCreatureInstance Record;
	int32 Count = 0;
	if (!Owner || !GetSelected(Record, Count))
	{
		return;
	}
	FPTDialogue Box;
	Box.Speaker = PTCreatureScreenPrivate::Text(TEXT("Creature.Rename"));
	Box.Body = PTCreatureScreenPrivate::Text(TEXT("Creature.Rename.Body"));
	Box.bAskText = true;
	Box.TextHint = PTCreatureScreenPrivate::Text(TEXT("Creature.Rename.Hint"));
	Box.Options = { PTCreatureScreenPrivate::Text(TEXT("Creature.Rename.Ok")), PTCreatureScreenPrivate::Text(TEXT("Creature.Rename.Clear")),
		PTCreatureScreenPrivate::Text(TEXT("Creature.Rename.Cancel")) };
	Box.InitialText = Record.Nickname;
	const FGuid Id = Record.InstanceId;
	Owner->OpenDialogue(Box, [WeakOwner = TWeakObjectPtr<APTPlayerController>(Owner), Id](int32 Pick)
	{
		APTPlayerController* PickOwner = WeakOwner.Get();
		if (!PickOwner || Pick > 1)
		{
			return;
		}
		const FString Name = Pick == 1 ? FString() : PickOwner->GetDialogueText().TrimStartAndEnd();
		// The same rule the server checks: letters and single spaces, up to 12 (an empty name takes the nickname off).
		if (!PTStarter::IsValidNickname(Name))
		{
			PickOwner->PushToast(EPTToastKind::Info, FText::GetEmpty(), PTCreatureScreenPrivate::Text(TEXT("Creature.Rename.Bad")));
			return;
		}
		PickOwner->RequestRenameCreature(Id, Name);
	});
}

void UPTCreatureScreenWidget::Toggle()
{
	SetOpen(!bOpen);
}

void UPTCreatureScreenWidget::SetOpen(bool bInOpen)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	UWorld* World = GetWorld();
	if (!Owner || !World || bOpen == bInOpen)
	{
		return;
	}
	bOpen = bInOpen;
	SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	Owner->SetFullScreenUi(this, bOpen);
	if (bOpen)
	{
		Owner->NotifyPanelOpened(this, TEXT("Full"));
		Highlight = 0;
		FPTUiListHandler Handler;
		Handler.Move = [this](int32 Delta) { MoveHighlight(Delta); };
		Handler.Side = [this](int32 Delta) { MoveHighlight(Delta); };
		Handler.Activate = [this]() { HandleClicked(Highlight); };
		Owner->PushUiList(this, MoveTemp(Handler));
		World->GetTimerManager().SetTimer(RefreshTimer, this, &ThisClass::Refresh, 0.3f, true, 0.f);
	}
	else
	{
		Owner->NotifyPanelClosed(this);
		Owner->PopUiList(this);
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
}

void UPTCreatureScreenWidget::HandlePanelShouldClose(const UObject* Panel)
{
	if (Panel == this && bOpen)
	{
		SetOpen(false);
	}
}

bool UPTCreatureScreenWidget::GetSelected(FPTCreatureInstance& OutRecord, int32& OutCount) const
{
	const APTPlayerState* PS = GetOwningPlayer() ? GetOwningPlayer()->GetPlayerState<APTPlayerState>() : nullptr;
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	const TArray<FPTCreatureInstance> Records = Team ? Team->GetRecords() : TArray<FPTCreatureInstance>();
	OutCount = Records.Num();
	const FPTCreatureInstance* Found = SelectedId.IsValid() ? Records.FindByPredicate([this](const FPTCreatureInstance& Record) { return Record.InstanceId == SelectedId; }) : nullptr;
	if (!Found && Records.Num() > 0) Found = &Records[0];
	if (Found) OutRecord = *Found;
	return Found != nullptr;
}

void UPTCreatureScreenWidget::Refresh()
{
	if (const APTPlayerController* DepotOwner = Cast<APTPlayerController>(GetOwningPlayer()); DepotOwner && DepotButton)
	{
		DepotButton->SetVisibility(DepotOwner->IsCreatureDepot() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	using namespace PTCreatureScreenPrivate;
	const APTPlayerState* PS = GetOwningPlayer() ? GetOwningPlayer()->GetPlayerState<APTPlayerState>() : nullptr;
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	if (!PS || !Team || !Catalog || !CountText)
	{
		return;
	}
	const TArray<FPTCreatureInstance> Records = Team->GetRecords();
	CountText->SetText(TeamCountLine(Records.Num(), Team->GetCapacity()));
	TArray<int32> MissingSpecies;
	for (const FPTCreatureInstance& Record : Records)
	{
		if (!Catalog->FindLoadedSpecies(Record.SpeciesId)) MissingSpecies.AddUnique(Record.SpeciesId);
	}
	if (MissingSpecies.Num() > 0)
	{
		SpeciesHandle = Catalog->RequestSpecies(MissingSpecies, [WeakThis = TWeakObjectPtr<ThisClass>(this)]()
		{
			if (ThisClass* Self = WeakThis.Get(); Self && Self->bOpen) Self->Refresh();
		});
	}
	for (int32 Index = 0; Index < TeamButtons.Num(); ++Index)
	{
		const bool bShown = Records.IsValidIndex(Index);
		TeamButtons[Index]->SetVisibility(bShown ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (!bShown) continue;
		const FPTCreatureInstance& Record = Records[Index];
		const UPTSpeciesData* Species = Catalog->FindLoadedSpecies(Record.SpeciesId);
		const FGameplayTag FirstType = Species && !Species->Types.IsEmpty() ? Species->Types.First() : FGameplayTag();
		const FColor* TypeColor = GetDefault<UPTCombatSettings>()->TypeColors.Find(FirstType);
		TeamFrames[Index]->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x12, 0x1a, 0x32, 0.9f), 16.f,
			Record.InstanceId == SelectedId ? PTUIStyle::Gold() : PTUIStyle::Cyan(0.18f), Record.InstanceId == SelectedId ? 2.f : 1.f));
		TeamNames[Index]->SetText(!Record.Nickname.IsEmpty() ? FText::FromString(Record.Nickname) : Species ? Species->GetDisplayName() : Text(TEXT("Capture.Creature")));
		const FStats Stats = Species ? ComputeStats(*Species, Record, PS->GetTrainerLevel()) : FStats();
		TeamHealthTexts[Index]->SetText(HealthLine(Stats.CurrentHealth, Stats.MaximumHealth));
		TeamHealthFills[Index]->SetWidthOverride(210.f * (Stats.MaximumHealth > 0.f ? Stats.CurrentHealth / Stats.MaximumHealth : 0.f));
		UTexture2D* Icon = PTCreatureArt::Get(Record.SpeciesId, Species, EPTCreatureArt::Icon);
		PTUIStyle::SetPictureFit(TeamPictures[Index], Icon, 58.f);
		TeamPictures[Index]->SetVisibility(Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (UBorder* Face = Cast<UBorder>(TeamPictures[Index]->GetParent()))
		{
			Face->SetBrush(PTUIStyle::Round(TypeColor ? FLinearColor::FromSRGBColor(*TypeColor) : PTUIStyle::Label(), 32.f));
		}
	}

	FPTCreatureInstance Record;
	int32 TeamCount = 0;
	if (!GetSelected(Record, TeamCount))
	{
		NameText->SetText(Text(TEXT("Moves.NoCreature")));
		return;
	}
	SelectedId = Record.InstanceId;
	const UPTSpeciesData* Species = Catalog->FindLoadedSpecies(Record.SpeciesId);
	if (!Species) return;
	NameText->SetText(Species->GetDisplayName().ToUpper());
	NicknameText->SetText(Record.Nickname.IsEmpty() ? Text(TEXT("Creature.Nickname.None"))
		: FText::Format(Text(TEXT("Creature.Nickname.ReadOnly")), FText::FromString(Record.Nickname)));
	TArray<FText> TypeNames;
	for (const FGameplayTag& Type : Species->Types) TypeNames.Add(FText::FromStringTable(PTUIStringTables::UI, Type.GetTagName().ToString()));
	TypesText->SetText(FText::Join(FText::FromString(TEXT(" · ")), TypeNames).ToUpper());
	const FGameplayTag FirstType = Species->Types.IsEmpty() ? FGameplayTag() : Species->Types.First();
	const FColor* TypeColor = GetDefault<UPTCombatSettings>()->TypeColors.Find(FirstType);
	PortraitDisc->SetBrush(PTUIStyle::Round(TypeColor ? FLinearColor::FromSRGBColor(*TypeColor) : PTUIStyle::Label(), 110.f));
	UTexture2D* PortraitTexture = PTCreatureArt::Get(Record.SpeciesId, Species, EPTCreatureArt::Portrait);
	PTUIStyle::SetPictureFit(Portrait, PortraitTexture, 190.f); // its own proportions in the 190 px disc
	Portrait->SetVisibility(PortraitTexture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	const FStats Stats = ComputeStats(*Species, Record, PS->GetTrainerLevel());
	HealthText->SetText(HealthLine(Stats.CurrentHealth, Stats.MaximumHealth));
	AttackText->SetText(StatLine(Text(TEXT("Creature.Attack")), Stats.Attack));
	DefenseText->SetText(StatLine(Text(TEXT("Creature.Defense")), Stats.Defense));
	FFormatNamedArguments PotentialArgs;
	PotentialArgs.Add(TEXT("Health"), PotentialName(Record.GetPotential(EPTPotentialStat::Health)));
	PotentialArgs.Add(TEXT("Attack"), PotentialName(Record.GetPotential(EPTPotentialStat::Attack)));
	PotentialArgs.Add(TEXT("Defense"), PotentialName(Record.GetPotential(EPTPotentialStat::Defense)));
	PotentialText->SetText(FText::Format(Text(TEXT("Creature.Potential.Line")), PotentialArgs));

	const UPTGrowthSettings* GrowthSettings = GetDefault<UPTGrowthSettings>();
	const int32 Element = PTGrowth::ElementIndex(Species->Types, GrowthSettings->ElementOrder);
	const int32 Cost = PTGrowth::CostOfNextStep(Record.GrowthStep, *GrowthSettings);
	const int32 Tier = PTGrowth::BandOf(static_cast<int32>(Record.GrowthStep) + 1, GrowthSettings->StepsPerBand);
	const int32 CubeId = Element != INDEX_NONE ? PTGrowth::CubeItemId(Element, Tier, GrowthSettings->FirstCubeItemId) : 0;
	const UPTInventoryComponent* Inventory = PS->GetInventory();
	const int32 Held = Inventory ? Inventory->CountCarried(CubeId) : 0;
	const UPTItemSubsystem* Items = UPTItemSubsystem::Get(this);
	const FPTItemDefinition* Cube = Items ? Items->FindItem(CubeId) : nullptr;
	GrowthText->SetText(GrowthLine(Record.GrowthStep, GrowthSettings->MaxSteps, Cost, Held, Cube ? Cube->GetDisplayName() : FText::AsNumber(CubeId)));
	const EPTGrowthCheck GrowthCheck = PTGrowth::Check(true, Record.GrowthStep, GrowthSettings->MaxSteps, Held, Cost);
	GrowButton->SetIsEnabled(GrowthCheck == EPTGrowthCheck::Ok);
	GrowthReasonText->SetText(GrowthCheck == EPTGrowthCheck::AtMaximum ? Text(TEXT("Creature.Growth.Maximum"))
		: GrowthCheck == EPTGrowthCheck::NotEnoughCubes ? Text(TEXT("Creature.Growth.Cubes")) : FText::GetEmpty());

	TArray<int32> MissingMoves;
	for (const FPTSpeciesMove& Known : Species->Moves) if (!Catalog->FindLoadedMove(Known.MoveId)) MissingMoves.AddUnique(Known.MoveId);
	for (uint16 Taught : Record.TaughtMoves) if (!Catalog->FindLoadedMove(Taught)) MissingMoves.AddUnique(Taught);
	if (MissingMoves.Num() > 0)
	{
		MovesHandle = Catalog->RequestMoves(MissingMoves, [WeakThis = TWeakObjectPtr<ThisClass>(this)]()
		{
			if (ThisClass* Self = WeakThis.Get(); Self && Self->bOpen) Self->Refresh();
		});
	}
	TArray<FText> MoveLines;
	int32 GrowthOrder = 0;
	for (const FPTSpeciesMove& Known : Species->Moves)
	{
		int32 EquippedPosition = 0;
		for (int32 Position = 0; Position < UPTMoveUpgradeSettings::NumEquippedSlots(); ++Position)
		{
			if (Record.EquippedMoves[Position] == Known.MoveId) EquippedPosition = Position + 1;
		}
		const int32 UnlockStep = Known.bStarting || !GrowthSettings->MoveUnlockSteps.IsValidIndex(GrowthOrder) ? 0 : GrowthSettings->MoveUnlockSteps[GrowthOrder++];
		const UPTMoveData* Move = Catalog->FindLoadedMove(Known.MoveId);
		MoveLines.Add(MoveLine(Move ? Move->GetDisplayName() : Text(TEXT("Creature.Move.Unknown")), PTMoveUpgrades::GetLevel(Record, Known.MoveId),
			EquippedPosition, Known.MinTrainerLevel, UnlockStep, false));
	}
	for (uint16 Taught : Record.TaughtMoves)
	{
		if (Species->Moves.ContainsByPredicate([Taught](const FPTSpeciesMove& Known) { return Known.MoveId == Taught; })) continue;
		int32 EquippedPosition = 0;
		for (int32 Position = 0; Position < UPTMoveUpgradeSettings::NumEquippedSlots(); ++Position)
		{
			if (Record.EquippedMoves[Position] == Taught) EquippedPosition = Position + 1;
		}
		const UPTMoveData* Move = Catalog->FindLoadedMove(Taught);
		MoveLines.Add(MoveLine(Move ? Move->GetDisplayName() : Text(TEXT("Creature.Move.Unknown")), PTMoveUpgrades::GetLevel(Record, Taught), EquippedPosition, 1, 0, true));
	}
	MovesText->SetText(FText::Format(Text(TEXT("Creature.Moves.Line")), FText::Join(FText::FromString(TEXT("\n")), MoveLines)));

	EvolutionItemId.Invalidate();
	const FPTEvolution* Evolution = Species->Evolutions.Num() > 0 ? &Species->Evolutions[0] : nullptr;
	if (Evolution && !Catalog->FindLoadedSpecies(Evolution->ToSpeciesId))
	{
		SpeciesHandle = Catalog->RequestSpecies({ static_cast<int32>(Evolution->ToSpeciesId) }, [WeakThis = TWeakObjectPtr<ThisClass>(this)]()
		{
			if (ThisClass* Self = WeakThis.Get(); Self && Self->bOpen) Self->Refresh();
		});
	}
	const UPTSpeciesData* Target = Evolution ? Catalog->FindLoadedSpecies(Evolution->ToSpeciesId) : nullptr;
	if (!Evolution)
	{
		EvolutionText->SetText(Text(TEXT("Creature.Evolution.Final")));
		EvolutionReasonText->SetText(FText::GetEmpty());
		EvolveButton->SetVisibility(ESlateVisibility::Collapsed);
	}
	else
	{
		const FPTItemDefinition* RequiredItem = Items && Evolution->RequiredItemId > 0 ? Items->FindItem(Evolution->RequiredItemId) : nullptr;
		bool bHasItem = Evolution->RequiredItemId == 0;
		if (Inventory && Evolution->RequiredItemId > 0)
		{
			for (const FPTItemInstance& Item : Inventory->GetItems())
			{
				if (Item.ItemId == Evolution->RequiredItemId && (Item.Location.Kind == EPTContainerKind::Bag || Item.Location.Kind == EPTContainerKind::Backpack))
				{
					bHasItem = true;
					EvolutionItemId = Item.InstanceId;
					break;
				}
			}
		}
		const int32 RequiredGrowth = Target && GrowthSettings->bEvolutionNeedsGrowth
			? (GrowthSettings->EvolveSteps.IsValidIndex(GetDefault<UPTDexSettings>()->GetStage(Target->SpeciesId) - 2)
				? GrowthSettings->EvolveSteps[GetDefault<UPTDexSettings>()->GetStage(Target->SpeciesId) - 2] : 0) : 0;
		const bool bReady = PS->GetTrainerLevel() >= Evolution->MinTrainerLevel && bHasItem && Record.GrowthStep >= RequiredGrowth;
		EvolutionText->SetText(FText::Format(Text(TEXT("Creature.Evolution.Target")), Target ? Target->GetDisplayName() : Text(TEXT("Capture.Creature"))));
		EvolutionReasonText->SetText(EvolutionLine(Evolution->MinTrainerLevel, PS->GetTrainerLevel(),
			RequiredItem ? RequiredItem->GetDisplayName() : FText::GetEmpty(), bHasItem, RequiredGrowth, Record.GrowthStep));
		EvolveButton->SetVisibility(ESlateVisibility::Visible);
		EvolveButton->SetIsEnabled(bReady);
	}
	PaintHighlight();
}

void UPTCreatureScreenWidget::HandleClicked(int32 Index)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner || !bOpen) return;
	if (TeamButtons.IsValidIndex(Index))
	{
		const APTPlayerState* PS = Owner->GetPlayerState<APTPlayerState>();
		const TArray<FPTCreatureInstance> Records = PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->GetRecords() : TArray<FPTCreatureInstance>();
		if (Records.IsValidIndex(Index)) SelectedId = Records[Index].InstanceId;
		Highlight = Index;
	}
	else if (Index == GrowButtonIndex && GrowButton->GetIsEnabled()) Owner->RequestGrowCreature(SelectedId);
	else if (Index == EvolveButtonIndex && EvolveButton->GetIsEnabled()) Owner->RequestEvolve(EvolutionItemId, SelectedId);
	else if (Index == RenameButtonIndex) AskNickname();
	else if (Index == DepotButtonIndex)
	{
		// Only at a depot point (the button is hidden elsewhere, and the depot's screen checks again).
		SetOpen(false);
		Owner->OnCreatureDepotOpen.Broadcast();
	}
	else if (Index == MovesButtonIndex)
	{
		SetOpen(false);
		Owner->OpenMovesFor(SelectedId); // the creature chosen here, even one in its ball (F12 of 18/10)
		return;
	}
	else if (Index == CloseButtonIndex)
	{
		SetOpen(false);
		return;
	}
	Refresh();
}

void UPTCreatureScreenWidget::MoveHighlight(int32 Delta)
{
	const APTPlayerState* PS = GetOwningPlayer() ? GetOwningPlayer()->GetPlayerState<APTPlayerState>() : nullptr;
	const int32 TeamCount = PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->Num() : 0;
	TArray<int32> Targets;
	for (int32 Index = 0; Index < TeamCount; ++Index) Targets.Add(Index);
	if (GrowButton && GrowButton->GetVisibility() != ESlateVisibility::Collapsed) Targets.Add(GrowButtonIndex);
	if (EvolveButton && EvolveButton->GetVisibility() != ESlateVisibility::Collapsed) Targets.Add(EvolveButtonIndex);
	Targets.Add(MovesButtonIndex);
	Targets.Add(RenameButtonIndex);
	Targets.Add(CloseButtonIndex);
	const int32 Current = FMath::Max(Targets.IndexOfByKey(Highlight), 0);
	if (Targets.Num() > 0) Highlight = Targets[((Current + Delta) % Targets.Num() + Targets.Num()) % Targets.Num()];
	PaintHighlight();
}

void UPTCreatureScreenWidget::PaintHighlight()
{
	for (int32 Index = 0; Index < TeamFrames.Num(); ++Index)
	{
		if (TeamFrames[Index]) TeamFrames[Index]->SetRenderOpacity(Highlight == Index ? 1.f : 0.86f);
	}
}
