// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTDexWidget.h"
#include "Combat/PTCombatSettings.h"
#include "Combat/PTTypeChart.h"
#include "Creatures/PTMoveData.h"
#include "Creatures/PTGrowth.h"
#include "PTGameplayTags.h"
#include "Engine/GameInstance.h"
#include "Common/PTIndexedButton.h"
#include "Creatures/PTCreatureArt.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTDexComponent.h"
#include "Creatures/PTSpeciesData.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTItemCatalog.h"
#include "PTUI.h"
#include "PTGameplay.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/ScrollBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

namespace PTDexPrivate
{
	// The colours of Bestiary.dc.html.
	const FLinearColor White = PTUIStyle::Hex(0xf1, 0xf3, 0xf8);
	const FLinearColor Soft = PTUIStyle::Hex(0xc7, 0xd2, 0xec);
	const FLinearColor Red = PTUIStyle::Hex(0xff, 0x6b, 0x6b);
	const FLinearColor Unknown = PTUIStyle::Hex(0x56, 0x64, 0x8a);
	const FLinearColor Empty(1.f, 1.f, 1.f, 0.06f);
	constexpr int32 MaxTypes = 2;
	constexpr int32 MaxForms = 3;

	FText DexText(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}

	FButtonStyle ClearButton()
	{
		FSlateBrush None;
		None.DrawAs = ESlateBrushDrawType::NoDrawType;
		FButtonStyle Style;
		Style.SetNormal(None);
		Style.SetHovered(None);
		Style.SetPressed(None);
		Style.SetNormalPadding(FMargin(0.f));
		Style.SetPressedPadding(FMargin(0.f, 1.f, 0.f, -1.f));
		return Style;
	}

	/** The disc behind a creature: its type's colour, darkened (the canvas fades it into the panel). */
	FSlateBrush Disc(const FLinearColor& Type, float Radius, bool bKnown)
	{
		return PTUIStyle::Round(bKnown ? FLinearColor(Type.R * 0.55f, Type.G * 0.55f, Type.B * 0.55f, 1.f) : Empty, Radius);
	}
}

TArray<FText> UPTDexWidget::BuildLines(const TArray<FPTDexEntry>& Entries, TFunctionRef<FText(int32)> NameOf)
{
	TArray<FPTDexEntry> Sorted = Entries;
	Sorted.Sort([](const FPTDexEntry& A, const FPTDexEntry& B) { return A.SpeciesId < B.SpeciesId; });
	TArray<FText> Lines;
	FNumberFormattingOptions Number;
	Number.MinimumIntegralDigits = 3;
	Number.UseGrouping = false;
	for (const FPTDexEntry& Entry : Sorted)
	{
		const FText Name = NameOf(Entry.SpeciesId);
		FFormatNamedArguments Args;
		Args.Add(TEXT("Number"), FText::AsNumber(Entry.SpeciesId, &Number));
		Args.Add(TEXT("Name"), Name.IsEmpty() ? PTDexPrivate::DexText(TEXT("Dex.Unknown")) : Name);
		Args.Add(TEXT("State"), PTDexPrivate::DexText(Entry.bCaughtShiny ? TEXT("Dex.CaughtShiny") : Entry.bCaught ? TEXT("Dex.Caught") : TEXT("Dex.Seen")));
		Lines.Add(FText::Format(PTDexPrivate::DexText(TEXT("Dex.Line")), Args));
	}
	return Lines;
}

FText UPTDexWidget::WhereLines(const TArray<FText>& Places, const FText& None)
{
	return Places.Num() > 0 ? FText::Join(FText::FromString(TEXT("\n")), Places) : None;
}

TArray<FGameplayTag> UPTDexWidget::WeakTypes(const FPTTypeChart& Chart, const FGameplayTagContainer& DefenderTypes, const TArray<FGameplayTag>& AllTypes)
{
	TArray<FGameplayTag> Weak;
	for (const FGameplayTag& Type : AllTypes)
	{
		if (Chart.GetEffectiveness(Type, DefenderTypes) > 1.f + UE_KINDA_SMALL_NUMBER)
		{
			Weak.Add(Type);
		}
	}
	return Weak;
}

TArray<FGameplayTag> UPTDexWidget::ResistTypes(const FPTTypeChart& Chart, const FGameplayTagContainer& DefenderTypes, const TArray<FGameplayTag>& AllTypes)
{
	TArray<FGameplayTag> Resists;
	for (const FGameplayTag& Type : AllTypes)
	{
		const float Effectiveness = Chart.GetEffectiveness(Type, DefenderTypes);
		if (Effectiveness < 1.f - UE_KINDA_SMALL_NUMBER)
		{
			Resists.Add(Type);
		}
	}
	return Resists;
}

FText UPTDexWidget::MoveLine(const FText& Name, int32 MinTrainerLevel, const FText& LevelFormat)
{
	return MinTrainerLevel > 1 ? FText::Format(LevelFormat, Name, FText::AsNumber(MinTrainerLevel)) : Name;
}

FText UPTDexWidget::MoveUnlockLine(const FText& Name, int32 MinTrainerLevel, int32 GrowthStep, const FText& LevelFormat,
	const FText& GrowthFormat, const FText& BothFormat)
{
	if (MinTrainerLevel > 1 && GrowthStep > 0)
	{
		return FText::Format(BothFormat, Name, FText::AsNumber(MinTrainerLevel), FText::AsNumber(GrowthStep));
	}
	if (GrowthStep > 0)
	{
		return FText::Format(GrowthFormat, Name, FText::AsNumber(GrowthStep));
	}
	return MoveLine(Name, MinTrainerLevel, LevelFormat);
}

