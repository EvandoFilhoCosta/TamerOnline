// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTDexScanWidget.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTCombatSettings.h"
#include "Combat/PTTypeChart.h"
#include "Common/PTIndexedButton.h"
#include "Creatures/PTCapture.h"
#include "Creatures/PTCreatureArt.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTCreatureVisualComponent.h"
#include "Creatures/PTDexComponent.h"
#include "Creatures/PTDexWidget.h"
#include "Creatures/PTSpeciesData.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTItemCatalog.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "EngineUtils.h"

namespace PTDexScanPrivate
{
	FText Text(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}

	FButtonStyle Clear()
	{
		FButtonStyle Style;
		const FSlateBrush None = PTUIStyle::Round(FLinearColor::Transparent, 10.f);
		Style.SetNormal(None);
		Style.SetHovered(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.06f), 10.f));
		Style.SetPressed(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.1f), 10.f));
		Style.SetNormalPadding(FMargin(0.f));
		Style.SetPressedPadding(FMargin(0.f));
		return Style;
	}

	FLinearColor TypeColor(const FGameplayTag& Type)
	{
		const FColor* Found = GetDefault<UPTCombatSettings>()->TypeColors.Find(Type);
		return Found ? FLinearColor::FromSRGBColor(*Found) : PTUIStyle::Label();
	}

	const FLinearColor Red = PTUIStyle::Hex(0xc0, 0x28, 0x3a);
	const FLinearColor Soft = PTUIStyle::Hex(0xc7, 0xd2, 0xec);
}

float UPTDexScanWidget::StatFill(float Value, float Strongest)
{
	return Strongest > 0.f ? FMath::Clamp(Value / Strongest, 0.f, 1.f) : 0.f;
}

FText UPTDexScanWidget::PercentText(float Chance)
{
	FNumberFormattingOptions Whole;
	Whole.MaximumFractionalDigits = 0;
	return FText::AsPercent(FMath::Clamp(Chance, 0.f, 1.f), &Whole);
}

void UPTDexScanWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTDexScanWidget::BuildLayout()
{
	using namespace PTDexScanPrivate;
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(560.f);
	if (UOverlaySlot* SizePlacement = Root->AddChildToOverlay(Size))
	{
		SizePlacement->SetHorizontalAlignment(HAlign_Right);
		SizePlacement->SetVerticalAlignment(VAlign_Top);
		SizePlacement->SetPadding(FMargin(0.f, 60.f, 40.f, 0.f));
	}
	// The canvas's window: a red top band over a dark glass body, a dark red edge.
	UBorder* Window = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Window->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.97f), 28.f, PTUIStyle::Hex(0x8a, 0x14, 0x24), 3.f));
	Window->SetPadding(FMargin(0.f));
	Size->SetContent(Window);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Window->SetContent(Column);

	const auto MakeText = [this](const FText& Value, EPTFont Font, int32 Points, const FLinearColor& Color, FName Weight = TEXT("SemiBold"))
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Value);
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetAutoWrapText(true);
		PTUIStyle::SetFont(Block, Font, Points, Weight);
		return Block;
	};

	// Top band: BESTIÁRIO, the number, the close X.
	UBorder* Band = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Band->SetBrush(PTUIStyle::Round(Red, 26.f));
	Band->SetPadding(FMargin(26.f, 16.f, 16.f, 16.f));
	Column->AddChildToVerticalBox(Band);
	UHorizontalBox* BandRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Band->SetContent(BandRow);
	UVerticalBox* Titles = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Titles->AddChildToVerticalBox(MakeText(Text(TEXT("DexScan.Title")), EPTFont::Display, 22, FLinearColor::White, TEXT("Bold")));
	Number = MakeText(FText::GetEmpty(), EPTFont::Mono, 9, FLinearColor(1.f, 1.f, 1.f, 0.8f), TEXT("Bold"));
	Titles->AddChildToVerticalBox(Number);
	if (UHorizontalBoxSlot* TitlesPlacement = BandRow->AddChildToHorizontalBox(Titles))
	{
		TitlesPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TitlesPlacement->SetVerticalAlignment(VAlign_Center);
	}
	BandRow->AddChildToHorizontalBox(PTUIStyle::MakeCloseButton(WidgetTree, CloseButtonIndex, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked)));

	// The creature: its picture on a disc of its type's colour, its name and its types.
	UHorizontalBox* Identity = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* IdentityPlacement = Column->AddChildToVerticalBox(Identity))
	{
		IdentityPlacement->SetPadding(FMargin(26.f, 20.f, 26.f, 8.f));
	}
	PortraitDisc = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	PortraitDisc->SetBrush(PTUIStyle::Round(PTUIStyle::Label(), 60.f));
	PortraitDisc->SetHorizontalAlignment(HAlign_Center);
	PortraitDisc->SetVerticalAlignment(VAlign_Center);
	Portrait = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	PortraitDisc->SetContent(Portrait);
	USizeBox* DiscSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	DiscSize->SetWidthOverride(120.f);
	DiscSize->SetHeightOverride(120.f);
	DiscSize->SetContent(PortraitDisc);
	Identity->AddChildToHorizontalBox(DiscSize);
	UVerticalBox* Naming = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Name = MakeText(FText::GetEmpty(), EPTFont::Display, 30, FLinearColor::White, TEXT("Bold"));
	Types = MakeText(FText::GetEmpty(), EPTFont::Mono, 10, PTUIStyle::Gold(), TEXT("Bold"));
	Naming->AddChildToVerticalBox(Name);
	Naming->AddChildToVerticalBox(Types);
	if (UHorizontalBoxSlot* NamingPlacement = Identity->AddChildToHorizontalBox(Naming))
	{
		NamingPlacement->SetPadding(FMargin(20.f, 0.f, 0.f, 0.f));
		NamingPlacement->SetVerticalAlignment(VAlign_Center);
		NamingPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	// The tabs.
	UHorizontalBox* TabRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* TabPlacement = Column->AddChildToVerticalBox(TabRow))
	{
		TabPlacement->SetPadding(FMargin(22.f, 8.f, 22.f, 6.f));
	}
	const TCHAR* TabKeys[NumTabs] = { TEXT("DexScan.Tab.Info"), TEXT("DexScan.Tab.Combat"), TEXT("DexScan.Tab.Capture") };
	for (int32 Index = 0; Index < NumTabs; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(Clear());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrush(PTUIStyle::Round(FLinearColor::Transparent, 10.f));
		Frame->SetPadding(FMargin(8.f, 8.f));
		Frame->SetHorizontalAlignment(HAlign_Center);
		Frame->SetContent(MakeText(Text(TabKeys[Index]), EPTFont::Text, 14, FLinearColor::White));
		Button->SetContent(Frame);
		if (UHorizontalBoxSlot* ButtonPlacement = TabRow->AddChildToHorizontalBox(Button))
		{
			ButtonPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			ButtonPlacement->SetPadding(FMargin(4.f, 0.f));
		}
		TabButtons.Add(Button);
		TabFrames.Add(Frame);
	}

	// What the tab shows (made again when the tab or the creature changes).
	Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	USizeBox* ContentSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ContentSize->SetMinDesiredHeight(380.f);
	ContentSize->SetContent(Content);
	if (UVerticalBoxSlot* ContentPlacement = Column->AddChildToVerticalBox(ContentSize))
	{
		ContentPlacement->SetPadding(FMargin(30.f, 10.f, 30.f, 10.f));
	}

	// The way to the full index.
	UPTIndexedButton* Full = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
	Full->Setup(FullButtonIndex, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
	Full->SetStyle(Clear());
	UBorder* FullFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	FullFrame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.06f), 14.f, FLinearColor(1.f, 1.f, 1.f, 0.14f), 1.f));
	FullFrame->SetPadding(FMargin(14.f, 12.f));
	FullFrame->SetHorizontalAlignment(HAlign_Center);
	FullFrame->SetContent(MakeText(Text(TEXT("DexScan.OpenFull")), EPTFont::Text, 13, FLinearColor::White));
	Full->SetContent(FullFrame);
	if (UVerticalBoxSlot* FullPlacement = Column->AddChildToVerticalBox(Full))
	{
		FullPlacement->SetPadding(FMargin(26.f, 6.f, 26.f, 22.f));
	}
}

void UPTDexScanWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		ScanHandle = Owner->OnDexScan.AddUObject(this, &ThisClass::HandleScan);
		CloseHandle = Owner->OnPanelShouldClose.AddUObject(this, &ThisClass::HandlePanelShouldClose);
	}
	// -PTDexScanPreview: the window for the nearest creature, then a picture (Saved/Screenshots/TamerOnline_Local/DexScan).
	if (FParse::Param(FCommandLine::Get(), TEXT("PTDexScanPreview")) && GetWorld())
	{
		float ShotSeconds = 9.f;
		FParse::Value(FCommandLine::Get(), TEXT("PTPreviewSeconds="), ShotSeconds);
		FTimerHandle OpenTimer;
		GetWorld()->GetTimerManager().SetTimer(OpenTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { SetOpen(true); }), 4.f, false);
		FTimerHandle ShotTimer;
		GetWorld()->GetTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateWeakLambda(this, []()
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/TamerOnline_Local/DexScan/0.png"), true, false);
		}), ShotSeconds, false);
		FTimerHandle ExitTimer;
		GetWorld()->GetTimerManager().SetTimer(ExitTimer, FTimerDelegate::CreateWeakLambda(this, []() { FPlatformMisc::RequestExit(false); }), ShotSeconds + 3.f, false);
	}
}

void UPTDexScanWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnDexScan.Remove(ScanHandle);
		Owner->OnPanelShouldClose.Remove(CloseHandle);
		if (bOpen)
		{
			Owner->NotifyPanelClosed(this);
			Owner->PopUiList(this);
		}
	}
	Super::NativeDestruct();
}

void UPTDexScanWidget::HandleScan()
{
	SetOpen(true);
	Refresh();
}

void UPTDexScanWidget::HandlePanelShouldClose(const UObject* Panel)
{
	if (Panel == this)
	{
		SetOpen(false);
	}
}

void UPTDexScanWidget::SetOpen(bool bInOpen)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	UWorld* World = GetWorld();
	if (!Owner || !World || bOpen == bInOpen)
	{
		return;
	}
	bOpen = bInOpen;
	SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (bOpen)
	{
		Owner->NotifyPanelOpened(this, TEXT("Side"));
		FPTUiListHandler Handler;
		Handler.Side = [this](int32 Delta) { Tab = (Tab + Delta + NumTabs) % NumTabs; Refresh(); };
		Handler.Move = [this](int32 Delta) { Tab = (Tab + Delta + NumTabs) % NumTabs; Refresh(); };
		Handler.Page = [this](int32 Delta) { Tab = (Tab + Delta + NumTabs) % NumTabs; Refresh(); };
		Handler.Activate = [this]() { HandleClicked(FullButtonIndex); };
		Owner->PushUiList(this, MoveTemp(Handler));
		ShownTab = INDEX_NONE;
		World->GetTimerManager().SetTimer(RefreshTimer, this, &ThisClass::Refresh, 0.3f, true, 0.f);
	}
	else
	{
		Owner->NotifyPanelClosed(this);
		Owner->PopUiList(this);
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
}

void UPTDexScanWidget::HandleClicked(int32 Index)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (Index >= 0 && Index < NumTabs)
	{
		Tab = Index;
		Refresh();
	}
	else if (Index == CloseButtonIndex)
	{
		SetOpen(false);
	}
	else if (Index == FullButtonIndex && Owner)
	{
		SetOpen(false);
		Owner->OnDexToggle.Broadcast();
	}
}

