// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTLootWindowWidget.h"
#include "Common/PTIndexedButton.h"
#include "Framework/PTPlayerController.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTItemTypes.h"
#include "PTUI.h"
#include "Creatures/PTCreatureArt.h"
#include "Engine/Texture2D.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Engine/Texture2D.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace PTLootWindowPrivate
{
	FText UI(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}

	/** ".it" / ".it.on" of the canvas; bLit is the line the gamepad is on. */
	FButtonStyle Line(bool bMarked, bool bLit)
	{
		const FLinearColor Outline = bLit ? FLinearColor::White : bMarked ? PTUIStyle::Gold(0.6f) : FLinearColor(1.f, 1.f, 1.f, 0.07f);
		const FSlateBrush Brush = PTUIStyle::Round(bMarked ? PTUIStyle::Gold(0.08f) : FLinearColor(1.f, 1.f, 1.f, 0.03f), 14.f, Outline, bLit ? 2.f : 1.f);
		FButtonStyle Style;
		Style.SetNormal(Brush);
		Style.SetHovered(PTUIStyle::Round(PTUIStyle::Gold(0.08f), 14.f, PTUIStyle::Gold(0.6f), 1.f));
		Style.SetPressed(Brush);
		Style.SetNormalPadding(FMargin(0.f));
		Style.SetPressedPadding(FMargin(0.f));
		return Style;
	}
}

TArray<FText> UPTLootWindowWidget::BuildLines(const TArray<FPTItemGrant>& Items, int64 Money, TFunctionRef<FText(int32)> NameOf)
{
	TArray<FText> Lines;
	for (const FPTItemGrant& Grant : Items)
	{
		const FText Name = NameOf(Grant.ItemId);
		FFormatNamedArguments Args;
		Args.Add(TEXT("Name"), Name.IsEmpty() ? FText::AsNumber(Grant.ItemId) : Name);
		Args.Add(TEXT("Count"), FText::AsNumber(Grant.Count));
		Lines.Add(FText::Format(PTLootWindowPrivate::UI(TEXT("Bag.Item")), Args));
	}
	if (Money > 0)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Money"), FText::AsNumber(Money));
		Lines.Add(FText::Format(PTLootWindowPrivate::UI(TEXT("Loot.Money")), Args));
	}
	return Lines;
}

TArray<FPTLootRow> UPTLootWindowWidget::BuildRows(const TArray<FPTItemGrant>& Items, int64 Money, TFunctionRef<FText(int32)> NameOf)
{
	TArray<FPTLootRow> Rows;
	for (const FPTItemGrant& Grant : Items)
	{
		const FText Name = NameOf(Grant.ItemId);
		FPTLootRow Row;
		Row.Name = Name.IsEmpty() ? FText::AsNumber(Grant.ItemId) : Name;
		Row.Count = FText::Format(PTLootWindowPrivate::UI(TEXT("LootWindow.Count")), FText::AsNumber(Grant.Count));
		Row.ItemId = Grant.ItemId;
		Rows.Add(Row);
	}
	if (Money > 0)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Money"), FText::AsNumber(Money));
		FPTLootRow Row;
		Row.Name = FText::Format(PTLootWindowPrivate::UI(TEXT("Loot.Money")), Args);
		Row.Sub = PTLootWindowPrivate::UI(TEXT("LootWindow.Wallet"));
		Row.bMoney = true;
		Rows.Add(Row);
	}
	return Rows;
}

FText UPTLootWindowWidget::FormatLine(const FText& Line, bool bMarked)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Line"), Line);
	return FText::Format(PTLootWindowPrivate::UI(bMarked ? TEXT("LootWindow.Marked") : TEXT("LootWindow.Unmarked")), Args);
}

void UPTLootWindowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTLootWindowWidget::BuildLayout()
{
	using namespace PTLootWindowPrivate;
	// A native widget gets an empty tree in Initialize(); fill it before it is first built into Slate.
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;

	// ".win.glass" of the canvas: 520 wide, beside the middle of the screen (the body is in the middle).
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(520.f);
	if (UOverlaySlot* SizeSlot = Root->AddChildToOverlay(Size))
	{
		SizeSlot->SetHorizontalAlignment(HAlign_Center);
		SizeSlot->SetVerticalAlignment(VAlign_Center);
		SizeSlot->SetPadding(ScreenPadding);
	}
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Panel"));
	Panel->SetBrush(PTUIStyle::GlassPanel(22.f, FLinearColor(1.f, 1.f, 1.f, 0.14f)));
	Panel->SetPadding(FMargin(18.f));
	Size->AddChild(Panel);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	Panel->SetContent(Column);

	const auto MakeText = [this](const FText& Content, EPTFont Font, int32 Points, const FLinearColor& Color, FName Weight = TEXT("SemiBold"))
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Content);
		Block->SetColorAndOpacity(FSlateColor(Color));
		PTUIStyle::SetFont(Block, Font, Points, Weight);
		return Block;
	};
	const auto MakeSquare = [this](float Side, const FSlateBrush& Brush)
	{
		UBorder* Square = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Square->SetBrush(Brush);
		Square->SetHorizontalAlignment(HAlign_Center);
		Square->SetVerticalAlignment(VAlign_Center);
		USizeBox* SquareSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		SquareSize->SetWidthOverride(Side);
		SquareSize->SetHeightOverride(Side);
		SquareSize->AddChild(Square);
		return TPair<USizeBox*, UBorder*>(SquareSize, Square);
	};
	const auto MakeButton = [this](int32 Code, const FButtonStyle& Style)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Code, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(Style);
		return Button;
	};

	// The header: the bag, the title, "Close".
	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	const TPair<USizeBox*, UBorder*> HeaderIcon = MakeSquare(46.f, PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.05f), 12.f));
	if (UTexture2D* Bag = PTUIStyle::LineIcon(EPTUIIcon::Bag))
	{
		UImage* Picture = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Picture->SetBrushFromTexture(Bag);
		Picture->SetDesiredSizeOverride(FVector2D(26.0, 26.0));
		Picture->SetColorAndOpacity(PTUIStyle::Gold());
		HeaderIcon.Value->SetContent(Picture);
	}
	Header->AddChildToHorizontalBox(HeaderIcon.Key);
	if (UHorizontalBoxSlot* TitleSlot = Header->AddChildToHorizontalBox(MakeText(PTLootWindowPrivate::UI(TEXT("LootWindow.Title")).ToUpper(), EPTFont::Display, 20, FLinearColor::White, TEXT("Bold"))))
	{
		TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TitleSlot->SetVerticalAlignment(VAlign_Center);
		TitleSlot->SetPadding(FMargin(12.f, 0.f));
	}
	UPTIndexedButton* CloseButton = MakeButton(CloseCode, Line(false, false));
	UBorder* ClosePad = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ClosePad->SetBrushColor(FLinearColor::Transparent);
	ClosePad->SetPadding(FMargin(10.f, 6.f));
	ClosePad->SetContent(MakeText(PTLootWindowPrivate::UI(TEXT("LootWindow.Close")), EPTFont::Text, 10, PTUIStyle::Hex(0xc7, 0xd2, 0xec)));
	CloseButton->SetContent(ClosePad);
	if (UHorizontalBoxSlot* CloseSlot = Header->AddChildToHorizontalBox(CloseButton))
	{
		CloseSlot->SetVerticalAlignment(VAlign_Center);
	}
	Column->AddChildToVerticalBox(Header);

	// The lines (".it"): the mark, the item's square, its name and what it is, how many.
	for (int32 Index = 0; Index < MaxLines; ++Index)
	{
		UPTIndexedButton* Button = MakeButton(Index, Line(false, false));
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		const TPair<USizeBox*, UBorder*> Mark = MakeSquare(22.f, PTUIStyle::Round(FLinearColor::Transparent, 7.f, FLinearColor(1.f, 1.f, 1.f, 0.3f), 2.f));
		if (UHorizontalBoxSlot* MarkSlot = Row->AddChildToHorizontalBox(Mark.Key))
		{
			MarkSlot->SetVerticalAlignment(VAlign_Center);
			MarkSlot->SetPadding(FMargin(10.f, 8.f, 12.f, 8.f));
		}
		const TPair<USizeBox*, UBorder*> Icon = MakeSquare(50.f, PTUIStyle::Round(PTUIStyle::Hex(0x4b, 0x56, 0x74), 14.f));
		UOverlay* IconLayers = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		Icon.Value->SetContent(IconLayers);
		UImage* IconPicture = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		IconPicture->SetDesiredSizeOverride(FVector2D(28.f, 28.f));
		IconPicture->SetVisibility(ESlateVisibility::Collapsed);
		if (UOverlaySlot* PicturePlacement = IconLayers->AddChildToOverlay(IconPicture))
		{
			PicturePlacement->SetHorizontalAlignment(HAlign_Center);
			PicturePlacement->SetVerticalAlignment(VAlign_Center);
		}
		UTextBlock* Initial = MakeText(FText::GetEmpty(), EPTFont::Display, 20, FLinearColor::White, TEXT("Bold"));
		if (UOverlaySlot* InitialPlacement = IconLayers->AddChildToOverlay(Initial))
		{
			InitialPlacement->SetHorizontalAlignment(HAlign_Center);
			InitialPlacement->SetVerticalAlignment(VAlign_Center);
		}
		if (UHorizontalBoxSlot* IconSlot = Row->AddChildToHorizontalBox(Icon.Key))
		{
			IconSlot->SetVerticalAlignment(VAlign_Center);
			IconSlot->SetPadding(FMargin(0.f, 8.f, 12.f, 8.f));
		}
		UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UTextBlock* Name = MakeText(FText::GetEmpty(), EPTFont::Text, 11, PTUIStyle::Hex(0xf1, 0xf3, 0xf8), TEXT("Bold"));
		UTextBlock* Sub = MakeText(FText::GetEmpty(), EPTFont::Text, 9, PTUIStyle::Label(), TEXT("Regular"));
		Texts->AddChildToVerticalBox(Name);
		Texts->AddChildToVerticalBox(Sub);
		if (UHorizontalBoxSlot* TextSlot = Row->AddChildToHorizontalBox(Texts))
		{
			TextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			TextSlot->SetVerticalAlignment(VAlign_Center);
		}
		UTextBlock* Count = MakeText(FText::GetEmpty(), EPTFont::Mono, 10, PTUIStyle::Hex(0xf1, 0xf3, 0xf8), TEXT("Bold"));
		if (UHorizontalBoxSlot* CountSlot = Row->AddChildToHorizontalBox(Count))
		{
			CountSlot->SetVerticalAlignment(VAlign_Center);
			CountSlot->SetPadding(FMargin(12.f, 0.f, 10.f, 0.f));
		}
		Button->SetContent(Row);
		if (UButtonSlot* RowSlot = Cast<UButtonSlot>(Button->GetContentSlot()))
		{
			RowSlot->SetHorizontalAlignment(HAlign_Fill);
		}
		if (UVerticalBoxSlot* ButtonSlot = Column->AddChildToVerticalBox(Button))
		{
			ButtonSlot->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));
		}
		LineButtons.Add(Button);
		LineMarks.Add(Mark.Value);
		LineIconFrames.Add(Icon.Value);
		LineIcons.Add(IconPicture);
		LineInitials.Add(Initial);
		LineLabels.Add(Name);
		LineSubs.Add(Sub);
		LineCounts.Add(Count);
	}

	// "Take everything by itself" is a VIP right (F16), shipped switched off: shown, dimmed, never a button.
	UTextBlock* Auto = MakeText(PTLootWindowPrivate::UI(TEXT("LootWindow.Auto")), EPTFont::Text, 10, PTUIStyle::Hex(0xc7, 0xd2, 0xec, 0.55f));
	if (UVerticalBoxSlot* AutoSlot = Column->AddChildToVerticalBox(Auto))
	{
		AutoSlot->SetHorizontalAlignment(HAlign_Right);
		AutoSlot->SetPadding(FMargin(2.f, 12.f, 2.f, 0.f));
	}

	UHorizontalBox* Buttons = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	const auto AddAction = [this, Buttons, &MakeButton, &MakeText](int32 Code, const TCHAR* Key, bool bMain, float Left)
	{
		const FSlateBrush Brush = PTUIStyle::Round(bMain ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.08f), 13.f, bMain ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.2f), 1.f);
		FButtonStyle Style;
		Style.SetNormal(Brush);
		Style.SetHovered(PTUIStyle::Round(bMain ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.14f), 13.f, FLinearColor::White, 1.f));
		Style.SetPressed(Brush);
		Style.SetDisabled(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.03f), 13.f, FLinearColor(1.f, 1.f, 1.f, 0.08f), 1.f));
		Style.SetNormalPadding(FMargin(14.f, 13.f));
		Style.SetPressedPadding(FMargin(14.f, 13.f));
		UPTIndexedButton* Button = MakeButton(Code, Style);
		UTextBlock* Label = MakeText(PTLootWindowPrivate::UI(Key), EPTFont::Text, 11, bMain ? PTUIStyle::Hex(0x1d, 0x15, 0x00) : PTUIStyle::Hex(0xf1, 0xf3, 0xf8), TEXT("Bold"));
		Label->SetJustification(ETextJustify::Center);
		Button->SetContent(Label);
		if (UHorizontalBoxSlot* ActionSlot = Buttons->AddChildToHorizontalBox(Button))
		{
			ActionSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			ActionSlot->SetPadding(FMargin(Left, 0.f, 0.f, 0.f));
		}
		return Button;
	};
	AddAction(TakeAllCode, TEXT("LootWindow.TakeAll"), true, 0.f);
	TakeMarkedButton = AddAction(TakeMarkedCode, TEXT("LootWindow.TakeMarked"), false, 8.f);
	if (UVerticalBoxSlot* ButtonsSlot = Column->AddChildToVerticalBox(Buttons))
	{
		ButtonsSlot->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));
	}
	UTextBlock* Hint = MakeText(PTLootWindowPrivate::UI(TEXT("LootWindow.Hint")), EPTFont::Text, 9, PTUIStyle::Label(), TEXT("Regular"));
	Hint->SetAutoWrapText(true);
	if (UVerticalBoxSlot* HintSlot = Column->AddChildToVerticalBox(Hint))
	{
		HintSlot->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));
	}
}

void UPTLootWindowWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		OfferHandle = Owner->OnLootOfferChanged.AddUObject(this, &ThisClass::Refresh);
	}
	// -PTLootPreview: the window by itself with made-up lines, to look at it (a local picture, then the game closes).
	if (FParse::Param(FCommandLine::Get(), TEXT("PTLootPreview")))
	{
		TArray<FPTItemGrant> Items;
		if (const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this))
		{
			for (int32 ItemId = 1; ItemId < 400 && Items.Num() < 4; ++ItemId)
			{
				if (Catalog->FindItem(ItemId))
				{
					FPTItemGrant Grant;
					Grant.ItemId = ItemId;
					Grant.Count = Items.Num() + 1;
					Items.Add(Grant);
				}
			}
		}
		const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
		ShowRows(BuildRows(Items, 520, [Catalog](int32 ItemId)
		{
			const FPTItemDefinition* Def = Catalog ? Catalog->FindItem(ItemId) : nullptr;
			return Def ? Def->GetDisplayName() : FText::GetEmpty();
		}), { true, false, true, false, false }, 1);
		SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		FTimerHandle ShotTimer;
		GetWorld()->GetTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateWeakLambda(this, []()
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/TamerOnline_Local/Loot/0.png"), true, false);
		}), 4.f, false);
		FTimerHandle ExitTimer;
		GetWorld()->GetTimerManager().SetTimer(ExitTimer, FTimerDelegate::CreateWeakLambda(this, []() { FPlatformMisc::RequestExit(false); }), 7.f, false);
	}
}

void UPTLootWindowWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnLootOfferChanged.Remove(OfferHandle);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ValidateTimer);
	}
	Super::NativeDestruct();
}

void UPTLootWindowWidget::Refresh()
{
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const FPTLootOffer* Offer = Owner ? Owner->GetLootOffer() : nullptr;
	UWorld* World = GetWorld();
	if (!Offer)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		if (World)
		{
			World->GetTimerManager().ClearTimer(ValidateTimer);
		}
		return;
	}
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (World && !World->GetTimerManager().IsTimerActive(ValidateTimer))
	{
		World->GetTimerManager().SetTimer(ValidateTimer, this, &ThisClass::Validate, ValidateInterval, true);
	}

	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	ShowRows(BuildRows(Offer->Items, Offer->Money, [Catalog](int32 ItemId)
	{
		const FPTItemDefinition* Def = Catalog ? Catalog->FindItem(ItemId) : nullptr;
		return Def ? Def->GetDisplayName() : FText::GetEmpty();
	}), Offer->Marked, Offer->Highlight);
	if (TakeMarkedButton)
	{
		TakeMarkedButton->SetIsEnabled(Offer->AnyMarked());
	}
}

void UPTLootWindowWidget::ShowRows(const TArray<FPTLootRow>& Rows, const TArray<bool>& Marked, int32 Highlight)
{
	bool bWaiting = false;
	for (int32 Index = 0; Index < LineButtons.Num(); ++Index)
	{
		const bool bShown = Rows.IsValidIndex(Index);
		LineButtons[Index]->SetVisibility(bShown ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (!bShown)
		{
			continue;
		}
		const FPTLootRow& Row = Rows[Index];
		const bool bMarked = Marked.IsValidIndex(Index) && Marked[Index];
		LineButtons[Index]->SetStyle(PTLootWindowPrivate::Line(bMarked, Index == Highlight));
		LineMarks[Index]->SetBrush(bMarked ? PTUIStyle::Round(PTUIStyle::Gold(), 7.f, PTUIStyle::Gold(), 2.f)
			: PTUIStyle::Round(FLinearColor::Transparent, 7.f, FLinearColor(1.f, 1.f, 1.f, 0.3f), 2.f));
		// The item's picture where this machine has one (local, never committed); otherwise the square takes the kind's
		// colour and the name's first letter.
		if (UTexture2D* Picture = Row.ItemId > 0 ? PTCreatureArt::GetItemIcon(Row.ItemId) : nullptr)
		{
			FSlateBrush Brush;
			Brush.SetResourceObject(Picture);
			Brush.ImageSize = FVector2D(28.f, 28.f);
			LineIcons[Index]->SetBrush(Brush);
			LineIcons[Index]->SetDesiredSizeOverride(FVector2D(28.f, 28.f));
			LineIcons[Index]->SetVisibility(ESlateVisibility::HitTestInvisible);
			LineInitials[Index]->SetText(FText::GetEmpty());
		}
		else
		{
			bWaiting |= Row.ItemId > 0;
			LineIcons[Index]->SetVisibility(ESlateVisibility::Collapsed);
			LineInitials[Index]->SetText(FText::FromString(Row.Name.ToString().Left(1).ToUpper()));
		}
		LineIconFrames[Index]->SetBrush(PTUIStyle::Round(Row.bMoney ? PTUIStyle::Hex(0xd7, 0xa2, 0x1a) : PTUIStyle::Hex(0x4b, 0x56, 0x74), 14.f));
		LineLabels[Index]->SetText(Row.Name);
		LineLabels[Index]->SetColorAndOpacity(FSlateColor(Row.bMoney ? PTUIStyle::Gold() : PTUIStyle::Hex(0xf1, 0xf3, 0xf8)));
		LineSubs[Index]->SetText(Row.Sub);
		LineSubs[Index]->SetVisibility(Row.Sub.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		LineCounts[Index]->SetText(Row.Count);
	}
	// A line whose picture was not in memory yet: look again a few times (a machine with no pictures stops soon).
	UWorld* World = GetWorld();
	if (bWaiting && World && PictureTries < 5)
	{
		++PictureTries;
		ShownRows = Rows;
		ShownMarked = Marked;
		ShownHighlight = Highlight;
		World->GetTimerManager().SetTimer(PictureTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			const TArray<FPTLootRow> Again = ShownRows;
			const TArray<bool> AgainMarked = ShownMarked;
			ShowRows(Again, AgainMarked, ShownHighlight);
		}), 0.4f, false);
	}
	else if (!bWaiting)
	{
		PictureTries = 0;
	}
}

void UPTLootWindowWidget::Validate()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->ValidateLootOffer();
	}
}

void UPTLootWindowWidget::HandleClicked(int32 Code)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner)
	{
		return;
	}
	switch (Code)
	{
	case TakeAllCode:
		Owner->RequestTakeLoot(/*bAll*/ true);
		break;
	case TakeMarkedCode:
		Owner->RequestTakeLoot(/*bAll*/ false);
		break;
	case CloseCode:
		Owner->CloseLootOffer();
		break;
	default:
		Owner->ToggleLootMark(Code);
		break;
	}
}