FText UPTDexWidget::EvolutionNeedLine(int32 TrainerLevel, const FText& ItemName, int32 GrowthStep, const FText& LevelFormat,
	const FText& ItemFormat, const FText& GrowthFormat, const FText& AllFormat)
{
	if (!ItemName.IsEmpty() && GrowthStep > 0)
	{
		return FText::Format(AllFormat, ItemName, FText::AsNumber(TrainerLevel), FText::AsNumber(GrowthStep));
	}
	if (!ItemName.IsEmpty())
	{
		return FText::Format(ItemFormat, ItemName, FText::AsNumber(TrainerLevel));
	}
	if (GrowthStep > 0)
	{
		return FText::Format(GrowthFormat, FText::AsNumber(TrainerLevel), FText::AsNumber(GrowthStep));
	}
	return FText::Format(LevelFormat, FText::AsNumber(TrainerLevel));
}

FName UPTDexWidget::RegisterKey(bool bCaught, bool bRegistered)
{
	return bRegistered ? TEXT("Dex.Register.Done") : bCaught ? TEXT("Dex.Register.Go") : TEXT("Dex.Register.Uncaught");
}

FString UPTDexWidget::NumberText(int32 SpeciesId)
{
	return FString::Printf(TEXT("%03d"), FMath::Max(SpeciesId, 0));
}

bool UPTDexWidget::PassesFilter(int32 InFilter, bool bSeen, bool bCaught)
{
	return InFilter == 1 ? bSeen : InFilter == 2 ? bCaught : true;
}

TArray<int32> UPTDexWidget::EvolutionLine(int32 SpeciesId, const TArray<int32>& InAllIds, TFunctionRef<int32(int32)> EvolvesTo, int32 MaxFormsIn)
{
	// Back to the first form: whoever evolves into this one, and so on.
	int32 First = SpeciesId;
	for (int32 Guard = 0; Guard < MaxFormsIn; ++Guard)
	{
		const int32* Before = InAllIds.FindByPredicate([&EvolvesTo, First](int32 Other) { return Other != First && EvolvesTo(Other) == First; });
		if (!Before || *Before == SpeciesId)
		{
			break;
		}
		First = *Before;
	}
	TArray<int32> Line;
	for (int32 Form = First; Form > 0 && Line.Num() < MaxFormsIn && !Line.Contains(Form); Form = EvolvesTo(Form))
	{
		Line.Add(Form);
	}
	return Line;
}

int32 UPTDexWidget::MoveSelection(int32 Index, int32 DeltaRow, int32 DeltaColumn, int32 Count)
{
	if (Count <= 0)
	{
		return 0;
	}
	Index = FMath::Clamp(Index, 0, Count - 1);
	if (DeltaColumn != 0)
	{
		return FMath::Clamp(Index + FMath::Sign(DeltaColumn), 0, Count - 1);
	}
	const int32 Next = Index + FMath::Sign(DeltaRow) * Columns;
	return Next >= 0 && Next < Count ? Next : Index;
}

void UPTDexWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTDexWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		ToggleHandle = Owner->OnDexToggle.AddUObject(this, &ThisClass::Toggle);
		PanelCloseHandle = Owner->OnPanelShouldClose.AddUObject(this, &ThisClass::HandlePanelShouldClose);
	}
	// A whole screen: over the rest of the HUD. The controller adds this panel under it, so it is put back once, a
	// moment later (leaving the viewport runs NativeDestruct and coming back runs this again, with the flag set).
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
		return; // the preview switch below is read when it comes back
	}
	// -PTDexPreview=<seconds>: the index opens by itself then (with -PTWorldShot, to look at it with nobody at the keyboard).
	float PreviewSeconds = 0.f;
	if (FParse::Value(FCommandLine::Get(), TEXT("PTDexPreview="), PreviewSeconds) && PreviewSeconds > 0.f)
	{
		FTimerHandle PreviewTimer;
		GetWorld()->GetTimerManager().SetTimer(PreviewTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (!bOpen)
			{
				Toggle();
			}
		}), PreviewSeconds, false);
	}
}

void UPTDexWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnDexToggle.Remove(ToggleHandle);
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