void UPTDexScanWidget::Refresh()
{
	using namespace PTDexScanPrivate;
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	APTCreatureCharacter* Subject = Owner ? Owner->GetScanSubject() : nullptr;
	if (!Subject && FParse::Param(FCommandLine::Get(), TEXT("PTDexScanPreview")) && GetWorld())
	{
		// The preview: the nearest creature that is not the player's own.
		const APawn* Viewer = GetOwningPlayerPawn();
		float Best = TNumericLimits<float>::Max();
		for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It && Viewer; ++It)
		{
			const float Distance = FVector::DistSquared(It->GetActorLocation(), Viewer->GetActorLocation());
			if (!It->IsPartner() && Distance < Best)
			{
				Best = Distance;
				Subject = *It;
			}
		}
	}
	const UPTSpeciesData* Species = Subject && Subject->GetVisual() ? Subject->GetVisual()->GetShownSpecies() : nullptr;
	if (!bOpen || !Species)
	{
		return;
	}
	for (int32 Index = 0; Index < TabFrames.Num(); ++Index)
	{
		TabFrames[Index]->SetBrush(PTUIStyle::Round(Index == Tab ? FLinearColor(1.f, 1.f, 1.f, 0.1f) : FLinearColor::Transparent, 10.f));
	}
	if (Species->SpeciesId == ShownSpeciesId && Tab == ShownTab)
	{
		return; // nothing new to draw
	}
	ShownSpeciesId = Species->SpeciesId;
	ShownTab = Tab;
	Number->SetText(FText::Format(Text(TEXT("DexScan.Number")), FText::FromString(UPTDexWidget::NumberText(Species->SpeciesId))));
	Name->SetText(Species->GetDisplayName().ToUpper());
	TArray<FText> TypeNames;
	FGameplayTag First;
	for (const FGameplayTag& Type : Species->Types)
	{
		First = First.IsValid() ? First : Type;
		TypeNames.Add(FText::FromStringTable(PTUIStringTables::UI, Type.GetTagName().ToString()).ToUpper());
	}
	Types->SetText(FText::Join(FText::FromString(TEXT("  ·  ")), TypeNames));
	PortraitDisc->SetBrush(PTUIStyle::Round(TypeColor(First), 60.f));
	UTexture2D* Picture = PTCreatureArt::Get(Species->SpeciesId, Species, EPTCreatureArt::Portrait);
	PTUIStyle::SetPictureFit(Portrait, Picture, 108.f);
	Portrait->SetVisibility(Picture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	ShowTab(*Species, Species->SpeciesId);
	if (!Picture)
	{
		ShownSpeciesId = 0; // the picture is still loading: ask again at the next refresh
	}
}

FString UPTDexScanWidget::RarityKey(float CatchRate)
{
	return CatchRate >= 0.45f ? TEXT("DexScan.Rarity.Common") : CatchRate >= 0.25f ? TEXT("DexScan.Rarity.Uncommon") : TEXT("DexScan.Rarity.Rare");
}