void UPTDexWidget::BuildLayout()
{
	using namespace PTDexPrivate;
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	const auto MakeText = [this](const FText& Content, EPTFont Font, int32 Points, const FLinearColor& Color, FName Weight = TEXT("SemiBold"))
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Content);
		Block->SetColorAndOpacity(FSlateColor(Color));
		PTUIStyle::SetFont(Block, Font, Points, Weight);
		return Block;
	};
	const auto MakeBox = [this](float Width, float Height, UWidget* Content)
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		if (Width > 0.f)
		{
			Box->SetWidthOverride(Width);
		}
		if (Height > 0.f)
		{
			Box->SetHeightOverride(Height);
		}
		if (Content)
		{
			Box->AddChild(Content);
		}
		return Box;
	};
	const auto MakeLabel = [&MakeText](const FText& Content)
	{
		return MakeText(Content.ToUpper(), EPTFont::Mono, 8, PTUIStyle::Label(), TEXT("Bold"));
	};
	// A disc with a picture in it (a creature's, when this machine has one).
	const auto MakeDisc = [this, &MakeBox](float Size, UBorder*& OutDisc, UImage*& OutPicture)
	{
		OutDisc = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		OutDisc->SetBrush(Disc(FLinearColor::Black, Size * 0.5f, false));
		OutDisc->SetHorizontalAlignment(HAlign_Center);
		OutDisc->SetVerticalAlignment(VAlign_Center);
		OutPicture = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		OutPicture->SetDesiredSizeOverride(FVector2D(Size * 0.86f, Size * 0.86f));
		OutPicture->SetVisibility(ESlateVisibility::Collapsed);
		OutDisc->SetContent(OutPicture);
		return MakeBox(Size, Size, OutDisc);
	};

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	UBorder* Back = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Back"));
	Back->SetBrushColor(PTUIStyle::Hex(0x0b, 0x0f, 0x1a, 0.97f));
	if (UOverlaySlot* BackSlot = Root->AddChildToOverlay(Back))
	{
		BackSlot->SetHorizontalAlignment(HAlign_Fill);
		BackSlot->SetVerticalAlignment(VAlign_Fill);
	}
	UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UOverlaySlot* PageSlot = Root->AddChildToOverlay(Page))
	{
		PageSlot->SetHorizontalAlignment(HAlign_Fill);
		PageSlot->SetVerticalAlignment(VAlign_Fill);
		PageSlot->SetPadding(FMargin(60.f, 38.f, 60.f, 40.f));
	}

	// --- The title line ---
	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Page->AddChildToVerticalBox(TitleRow);
	if (UHorizontalBoxSlot* TitleSlot = TitleRow->AddChildToHorizontalBox(MakeText(DexText(TEXT("Dex.Full.Title")).ToUpper(), EPTFont::Display, 40, White, TEXT("Bold"))))
	{
		TitleSlot->SetVerticalAlignment(VAlign_Bottom);
	}
	CountText = MakeLabel(FText::GetEmpty());
	if (UHorizontalBoxSlot* CountSlot = TitleRow->AddChildToHorizontalBox(CountText))
	{
		CountSlot->SetVerticalAlignment(VAlign_Bottom);
		CountSlot->SetPadding(FMargin(18.f, 0.f, 0.f, 12.f));
		CountSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	if (UHorizontalBoxSlot* ClosePlacement = TitleRow->AddChildToHorizontalBox(PTUIStyle::MakeCloseButton(WidgetTree, CloseButtonIndex,
		FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked))))
	{
		ClosePlacement->SetVerticalAlignment(VAlign_Center);
	}

	// --- The filters and the pages ---
	UHorizontalBox* FilterRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* FilterSlot = Page->AddChildToVerticalBox(FilterRow))
	{
		FilterSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 18.f));
	}
	const auto AddChip = [this, FilterRow, &MakeText](int32 ButtonIndex, const FText& Label, UBorder*& OutFrame, UTextBlock*& OutText)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(ButtonIndex, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(PTDexPrivate::ClearButton());
		OutFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		OutFrame->SetPadding(FMargin(14.f, 7.f));
		OutText = MakeText(Label, EPTFont::Text, 11, PTDexPrivate::Soft);
		OutFrame->SetContent(OutText);
		Button->SetContent(OutFrame);
		if (UHorizontalBoxSlot* ChipSlot = FilterRow->AddChildToHorizontalBox(Button))
		{
			ChipSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
			ChipSlot->SetVerticalAlignment(VAlign_Center);
		}
		return Button;
	};
	const TCHAR* FilterKeys[] = { TEXT("Dex.Filter.All"), TEXT("Dex.Filter.Seen"), TEXT("Dex.Filter.Caught") };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(FilterKeys); ++Index)
	{
		UBorder* Frame = nullptr;
		UTextBlock* Label = nullptr;
		AddChip(FilterButtonBase + Index, DexText(FilterKeys[Index]), Frame, Label);
		FilterFrames.Add(Frame);
		FilterTexts.Add(Label);
	}
	ShowingText = MakeLabel(FText::GetEmpty());
	if (UHorizontalBoxSlot* ShowingSlot = FilterRow->AddChildToHorizontalBox(ShowingText))
	{
		ShowingSlot->SetVerticalAlignment(VAlign_Center);
		ShowingSlot->SetPadding(FMargin(12.f, 0.f, 16.f, 0.f));
	}
	// The canvas shows one page; the game has more species than one page holds, so two buttons turn it.
	for (int32 Index = 0; Index < 2; ++Index)
	{
		UBorder* Frame = nullptr;
		UTextBlock* Label = nullptr;
		PageButtons.Add(AddChip(PageButtonBase + Index, DexText(Index == 0 ? TEXT("Dex.Page.Previous") : TEXT("Dex.Page.Next")), Frame, Label));
		Frame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.04f), 16.f, PTUIStyle::Cyan(0.4f), 1.f));
		Label->SetColorAndOpacity(FSlateColor(PTUIStyle::Cyan()));
	}

	UHorizontalBox* Body = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* BodySlot = Page->AddChildToVerticalBox(Body))
	{
		BodySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	// --- The grid: forty cells ---
	UVerticalBox* Grid = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* GridSlot = Body->AddChildToHorizontalBox(MakeBox(960.f, 0.f, Grid)))
	{
		GridSlot->SetPadding(FMargin(-5.f, 0.f, 35.f, 0.f));
	}
	for (int32 Row = 0; Row < Rows; ++Row)
	{
		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (UVerticalBoxSlot* LineSlot = Grid->AddChildToVerticalBox(Line))
		{
			LineSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
		}
		for (int32 Column = 0; Column < Columns; ++Column)
		{
			const int32 Cell = Row * Columns + Column;
			UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
			Button->Setup(Cell, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
			Button->SetStyle(ClearButton());
			UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			Button->SetContent(MakeBox(0.f, 112.f, Frame));
			if (UButtonSlot* ContentSlot = Cast<UButtonSlot>(Button->GetContentSlot()))
			{
				ContentSlot->SetHorizontalAlignment(HAlign_Fill);
				ContentSlot->SetPadding(FMargin(0.f));
			}
			UOverlay* Layers = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
			Frame->SetContent(Layers);
			UTextBlock* Number = MakeText(FText::GetEmpty(), EPTFont::Mono, 7, PTUIStyle::Label(), TEXT("Bold"));
			if (UOverlaySlot* NumberSlot = Layers->AddChildToOverlay(Number))
			{
				NumberSlot->SetPadding(FMargin(9.f, 7.f, 0.f, 0.f));
			}
			// "Caught": the canvas draws a small red ball in the corner.
			UBorder* Mark = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			Mark->SetBrush(PTUIStyle::Round(FLinearColor::Transparent, 6.f, Red, 2.5f));
			if (UOverlaySlot* MarkSlot = Layers->AddChildToOverlay(MakeBox(12.f, 12.f, Mark)))
			{
				MarkSlot->SetHorizontalAlignment(HAlign_Right);
				MarkSlot->SetPadding(FMargin(0.f, 8.f, 9.f, 0.f));
			}
			UVerticalBox* Middle = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
			if (UOverlaySlot* MiddleSlot = Layers->AddChildToOverlay(Middle))
			{
				MiddleSlot->SetHorizontalAlignment(HAlign_Center);
				MiddleSlot->SetVerticalAlignment(VAlign_Center);
				MiddleSlot->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));
			}
			UBorder* DiscWidget = nullptr;
			UImage* Picture = nullptr;
			if (UVerticalBoxSlot* DiscSlot = Middle->AddChildToVerticalBox(MakeDisc(48.f, DiscWidget, Picture)))
			{
				DiscSlot->SetHorizontalAlignment(HAlign_Center);
			}
			UTextBlock* Name = MakeText(FText::GetEmpty(), EPTFont::Text, 9, White);
			if (UVerticalBoxSlot* NameSlot = Middle->AddChildToVerticalBox(Name))
			{
				NameSlot->SetHorizontalAlignment(HAlign_Center);
				NameSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
			}
			if (UHorizontalBoxSlot* CellSlot = Line->AddChildToHorizontalBox(Button))
			{
				CellSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				CellSlot->SetPadding(FMargin(5.f, 0.f));
			}
			CellButtons.Add(Button);
			CellFrames.Add(Frame);
			CellNumbers.Add(Number);
			CellMarks.Add(Mark);
			CellDiscs.Add(DiscWidget);
			CellPictures.Add(Picture);
			CellNames.Add(Name);
		}
	}

	// --- The page of the selected species ---
	DetailPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Detail"));
	DetailPanel->SetPadding(FMargin(24.f));
	Body->AddChildToHorizontalBox(MakeBox(480.f, 0.f, DetailPanel));
	UVerticalBox* Detail = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	DetailPanel->SetContent(Detail);
	UHorizontalBox* Head = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Detail->AddChildToVerticalBox(Head);
	UBorder* BigDisc = nullptr;
	UImage* BigPicture = nullptr;
	Head->AddChildToHorizontalBox(MakeDisc(120.f, BigDisc, BigPicture));
	DetailDisc = BigDisc;
	DetailPicture = BigPicture;
	UVerticalBox* HeadText = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* HeadTextSlot = Head->AddChildToHorizontalBox(HeadText))
	{
		HeadTextSlot->SetPadding(FMargin(18.f, 0.f, 0.f, 0.f));
		HeadTextSlot->SetVerticalAlignment(VAlign_Center);
	}
	DetailNumber = MakeLabel(FText::GetEmpty());
	HeadText->AddChildToVerticalBox(DetailNumber);
	DetailName = MakeText(FText::GetEmpty(), EPTFont::Display, 34, White, TEXT("Bold"));
	HeadText->AddChildToVerticalBox(DetailName);
	HeadText->AddChildToVerticalBox(MakeLabel(DexText(TEXT("Dex.Types"))));
	UHorizontalBox* Types = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	HeadText->AddChildToVerticalBox(Types);
	for (int32 Index = 0; Index < MaxTypes; ++Index)
	{
		UBorder* Pill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Pill->SetPadding(FMargin(10.f, 3.f));
		UTextBlock* Label = MakeText(FText::GetEmpty(), EPTFont::Mono, 8, PTUIStyle::Hex(0x08, 0x10, 0x1f), TEXT("Bold"));
		Pill->SetContent(Label);
		if (UHorizontalBoxSlot* PillSlot = Types->AddChildToHorizontalBox(Pill))
		{
			PillSlot->SetPadding(FMargin(0.f, 0.f, 6.f, 0.f));
		}
		TypePills.Add(Pill);
		TypeTexts.Add(Label);
	}
	StatusText = MakeText(FText::GetEmpty(), EPTFont::Text, 11, Soft, TEXT("Regular"));
	StatusText->SetAutoWrapText(true);
	if (UVerticalBoxSlot* StatusSlot = Detail->AddChildToVerticalBox(StatusText))
	{
		StatusSlot->SetPadding(FMargin(0.f, 14.f, 0.f, 0.f));
	}

	// What only a seen species shows.
	UScrollBox* KnownScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	KnownScroll->SetScrollBarVisibility(ESlateVisibility::Visible);
	if (UVerticalBoxSlot* KnownScrollPlacement = Detail->AddChildToVerticalBox(KnownScroll))
	{
		KnownScrollPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	KnownBlock = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	KnownScroll->AddChild(KnownBlock);
	const auto AddKnown = [this](UWidget* Widget, float Top)
	{
		if (UVerticalBoxSlot* WidgetSlot = KnownBlock->AddChildToVerticalBox(Widget))
		{
			WidgetSlot->SetPadding(FMargin(0.f, Top, 0.f, 0.f));
		}
	};
	AddKnown(MakeLabel(DexText(TEXT("Dex.Where"))), 14.f);
	WhereText = MakeText(DexText(TEXT("Dex.Where.None")), EPTFont::Text, 10, White);
	WhereText->SetAutoWrapText(true);
	AddKnown(WhereText, 6.f);
	AddKnown(MakeLabel(DexText(TEXT("Dex.Weak"))), 14.f);
	WeakText = MakeText(FText::GetEmpty(), EPTFont::Text, 10, White);
	WeakText->SetAutoWrapText(true);
	AddKnown(WeakText, 6.f);
	AddKnown(MakeLabel(DexText(TEXT("Dex.Resists"))), 14.f);
	ResistsText = MakeText(FText::GetEmpty(), EPTFont::Text, 10, White);
	ResistsText->SetAutoWrapText(true);
	AddKnown(ResistsText, 6.f);
	AddKnown(MakeLabel(DexText(TEXT("Dex.Attacks"))), 14.f);
	MovesList = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	AddKnown(MovesList, 6.f);
	AddKnown(MakeLabel(DexText(TEXT("Dex.Evolution"))), 14.f);
	UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	AddKnown(Line, 8.f);
	for (int32 Index = 0; Index < MaxForms; ++Index)
	{
		UVerticalBox* Form = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UBorder* FormDisc = nullptr;
		UImage* FormPicture = nullptr;
		if (UVerticalBoxSlot* FormDiscSlot = Form->AddChildToVerticalBox(MakeDisc(56.f, FormDisc, FormPicture)))
		{
			FormDiscSlot->SetHorizontalAlignment(HAlign_Center);
		}
		UTextBlock* FormName = MakeText(FText::GetEmpty(), EPTFont::Text, 10, White);
		if (UVerticalBoxSlot* FormNameSlot = Form->AddChildToVerticalBox(FormName))
		{
			FormNameSlot->SetHorizontalAlignment(HAlign_Center);
			FormNameSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
		}
		UTextBlock* FormNeed = MakeText(FText::GetEmpty(), EPTFont::Text, 8, PTUIStyle::Label());
		FormNeed->SetAutoWrapText(true);
		FormNeed->SetJustification(ETextJustify::Center);
		if (UVerticalBoxSlot* FormNeedSlot = Form->AddChildToVerticalBox(FormNeed))
		{
			FormNeedSlot->SetHorizontalAlignment(HAlign_Fill);
		}
		Line->AddChildToHorizontalBox(MakeBox(120.f, 0.f, Form));
		EvoDiscs.Add(FormDisc);
		EvoPictures.Add(FormPicture);
		EvoNames.Add(FormName);
		EvoNeeds.Add(FormNeed);
	}
	UBorder* Rule = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Rule->SetBrushColor(FLinearColor(1.f, 1.f, 1.f, 0.07f));
	AddKnown(MakeBox(0.f, 1.f, Rule), 14.f);
	UHorizontalBox* LevelRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	AddKnown(LevelRow, 10.f);
	if (UHorizontalBoxSlot* LevelLabelSlot = LevelRow->AddChildToHorizontalBox(MakeText(DexText(TEXT("Dex.MinLevel")), EPTFont::Text, 10, PTUIStyle::Label())))
	{
		LevelLabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	MinLevelText = MakeText(FText::GetEmpty(), EPTFont::Text, 10, White);
	LevelRow->AddChildToHorizontalBox(MinLevelText);
	AddKnown(MakeLabel(DexText(TEXT("Dex.Growth"))), 14.f);
	GrowthText = MakeText(FText::GetEmpty(), EPTFont::Text, 10, White);
	GrowthText->SetAutoWrapText(true);
	AddKnown(GrowthText, 6.f);

	// The button at the foot of the page: register the species for trainer experience (once).
	if (UVerticalBoxSlot* GapSlot = Detail->AddChildToVerticalBox(WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass())))
	{
		GapSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic)); // the scrolling detail above takes the room
	}
	RegisterButton = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
	RegisterButton->Setup(RegisterButtonIndex, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
	RegisterButton->SetStyle(ClearButton());
	RegisterFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	RegisterFrame->SetPadding(FMargin(16.f, 12.f));
	RegisterFrame->SetHorizontalAlignment(HAlign_Center);
	RegisterText = MakeText(FText::GetEmpty(), EPTFont::Text, 11, White, TEXT("Bold"));
	RegisterFrame->SetContent(RegisterText);
	RegisterButton->SetContent(RegisterFrame);
	if (UButtonSlot* ContentSlot = Cast<UButtonSlot>(RegisterButton->GetContentSlot()))
	{
		ContentSlot->SetHorizontalAlignment(HAlign_Fill);
		ContentSlot->SetPadding(FMargin(0.f));
	}
	Detail->AddChildToVerticalBox(RegisterButton);
}

void UPTDexWidget::Toggle()
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return;
	}
	bOpen = !bOpen;
	SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	Owner->SetFullScreenUi(this, bOpen);
	if (bOpen)
	{
		Owner->NotifyPanelOpened(this, TEXT("Full"));
		// It opens on the first species the character has seen.
		const APTPlayerState* PS = Owner->GetPlayerState<APTPlayerState>();
		const UPTDexComponent* Dex = PS ? PS->GetDex() : nullptr;
		if (UPTCreatureDataSubsystem* Catalog = AllIds.IsEmpty() ? UPTCreatureDataSubsystem::Get(this) : nullptr)
		{
			AllIds = Catalog->GetAllSpeciesIds();
			AllIds.Sort();
			SpeciesHandle = Catalog->RequestSpecies(AllIds, []() {});
		}
		const int32 FirstSeen = Dex ? AllIds.IndexOfByPredicate([Dex](int32 Id) { return Dex->IsSeen(Id); }) : INDEX_NONE;
		Selected = FirstSeen != INDEX_NONE ? FirstSeen : 0;
		FPTUiListHandler Handler;
		Handler.Move = [this](int32 Delta) { Selected = MoveSelection(Selected, Delta, 0, AllIds.Num()); Refresh(); };
		Handler.Side = [this](int32 Delta) { Selected = MoveSelection(Selected, 0, Delta, AllIds.Num()); Refresh(); };
		// The pad's button registers the selected species when there is experience to take; otherwise it turns the filter.
		Handler.Activate = [this]()
		{
			const APTPlayerController* Local = Cast<APTPlayerController>(GetOwningPlayer());
			const APTPlayerState* State = Local ? Local->GetPlayerState<APTPlayerState>() : nullptr;
			const UPTDexComponent* Own = State ? State->GetDex() : nullptr;
			const int32 Species = GetSelectedSpecies();
			if (Own && Own->IsSeen(Species) && !Own->IsRegistered(Species))
			{
				HandleClicked(RegisterButtonIndex);
				return;
			}
			Filter = (Filter + 1) % 3;
			Refresh();
		};
		Owner->PushUiList(this, MoveTemp(Handler));
		World->GetTimerManager().SetTimer(RefreshTimer, this, &ThisClass::Refresh, RefreshInterval, true, 0.f);
	}
	else
	{
		Owner->NotifyPanelClosed(this);
		Owner->PopUiList(this);
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
}