void UPTDexScanWidget::ShowTab(const UPTSpeciesData& Species, int32 SpeciesId)
{
	using namespace PTDexScanPrivate;
	Content->ClearChildren();
	const auto Line = [this](const FText& Value, int32 Points, const FLinearColor& Color, float Top = 6.f, FName Weight = TEXT("SemiBold"))
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Value);
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetAutoWrapText(true);
		PTUIStyle::SetFont(Block, Points <= 10 ? EPTFont::Mono : EPTFont::Text, Points, Weight);
		if (UVerticalBoxSlot* Placement = Content->AddChildToVerticalBox(Block))
		{
			Placement->SetPadding(FMargin(0.f, Top, 0.f, 0.f));
		}
	};
	const APTPlayerState* PS = GetOwningPlayer() ? GetOwningPlayer()->GetPlayerState<APTPlayerState>() : nullptr;
	if (Tab == 0)
	{
		// What it is, its line of the index and its size (night item 35, screen 5.2).
		Line(Species.GetKindText(), 10, PTUIStyle::Label(), 4.f, TEXT("Bold"));
		Line(Species.GetDescription(), 12, FLinearColor::White, 4.f, TEXT("Regular"));
		FNumberFormattingOptions OneDecimal;
		OneDecimal.MinimumFractionalDigits = 1;
		OneDecimal.MaximumFractionalDigits = 1;
		Line(FText::Format(Text(TEXT("DexScan.Facts")), FText::AsNumber(Species.HeightMeters, &OneDecimal), FText::AsNumber(Species.WeightKg, &OneDecimal),
			Text(*RarityKey(Species.CatchRate))), 10, PTUIStyle::Hex(0xc7, 0xd2, 0xec), 8.f);
		TArray<FText> Places;
		for (const FString& PlaceKey : GetDefault<UPTDexSettings>()->FindPlaces(SpeciesId))
		{
			Places.Add(FText::FromStringTable(PTGameplayStringTables::World, PlaceKey));
		}
		Line(Text(TEXT("DexScan.Where")), 10, PTUIStyle::Label(), 14.f, TEXT("Bold"));
		Line(UPTDexWidget::WhereLines(Places, Text(TEXT("Dex.Where.None"))), 14, FLinearColor::White);
		Line(Text(TEXT("DexScan.Command")), 10, PTUIStyle::Label(), 18.f, TEXT("Bold"));
		Line(FText::Format(Text(TEXT("DexScan.CommandLevel")), FText::AsNumber(Species.MinTrainerLevel)), 14, FLinearColor::White);
	}
	else if (Tab == 1)
	{
		TArray<FText> Weak;
		TArray<FText> Resists;
		if (UPTCombatDataSubsystem* Combat = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPTCombatDataSubsystem>() : nullptr)
		{
			for (const FGameplayTag& Type : UPTDexWidget::WeakTypes(Combat->GetTypeChart(), Species.Types, PTTags::GetAllTypeTags()))
			{
				Weak.Add(FText::FromStringTable(PTUIStringTables::UI, Type.GetTagName().ToString()));
			}
			for (const FGameplayTag& Type : UPTDexWidget::ResistTypes(Combat->GetTypeChart(), Species.Types, PTTags::GetAllTypeTags()))
			{
				Resists.Add(FText::FromStringTable(PTUIStringTables::UI, Type.GetTagName().ToString()));
			}
		}
		Line(Text(TEXT("DexScan.Weak")), 10, PTUIStyle::Label(), 4.f, TEXT("Bold"));
		Line(Weak.Num() > 0 ? FText::Join(FText::FromString(TEXT(", ")), Weak) : Text(TEXT("Dex.Weak.None")), 14, PTUIStyle::Hex(0xff, 0x8a, 0x7a));
		Line(Text(TEXT("DexScan.Resists")), 10, PTUIStyle::Label(), 12.f, TEXT("Bold"));
		Line(Resists.Num() > 0 ? FText::Join(FText::FromString(TEXT(", ")), Resists) : Text(TEXT("Dex.Resists.None")), 14, PTUIStyle::Hex(0x8f, 0xe3, 0xb0));
		Line(Text(TEXT("DexScan.Stats")), 10, PTUIStyle::Label(), 18.f, TEXT("Bold"));
		const FPTSpeciesBaseStats& Base = Species.BaseStats;
		const TPair<const TCHAR*, float> Stats[] = { { TEXT("DexScan.Stat.Health"), Base.MaxHealth }, { TEXT("DexScan.Stat.Attack"), Base.Attack },
			{ TEXT("DexScan.Stat.Defense"), Base.Defense }, { TEXT("DexScan.Stat.SpAttack"), Base.SpAttack }, { TEXT("DexScan.Stat.SpDefense"), Base.SpDefense },
			{ TEXT("DexScan.Stat.Speed"), Base.Speed } };
		float Strongest = 0.f;
		for (const TPair<const TCHAR*, float>& Stat : Stats)
		{
			Strongest = FMath::Max(Strongest, Stat.Value);
		}
		for (const TPair<const TCHAR*, float>& Stat : Stats)
		{
			// A row: the name, a bar against the strongest of the six, the number.
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Label->SetText(Text(Stat.Key));
			Label->SetColorAndOpacity(FSlateColor(Soft));
			PTUIStyle::SetFont(Label, EPTFont::Text, 13);
			USizeBox* LabelSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			LabelSize->SetWidthOverride(110.f);
			LabelSize->SetContent(Label);
			Row->AddChildToHorizontalBox(LabelSize);
			UBorder* Track = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			Track->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.1f), 4.f));
			Track->SetPadding(FMargin(0.f));
			Track->SetHorizontalAlignment(HAlign_Left);
			USizeBox* Fill = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			Fill->SetWidthOverride(260.f * StatFill(Stat.Value, Strongest));
			Fill->SetHeightOverride(8.f);
			UBorder* FillColor = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			FillColor->SetBrush(PTUIStyle::Round(PTUIStyle::Cyan(), 4.f));
			Fill->SetContent(FillColor);
			Track->SetContent(Fill);
			USizeBox* TrackSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			TrackSize->SetWidthOverride(260.f);
			TrackSize->SetHeightOverride(8.f);
			TrackSize->SetContent(Track);
			if (UHorizontalBoxSlot* TrackPlacement = Row->AddChildToHorizontalBox(TrackSize))
			{
				TrackPlacement->SetVerticalAlignment(VAlign_Center);
			}
			UTextBlock* Value = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Value->SetText(FText::AsNumber(FMath::RoundToInt(Stat.Value)));
			Value->SetColorAndOpacity(FSlateColor(FLinearColor::White));
			PTUIStyle::SetFont(Value, EPTFont::Text, 13);
			if (UHorizontalBoxSlot* ValuePlacement = Row->AddChildToHorizontalBox(Value))
			{
				ValuePlacement->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));
			}
			if (UVerticalBoxSlot* RowPlacement = Content->AddChildToVerticalBox(Row))
			{
				RowPlacement->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
			}
		}
	}
	else
	{
		// The chance a ball has on a fainted body of this species (the only body a ball is thrown at), ball by ball.
		Line(Text(TEXT("DexScan.Chance")), 10, PTUIStyle::Label(), 4.f, TEXT("Bold"));
		const UPTItemSubsystem* Items = UPTItemSubsystem::Get(this);
		const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
		if (!Species.CanBeCaught())
		{
			Line(Text(TEXT("DexScan.NotCapturable")), 14, FLinearColor::White);
		}
		else if (Items && Items->GetCatalog())
		{
			for (const FPTItemDefinition& Ball : Items->GetCatalog()->Items)
			{
				if (!Ball.IsBall())
				{
					continue;
				}
				FPTCaptureOdds Odds;
				Odds.SpeciesRate = Species.CatchRate;
				Odds.BallMultiplier = Ball.BallMultiplier;
				Line(FText::Format(Text(TEXT("DexScan.ChanceLine")), Ball.GetDisplayName(), PercentText(PTCapture::Chance(Odds, *Settings))), 14, FLinearColor::White);
			}
			Line(Text(TEXT("DexScan.ChanceHint")), 12, Soft, 8.f);
		}
		const UPTDexComponent* Dex = PS ? PS->GetDex() : nullptr;
		Line(Text(TEXT("DexScan.Mine")), 10, PTUIStyle::Label(), 18.f, TEXT("Bold"));
		const FText Yes = Text(TEXT("DexScan.Yes"));
		const FText No = Text(TEXT("DexScan.No"));
		Line(FText::Format(Text(TEXT("DexScan.Seen")), Dex && Dex->IsSeen(SpeciesId) ? Yes : No), 14, FLinearColor::White);
		Line(FText::Format(Text(TEXT("DexScan.Caught")), Dex && Dex->IsCaught(SpeciesId) ? Yes : No), 14, FLinearColor::White);
		Line(FText::Format(Text(TEXT("DexScan.Shiny")), Dex && Dex->IsCaughtShiny(SpeciesId) ? Yes : No), 14, FLinearColor::White);
	}
}