void UPTDexWidget::HandlePanelShouldClose(const UObject* Panel)
{
	if (Panel == this && bOpen)
	{
		Toggle();
	}
}

void UPTDexWidget::HandleClicked(int32 Index)
{
	if (Index == CloseButtonIndex)
	{
		if (bOpen)
		{
			Toggle();
		}
		return;
	}
	if (Index == RegisterButtonIndex)
	{
		// The server checks again (caught, not registered yet) and pays the experience.
		if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()); Owner && GetSelectedSpecies() > 0)
		{
			Owner->RequestDexRegister(GetSelectedSpecies());
		}
	}
	else if (Index >= PageButtonBase)
	{
		// A page back or forth: the same cell of that page, when there is one.
		const int32 Next = Selected + (Index == PageButtonBase ? -PageSize : PageSize);
		const int32 LastPageFirst = AllIds.Num() > 0 ? ((AllIds.Num() - 1) / PageSize) * PageSize : 0;
		Selected = Next < 0 ? Selected : Next < AllIds.Num() ? Next : Selected < LastPageFirst ? AllIds.Num() - 1 : Selected;
	}
	else if (Index >= FilterButtonBase)
	{
		Filter = FMath::Clamp(Index - FilterButtonBase, 0, 2);
	}
	else
	{
		const int32 Position = (Selected / PageSize) * PageSize + Index;
		Selected = AllIds.IsValidIndex(Position) ? Position : Selected;
	}
	Refresh();
}

FLinearColor UPTDexWidget::TypeColorOf(const UPTSpeciesData* Species) const
{
	const FColor* Color = Species && Species->Types.Num() > 0 ? GetDefault<UPTCombatSettings>()->TypeColors.Find(Species->Types.First()) : nullptr;
	return Color ? FLinearColor::FromSRGBColor(*Color) : PTUIStyle::Label();
}

void UPTDexWidget::Refresh()
{
	using namespace PTDexPrivate;
	const APlayerController* Owner = GetOwningPlayer();
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	const UPTDexComponent* Dex = PS ? PS->GetDex() : nullptr;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	if (!Dex || !Catalog || !CountText)
	{
		return;
	}
	// Every species of the game, by number; their data is loaded once, on demand (rule 6).
	if (AllIds.IsEmpty())
	{
		AllIds = Catalog->GetAllSpeciesIds();
		AllIds.Sort();
		SpeciesHandle = Catalog->RequestSpecies(AllIds, []() {});
	}
	Selected = FMath::Clamp(Selected, 0, FMath::Max(AllIds.Num() - 1, 0));
	// The picture at the size of its disc, whatever the size of the sprite's file.
	const auto ShowPicture = [](UImage* Picture, UTexture2D* Texture, float Size)
	{
		if (Texture)
		{
			FSlateBrush Brush;
			Brush.SetResourceObject(Texture);
			Brush.ImageSize = FVector2D(Size, Size);
			Picture->SetBrush(Brush);
			Picture->SetDesiredSizeOverride(FVector2D(Size, Size));
		}
		Picture->SetVisibility(Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	};

	FFormatNamedArguments CountArgs;
	CountArgs.Add(TEXT("Seen"), FText::AsNumber(Dex->NumSeen()));
	CountArgs.Add(TEXT("Caught"), FText::AsNumber(Dex->NumCaught()));
	CountArgs.Add(TEXT("Total"), FText::AsNumber(AllIds.Num()));
	CountText->SetText(FText::Format(DexText(TEXT("Dex.Full.Count")), CountArgs).ToUpper());
	for (int32 Index = 0; Index < FilterFrames.Num(); ++Index)
	{
		const bool bOn = Index == Filter;
		FilterFrames[Index]->SetBrush(PTUIStyle::Round(bOn ? Red : FLinearColor(1.f, 1.f, 1.f, 0.04f), 16.f, bOn ? Red : FLinearColor(1.f, 1.f, 1.f, 0.14f), 1.f));
		FilterTexts[Index]->SetColorAndOpacity(FSlateColor(bOn ? FLinearColor::White : Soft));
	}

	// The page that holds the selected species.
	for (UPTIndexedButton* PageButton : PageButtons)
	{
		PageButton->SetVisibility(AllIds.Num() > PageSize ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	const int32 PageFirst = (Selected / PageSize) * PageSize;
	const int32 PageLast = FMath::Min(PageFirst + PageSize, AllIds.Num()) - 1;
	ShowingText->SetText(AllIds.Num() > 0 ? FText::Format(DexText(TEXT("Dex.Showing")), FText::AsCultureInvariant(NumberText(AllIds[PageFirst])),
		FText::AsCultureInvariant(NumberText(AllIds[PageLast]))).ToUpper() : FText::GetEmpty());
	for (int32 Cell = 0; Cell < CellButtons.Num(); ++Cell)
	{
		const int32 Position = PageFirst + Cell;
		const bool bThere = AllIds.IsValidIndex(Position);
		CellButtons[Cell]->SetVisibility(bThere ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
		if (!bThere)
		{
			continue;
		}
		const int32 SpeciesId = AllIds[Position];
		const UPTSpeciesData* Species = Catalog->FindLoadedSpecies(SpeciesId);
		const bool bSeen = Dex->IsSeen(SpeciesId);
		const bool bCaught = Dex->IsCaught(SpeciesId);
		const bool bSelected = Position == Selected;
		CellFrames[Cell]->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.035f), 16.f, bSelected ? Red : FLinearColor(1.f, 1.f, 1.f, 0.07f), bSelected ? 2.f : 1.f));
		CellButtons[Cell]->SetRenderOpacity(PassesFilter(Filter, bSeen, bCaught) ? 1.f : 0.15f);
		CellNumbers[Cell]->SetText(FText::AsCultureInvariant(NumberText(SpeciesId)));
		CellMarks[Cell]->SetVisibility(bCaught ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		CellDiscs[Cell]->SetBrush(Disc(TypeColorOf(Species), 24.f, bSeen && Species));
		ShowPicture(CellPictures[Cell], bSeen ? PTCreatureArt::Get(SpeciesId, Species, EPTCreatureArt::Icon) : nullptr, 44.f);
		CellNames[Cell]->SetText(bSeen && Species ? Species->GetDisplayName() : DexText(TEXT("Dex.Hidden")));
		CellNames[Cell]->SetColorAndOpacity(FSlateColor(bSeen ? White : Unknown));
	}

	// The selected species.
	const int32 SpeciesId = AllIds.IsValidIndex(Selected) ? AllIds[Selected] : 0;
	const UPTSpeciesData* Species = Catalog->FindLoadedSpecies(SpeciesId);
	const bool bSeen = Dex->IsSeen(SpeciesId) && Species;
	const bool bCaught = Dex->IsCaught(SpeciesId);
	const FLinearColor TypeColor = TypeColorOf(Species);
	DetailPanel->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.85f), 24.f,
		bSeen ? FLinearColor(TypeColor.R, TypeColor.G, TypeColor.B, 0.53f) : FLinearColor(1.f, 1.f, 1.f, 0.12f), 1.f));
	DetailDisc->SetBrush(Disc(TypeColor, 60.f, bSeen));
	ShowPicture(DetailPicture, bSeen ? PTCreatureArt::Get(SpeciesId, Species, EPTCreatureArt::Icon) : nullptr, 108.f);
	DetailNumber->SetText(FText::Format(DexText(TEXT("Dex.Number")), FText::AsCultureInvariant(NumberText(SpeciesId))).ToUpper());
	DetailName->SetText(bSeen ? Species->GetDisplayName().ToUpper() : DexText(TEXT("Dex.Hidden")));
	for (int32 Index = 0; Index < TypePills.Num(); ++Index)
	{
		const bool bHasType = bSeen && Index < Species->Types.Num();
		TypePills[Index]->SetVisibility(bHasType ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bHasType)
		{
			const FGameplayTag Type = Species->Types.GetByIndex(Index);
			const FColor* Color = GetDefault<UPTCombatSettings>()->TypeColors.Find(Type);
			TypePills[Index]->SetBrush(PTUIStyle::Round(Color ? FLinearColor::FromSRGBColor(*Color) : PTUIStyle::Label(), 10.f));
			TypeTexts[Index]->SetText(FText::FromStringTable(PTUIStringTables::UI, Type.GetTagName().ToString()).ToUpper());
		}
	}
	StatusText->SetText(DexText(bCaught ? TEXT("Dex.Status.Caught") : bSeen ? TEXT("Dex.Status.Seen") : TEXT("Dex.Status.Unseen")));
	{
		// Gold while there is experience to take, quiet once taken or while the species was never caught (18/10).
		const bool bRegistered = Dex->IsRegistered(SpeciesId);
		const bool bCanRegister = bCaught && !bRegistered;
		RegisterFrame->SetBrush(PTUIStyle::Round(bCanRegister ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.08f), 12.f));
		RegisterText->SetColorAndOpacity(FSlateColor(bCanRegister ? PTUIStyle::Hex(0x1d, 0x15, 0x00) : PTUIStyle::Label()));
		RegisterText->SetText(FText::Format(FText::FromStringTable(PTUIStringTables::UI, RegisterKey(bCaught, bRegistered).ToString()),
			FText::AsNumber(GetDefault<UPTDexSettings>()->GetRegisterXp(SpeciesId))));
	}
	KnownBlock->SetVisibility(bSeen ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (!bSeen)
	{
		return;
	}
	const auto EvolutionOf = [Catalog](int32 Form) -> const FPTEvolution*
	{
		const UPTSpeciesData* Data = Catalog->FindLoadedSpecies(Form);
		return Data && Data->Evolutions.Num() > 0 && Data->Evolutions[0].ToSpeciesId != 0 ? &Data->Evolutions[0] : nullptr;
	};
	const TArray<int32> Line = EvolutionLine(SpeciesId, AllIds, [&EvolutionOf](int32 Form)
	{
		const FPTEvolution* Evolution = EvolutionOf(Form);
		return Evolution ? static_cast<int32>(Evolution->ToSpeciesId) : 0;
	}, MaxForms);
	const UPTItemSubsystem* Items = UPTItemSubsystem::Get(this);
	const UPTGrowthSettings* Growth = GetDefault<UPTGrowthSettings>();
	for (int32 Index = 0; Index < EvoNames.Num(); ++Index)
	{
		const bool bForm = Line.IsValidIndex(Index);
		EvoDiscs[Index]->SetVisibility(bForm ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		EvoNames[Index]->SetVisibility(bForm ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		EvoNeeds[Index]->SetVisibility(bForm ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		if (!bForm)
		{
			continue;
		}
		const UPTSpeciesData* Form = Catalog->FindLoadedSpecies(Line[Index]);
		// Seeing any member reveals the data-defined line and its requirements on this known page.
		const bool bFormSeen = Form != nullptr;
		EvoDiscs[Index]->SetBrush(Disc(TypeColorOf(Form), 28.f, bFormSeen));
		ShowPicture(EvoPictures[Index], bFormSeen ? PTCreatureArt::Get(Line[Index], Form, EPTCreatureArt::Icon) : nullptr, 52.f);
		EvoNames[Index]->SetText(bFormSeen ? Form->GetDisplayName() : DexText(TEXT("Dex.Hidden")));
		// What the form before it needs to become this one.
		const FPTEvolution* Needed = Index > 0 ? EvolutionOf(Line[Index - 1]) : nullptr;
		const FPTItemDefinition* Stone = Needed && Needed->RequiredItemId != 0 && Items ? Items->FindItem(Needed->RequiredItemId) : nullptr;
		const UPTSpeciesData* Target = Needed ? Catalog->FindLoadedSpecies(Needed->ToSpeciesId) : nullptr;
		const int32 TargetStage = Target ? GetDefault<UPTDexSettings>()->GetStage(Target->SpeciesId) : 0;
		const int32 GrowthStep = Needed && Growth->bEvolutionNeedsGrowth && Growth->EvolveSteps.IsValidIndex(TargetStage - 2)
			? Growth->EvolveSteps[TargetStage - 2] : 0;
		EvoNeeds[Index]->SetText(!Needed ? FText::GetEmpty() : EvolutionNeedLine(Needed->MinTrainerLevel,
			Stone ? Stone->GetDisplayName() : FText::GetEmpty(), GrowthStep, DexText(TEXT("Dex.Evo.Level")), DexText(TEXT("Dex.Evo.Item")),
			DexText(TEXT("Dex.Evo.Growth")), DexText(TEXT("Dex.Evo.All"))));
	}
	MinLevelText->SetText(FText::AsNumber(Species->MinTrainerLevel));
	// What hits it hard, and what it learns (names arrive with the moves, loaded on demand).
	TArray<FText> Weak;
	TArray<FText> Resists;
	if (UPTCombatDataSubsystem* Combat = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPTCombatDataSubsystem>() : nullptr)
	{
		for (const FGameplayTag& Type : WeakTypes(Combat->GetTypeChart(), Species->Types, PTTags::GetAllTypeTags()))
		{
			Weak.Add(FText::FromStringTable(PTUIStringTables::UI, Type.GetTagName().ToString()));
		}
		for (const FGameplayTag& Type : ResistTypes(Combat->GetTypeChart(), Species->Types, PTTags::GetAllTypeTags()))
		{
			Resists.Add(FText::FromStringTable(PTUIStringTables::UI, Type.GetTagName().ToString()));
		}
	}
	WeakText->SetText(Weak.Num() > 0 ? FText::Join(FText::FromString(TEXT(", ")), Weak) : DexText(TEXT("Dex.Weak.None")));
	ResistsText->SetText(Resists.Num() > 0 ? FText::Join(FText::FromString(TEXT(", ")), Resists) : DexText(TEXT("Dex.Resists.None")));
	MovesList->ClearChildren();
	TArray<int32> MissingMoves;
	int32 GrowthOrder = 0;
	for (const FPTSpeciesMove& Known : Species->Moves)
	{
		const int32 UnlockStep = Known.bStarting || !Growth->MoveUnlockSteps.IsValidIndex(GrowthOrder) ? 0 : Growth->MoveUnlockSteps[GrowthOrder++];
		const UPTMoveData* Move = Catalog->FindLoadedMove(Known.MoveId);
		if (!Move)
		{
			MissingMoves.Add(Known.MoveId);
			continue;
		}
		UTextBlock* MoveText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		const FText Unlock = MoveUnlockLine(Move->GetDisplayName(), Known.MinTrainerLevel, UnlockStep, DexText(TEXT("Dex.Move.Level")),
			DexText(TEXT("Dex.Move.Growth")), DexText(TEXT("Dex.Move.Both")));
		const FText TypeName = FText::FromStringTable(PTUIStringTables::UI, Move->Type.GetTagName().ToString());
		MoveText->SetText(FText::Format(DexText(TEXT("Dex.Move.Typed")), Unlock, TypeName));
		const FColor* MoveColor = GetDefault<UPTCombatSettings>()->TypeColors.Find(Move->Type);
		MoveText->SetColorAndOpacity(FSlateColor(MoveColor ? FLinearColor::FromSRGBColor(*MoveColor) : White));
		MoveText->SetAutoWrapText(true);
		PTUIStyle::SetFont(MoveText, EPTFont::Text, 10);
		if (UVerticalBoxSlot* MovePlacement = MovesList->AddChildToVerticalBox(MoveText))
		{
			MovePlacement->SetPadding(FMargin(0.f, 3.f, 0.f, 0.f));
		}
	}
	if (MissingMoves.Num() > 0 && !(MovesHandle.IsValid() && MovesHandle->IsLoadingInProgress()))
	{
		MovesHandle = Catalog->RequestMoves(MissingMoves, []() {});
	}
	const int32 Element = PTGrowth::ElementIndex(Species->Types, Growth->ElementOrder);
	const int32 CubeId = Element != INDEX_NONE ? PTGrowth::CubeItemId(Element, 0, Growth->FirstCubeItemId) : 0;
	const FPTItemDefinition* Cube = Items && CubeId > 0 ? Items->FindItem(CubeId) : nullptr;
	const FText ElementName = Growth->ElementOrder.IsValidIndex(Element)
		? FText::FromStringTable(PTUIStringTables::UI, FString::Printf(TEXT("Type.%s"), *Growth->ElementOrder[Element].ToString())) : FText::GetEmpty();
	GrowthText->SetText(FText::Format(DexText(TEXT("Dex.Growth.Line")), ElementName, Cube ? Cube->GetDisplayName() : FText::AsNumber(CubeId)));
	TArray<FText> Places;
	for (const FString& PlaceKey : GetDefault<UPTDexSettings>()->FindPlaces(SpeciesId))
	{
		Places.Add(FText::FromStringTable(PTGameplayStringTables::World, PlaceKey));
	}
	WhereText->SetText(WhereLines(Places, DexText(TEXT("Dex.Where.None"))));
}
