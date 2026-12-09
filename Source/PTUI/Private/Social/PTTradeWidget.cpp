// Copyright TamerOnline. All Rights Reserved.

#include "Social/PTTradeWidget.h"
#include "Common/PTIndexedButton.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTWalletComponent.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Creatures/PTCreatureArt.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTSpeciesData.h"
#include "Engine/Texture2D.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/ScrollBox.h"
#include "Components/WrapBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

namespace PTTradeUi
{
	const FLinearColor White = PTUIStyle::Hex(0xf1, 0xf3, 0xf8);
	const FLinearColor Soft = PTUIStyle::Hex(0xc7, 0xd2, 0xec);
	constexpr int64 MoneyStep = 100;

	FText UiText(const TCHAR* Key)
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

	FText CreatureName(const UObject* Context, int32 SpeciesId, const FString& Nickname, bool bShiny)
	{
		UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(Context);
		const UPTSpeciesData* Species = Catalog ? Catalog->FindLoadedSpecies(SpeciesId) : nullptr;
		const FText Kind = Species ? Species->GetDisplayName() : FText::AsNumber(SpeciesId);
		const FText Name = Nickname.IsEmpty() ? Kind : FText::Format(UiText(TEXT("Trade.CreatureName")), FText::AsCultureInvariant(Nickname), Kind);
		return bShiny ? FText::Format(UiText(TEXT("Trade.Shiny")), Name) : Name;
	}

	FLinearColor ItemColour(const UObject* Context, int32 ItemId)
	{
		const UPTItemSubsystem* Items = UPTItemSubsystem::Get(Context);
		const FPTItemDefinition* Item = Items ? Items->FindItem(ItemId) : nullptr;
		switch (Item ? Item->Rarity : EPTItemRarity::Common)
		{
		case EPTItemRarity::Uncommon: return PTUIStyle::HealthGreen();
		case EPTItemRarity::Rare: return PTUIStyle::ManaBlue();
		case EPTItemRarity::Epic: return PTUIStyle::Hex(0xb5, 0x8c, 0xff);
		case EPTItemRarity::Legendary: return PTUIStyle::Hex(0xff, 0xb5, 0x47);
		default: return PTUIStyle::Hex(0xc9, 0xd1, 0xe0);
		}
	}
	FText ItemName(const UObject* Context, int32 ItemId)
	{
		const UPTItemSubsystem* Items = UPTItemSubsystem::Get(Context);
		const FPTItemDefinition* Item = Items ? Items->FindItem(ItemId) : nullptr;
		return Item ? Item->GetDisplayName() : FText::AsNumber(ItemId);
	}
}

TArray<FPTTradeLine> UPTTradeWidget::Change(const TArray<FPTTradeLine>& Offer, const FGuid& Instance, int32 ItemId, int32 Have, int32 Delta, int32 MaxLines)
{
	TArray<FPTTradeLine> Result = Offer;
	const int32 Found = Result.IndexOfByPredicate([&Instance](const FPTTradeLine& Line) { return Line.InstanceId == Instance; });
	const int32 Current = Found != INDEX_NONE ? Result[Found].Count : 0;
	const int32 Wanted = FMath::Clamp(Current + Delta, 0, FMath::Max(Have, 0));
	if (Wanted == 0)
	{
		if (Found != INDEX_NONE)
		{
			Result.RemoveAt(Found);
		}
	}
	else if (Found != INDEX_NONE)
	{
		Result[Found].Count = Wanted;
	}
	else if (Result.Num() < MaxLines)
	{
		FPTTradeLine Line;
		Line.InstanceId = Instance;
		Line.ItemId = ItemId;
		Line.Count = Wanted;
		Result.Add(Line);
	}
	return Result;
}

void UPTTradeWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTTradeWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		ViewHandle = Owner->OnTradeView.AddUObject(this, &ThisClass::HandleView);
		CloseHandle = Owner->OnPanelShouldClose.AddUObject(this, &ThisClass::HandlePanelShouldClose);
	}
	// -PTTradePreview=<seconds>: the window shows by itself then, with a made-up partner (a picture; nothing is sent).
	float PreviewSeconds = 0.f;
	if (GetWorld() && FParse::Value(FCommandLine::Get(), TEXT("PTTradePreview="), PreviewSeconds) && PreviewSeconds > 0.f)
	{
		FTimerHandle PreviewTimer;
		GetWorld()->GetTimerManager().SetTimer(PreviewTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
			{
				FPTTradeView View;
				View.bOpen = true;
				View.Partner = TEXT("Rafa");
				FPTTradeLine Line;
				Line.ItemId = 11;
				Line.Count = 3;
				View.Theirs.Add(Line);
				View.TheirMoney = 250;
				FPTTradeCreature Offered;
				Offered.SpeciesId = 16;
				Offered.Nickname = TEXT("Pena");
				Offered.bShiny = true;
				View.TheirCreatures.Add(Offered);
				View.bTheirsReady = true;
				Owner->ClientTradeView_Implementation(View);
			}
		}), PreviewSeconds, false);
	}
}

void UPTTradeWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnTradeView.Remove(ViewHandle);
		Owner->OnPanelShouldClose.Remove(CloseHandle);
		if (bOpen)
		{
			Owner->PopUiList(this);
			Owner->SetFullScreenUi(this, false);
			Owner->NotifyPanelClosed(this);
		}
	}
	bOpen = false;
	Super::NativeDestruct();
}

void UPTTradeWidget::BuildLayout()
{
	using namespace PTTradeUi;
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	UBorder* Shade = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Shade->SetBrushColor(PTUIStyle::Hex(0x06, 0x0a, 0x16, 0.55f));
	if (UOverlaySlot* ShadeSlot = Root->AddChildToOverlay(Shade))
	{
		ShadeSlot->SetHorizontalAlignment(HAlign_Fill);
		ShadeSlot->SetVerticalAlignment(VAlign_Fill);
	}
	// Canvas dimensions are UMG units; scale the complete composition on smaller viewports.
	UScaleBox* Scale = WidgetTree->ConstructWidget<UScaleBox>();
	Scale->SetStretch(EStretch::ScaleToFit);
	Root->AddChildToOverlay(Scale);
	USizeBox* Design = WidgetTree->ConstructWidget<USizeBox>();
	Design->SetWidthOverride(1600.f);
	Design->SetHeightOverride(900.f);
	Scale->SetContent(Design);
	UOverlay* Stage = WidgetTree->ConstructWidget<UOverlay>();
	Design->SetContent(Stage);
	USizeBox* Width = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Width->SetWidthOverride(1240.f);
	Width->SetMaxDesiredHeight(800.f);
	if (UOverlaySlot* PanelSlot = Stage->AddChildToOverlay(Width))
	{
		PanelSlot->SetHorizontalAlignment(HAlign_Center);
		PanelSlot->SetVerticalAlignment(VAlign_Top);
		PanelSlot->SetPadding(FMargin(0.f, 50.f, 0.f, 0.f));
	}
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Panel->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(9, 14, 30, 0.95f), 26.f, PTUIStyle::Cyan(0.32f), 1.f));
	Panel->SetPadding(FMargin(26.f));
	Width->AddChild(Panel);
	UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	Panel->SetContent(Scroll);
	Scroll->AddChild(Page);
	const auto MakeText = [this](const FText& Content, EPTFont Font, int32 Points, const FLinearColor& Colour, FName Weight = TEXT("SemiBold"))
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Content);
		Block->SetColorAndOpacity(FSlateColor(Colour));
		PTUIStyle::SetFont(Block, Font, Points, Weight);
		return Block;
	};
	const auto MakeButton = [this, &MakeText](int32 Index, const FText& Label, const FLinearColor& Fill, const FLinearColor& Ink, UTextBlock** OutLabel = nullptr, UBorder** OutFrame = nullptr)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(ClearButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrush(PTUIStyle::Round(Fill, 14.f, FLinearColor(1.f, 1.f, 1.f, 0.15f), 1.f));
		Frame->SetPadding(FMargin(18.f, 15.f));
		Frame->SetHorizontalAlignment(HAlign_Center);
		UTextBlock* Text = MakeText(Label, EPTFont::Text, 12, Ink);
		Frame->SetContent(Text);
		Button->SetContent(Frame);
		if (OutLabel)
		{
			*OutLabel = Text;
		}
		if (OutFrame)
		{
			*OutFrame = Frame;
		}
		return Button;
	};

	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Page->AddChildToVerticalBox(TitleRow);
	Title = MakeText(FText::GetEmpty(), EPTFont::Display, 36, White, TEXT("Bold"));
	Title->SetAutoWrapText(true);
	if (UHorizontalBoxSlot* TitleSlot = TitleRow->AddChildToHorizontalBox(Title))
	{
		TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	TitleRow->AddChildToHorizontalBox(PTUIStyle::MakeCloseButton(WidgetTree, CancelIndex, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked)));


	Page->AddChildToVerticalBox(MakeText(UiText(TEXT("Trade.Nearby")).ToUpper(), EPTFont::Mono, 8, PTUIStyle::Label()));
	UHorizontalBox* Columns = WidgetTree->ConstructWidget<UHorizontalBox>();
	Page->AddChildToVerticalBox(Columns)->SetPadding(FMargin(0.f, 18.f));
	const auto MakeSide = [this, Columns, &MakeText](UBorder*& Frame, UTextBlock*& Heading, UTextBlock*& State, UBorder*& Badge, UWrapBox*& Grid)
	{
		Frame = WidgetTree->ConstructWidget<UBorder>();
		Frame->SetPadding(FMargin(20.f));
		Columns->AddChildToHorizontalBox(Frame)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>();
		Frame->SetContent(Content);
		UHorizontalBox* Top = WidgetTree->ConstructWidget<UHorizontalBox>();
		Content->AddChildToVerticalBox(Top);
		Heading = MakeText(FText::GetEmpty(), EPTFont::Display, 20, White);
		Heading->SetAutoWrapText(true);
		Top->AddChildToHorizontalBox(Heading)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		Badge = WidgetTree->ConstructWidget<UBorder>();
		Badge->SetPadding(FMargin(12.f, 7.f));
		State = MakeText(FText::GetEmpty(), EPTFont::Mono, 9, Soft, TEXT("Bold"));
		Badge->SetContent(State);
		Top->AddChildToHorizontalBox(Badge);
		USizeBox* GridWidth = WidgetTree->ConstructWidget<USizeBox>();
		GridWidth->SetWidthOverride(312.f);
		Grid = WidgetTree->ConstructWidget<UWrapBox>();
		Grid->SetInnerSlotPadding(FVector2D(12.f, 12.f));
		Grid->SetExplicitWrapSize(true);
		Grid->SetWrapSize(312.f);
		GridWidth->SetContent(Grid);
		UVerticalBoxSlot* GridSlot = Content->AddChildToVerticalBox(GridWidth);
		GridSlot->SetHorizontalAlignment(HAlign_Left);
		GridSlot->SetPadding(FMargin(0.f, 14.f));
		return Content;
	};
	UBorder* MyFrame = nullptr;
	UBorder* MyBadge = nullptr;
	UTextBlock* MyHeading = nullptr;
	UTextBlock* MyState = nullptr;
	UWrapBox* MyGrid = nullptr;
	UVerticalBox* Left = MakeSide(MyFrame, MyHeading, MyState, MyBadge, MyGrid);
	MineFrame = MyFrame;
	MineBadge = MyBadge;
	MineState = MyState;
	MineGrid = MyGrid;
	MyHeading->SetText(UiText(TEXT("Trade.You")).ToUpper());
	USizeBox* Gap = WidgetTree->ConstructWidget<USizeBox>();
	Gap->SetWidthOverride(80.f);
	UTextBlock* Exchange = MakeText(UiText(TEXT("Trade.Exchange")), EPTFont::Display, 33, PTUIStyle::Gold());
	Exchange->SetJustification(ETextJustify::Center);
	Gap->SetContent(Exchange);
	Columns->AddChildToHorizontalBox(Gap)->SetVerticalAlignment(VAlign_Center);
	UBorder* TheirFrame = nullptr;
	UBorder* TheirBadge = nullptr;
	UTextBlock* TheirHeading = nullptr;
	UTextBlock* TheirState = nullptr;
	UWrapBox* TheirGrid = nullptr;
	UVerticalBox* Right = MakeSide(TheirFrame, TheirHeading, TheirState, TheirBadge, TheirGrid);
	TheirsFrame = TheirFrame;
	TheirsBadge = TheirBadge;
	TheirsState = TheirState;
	TheirsGrid = TheirGrid;
	TheirsText = TheirHeading;

	UBorder* MoneyFrame = WidgetTree->ConstructWidget<UBorder>();
	MoneyFrame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.05f), 12.f, FLinearColor(1.f, 1.f, 1.f, 0.12f), 1.f));
	Left->AddChildToVerticalBox(MoneyFrame);
	UHorizontalBox* MoneyRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	MoneyFrame->SetContent(MoneyRow);
	MoneyRow->AddChildToHorizontalBox(MakeButton(MoneyLess, UiText(TEXT("Trade.MoneyLess")), FLinearColor::Transparent, White));
	MoneyText = MakeText(FText::GetEmpty(), EPTFont::Display, 17, PTUIStyle::Gold());
	MoneyText->SetAutoWrapText(true);
	UHorizontalBoxSlot* MoneySlot = MoneyRow->AddChildToHorizontalBox(MoneyText);
	MoneySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	MoneySlot->SetVerticalAlignment(VAlign_Center);
	MoneyRow->AddChildToHorizontalBox(MakeButton(MoneyMore, UiText(TEXT("Trade.MoneyMore")), FLinearColor::Transparent, White));
	UBorder* TheirMoneyFrame = WidgetTree->ConstructWidget<UBorder>();
	TheirMoneyFrame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.05f), 12.f, FLinearColor(1.f, 1.f, 1.f, 0.12f), 1.f));
	TheirMoneyFrame->SetPadding(FMargin(14.f, 10.f));
	TheirMoneyText = MakeText(FText::GetEmpty(), EPTFont::Display, 17, Soft);
	TheirMoneyFrame->SetContent(TheirMoneyText);
	Right->AddChildToVerticalBox(TheirMoneyFrame);
	TheirsList = WidgetTree->ConstructWidget<UVerticalBox>();
	Right->AddChildToVerticalBox(TheirsList);

	UHorizontalBox* Footer = WidgetTree->ConstructWidget<UHorizontalBox>();
	Page->AddChildToVerticalBox(Footer);
	UVerticalBox* Bag = WidgetTree->ConstructWidget<UVerticalBox>();
	UHorizontalBoxSlot* BagSlot = Footer->AddChildToHorizontalBox(Bag);
	BagSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	BagSlot->SetPadding(FMargin(0.f, 0.f, 24.f, 0.f));
	Bag->AddChildToVerticalBox(MakeText(UiText(TEXT("Trade.Bag")).ToUpper(), EPTFont::Mono, 8, PTUIStyle::Label(), TEXT("Bold")));
	BagGrid = WidgetTree->ConstructWidget<UWrapBox>();
	BagGrid->SetInnerSlotPadding(FVector2D(PTUIStyle::TradeBagGap, PTUIStyle::TradeBagGap));
	BagGrid->SetExplicitWrapSize(true);
	BagGrid->SetWrapSize(744.f);
	Bag->AddChildToVerticalBox(BagGrid)->SetPadding(FMargin(0.f, 10.f));
	SelectedItemText = MakeText(FText::GetEmpty(), EPTFont::Text, PTUIStyle::TradeBagTextFont, Soft);
	SelectedItemText->SetAutoWrapText(true);
	Bag->AddChildToVerticalBox(SelectedItemText);
	MineList = WidgetTree->ConstructWidget<UVerticalBox>();
	USizeBox* CreatureHeight = WidgetTree->ConstructWidget<USizeBox>();
	CreatureHeight->SetMaxDesiredHeight(140.f);
	UScrollBox* CreatureScroll = WidgetTree->ConstructWidget<UScrollBox>();
	CreatureHeight->SetContent(CreatureScroll);
	CreatureScroll->AddChild(MineList);
	Bag->AddChildToVerticalBox(CreatureHeight);
	USizeBox* ActionsWidth = WidgetTree->ConstructWidget<USizeBox>();
	ActionsWidth->SetWidthOverride(420.f);
	Footer->AddChildToHorizontalBox(ActionsWidth)->SetVerticalAlignment(VAlign_Bottom);
	UVerticalBox* Actions = WidgetTree->ConstructWidget<UVerticalBox>();
	ActionsWidth->SetContent(Actions);
	StatusText = MakeText(FText::GetEmpty(), EPTFont::Text, 11, PTUIStyle::Label());
	StatusText->SetAutoWrapText(true);
	Actions->AddChildToVerticalBox(StatusText);
	UVerticalBox* Buttons = WidgetTree->ConstructWidget<UVerticalBox>();
	if (UVerticalBoxSlot* ButtonsSlot = Actions->AddChildToVerticalBox(Buttons))
	{
		ButtonsSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
	}
	const auto AddButton = [Buttons](UWidget* Button)
	{
		if (UVerticalBoxSlot* ButtonSlot = Buttons->AddChildToVerticalBox(Button))
		{
			ButtonSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			ButtonSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
		}
	};
	AddButton(MakeButton(CancelIndex, UiText(TEXT("Trade.Cancel")), FLinearColor(1.f, 1.f, 1.f, 0.04f), White));
	UTextBlock* Ready = nullptr;
	AddButton(MakeButton(ReadyIndex, UiText(TEXT("Trade.Ready")), PTUIStyle::Gold(0.25f), White, &Ready));
	ReadyLabel = Ready;
	UBorder* ConfirmBox = nullptr;
	UTextBlock* ConfirmText = nullptr;
	AddButton(MakeButton(ConfirmIndex, UiText(TEXT("Trade.Confirm")), PTUIStyle::Gold(), PTUIStyle::Ink(), &ConfirmText, &ConfirmBox));
	ConfirmFrame = ConfirmBox;
	ConfirmLabel = ConfirmText;
}

void UPTTradeWidget::HandleView()
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner)
	{
		return;
	}
	const bool bShould = Owner->GetTradeView().bOpen;
	if (bShould != bOpen)
	{
		bOpen = bShould;
		SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		Owner->SetFullScreenUi(this, bOpen);
		if (bOpen)
		{
			Owner->NotifyPanelOpened(this, TEXT("Full"));
			Highlight = 0;
			FPTUiListHandler Handler;
			Handler.Move = [this](int32 Delta) { Highlight = FMath::Clamp(Highlight + Delta, 0, FMath::Max(Stacks.Num() - 1, 0)); Refresh(); };
			Handler.Side = [this](int32 Delta) { StepRow(Highlight, Delta); };
			Handler.Page = [this](int32 Delta) { StepMoney(Delta); };
			Handler.Activate = [this]() { Primary(); };
			Owner->PushUiList(this, MoveTemp(Handler));
		}
		else
		{
			Owner->PopUiList(this);
			Owner->NotifyPanelClosed(this);
		}
	}
	if (bOpen && GetWorld())
	{
		// Not inside the click that asked for it (the rows are made again).
		GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]() { if (bOpen) { Refresh(); } }));
	}
}

void UPTTradeWidget::HandlePanelShouldClose(const UObject* Panel)
{
	if (Panel == this && bOpen)
	{
		if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
		{
			Owner->ServerTradeCancel();
		}
	}
}

void UPTTradeWidget::Refresh()
{
	using namespace PTTradeUi;
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	if (!Owner || !PS)
	{
		return;
	}
	const FPTTradeView& View = Owner->GetTradeView();
	Title->SetText(FText::Format(UiText(TEXT("Trade.With")), FText::AsCultureInvariant(View.Partner)).ToUpper());

	bPictureMissing = false;
	// What this character can give: its tradable stacks (the server checks again).
	Stacks.Reset();
	const UPTItemSubsystem* Items = UPTItemSubsystem::Get(this);
	if (const UPTInventoryComponent* Inventory = PS->GetInventory())
	{
		for (const FPTItemInstance& Item : Inventory->GetItems())
		{
			if (Stacks.Num() < MaxRows && PTTrade::IsTradable(Item, Items ? Items->FindItem(Item.ItemId) : nullptr))
			{
				Stacks.Add(Item);
			}
		}
	}
	Highlight = FMath::Clamp(Highlight, 0, FMath::Max(Stacks.Num() - 1, 0));
	MineList->ClearChildren();

	SelectedItemText->SetText(UiText(TEXT("Trade.Nothing")));
	if (Stacks.IsValidIndex(Highlight))
	{
		const FPTItemInstance& SelectedItem = Stacks[Highlight];
		const FPTTradeLine* SelectedLine = View.Mine.FindByPredicate([&SelectedItem](const FPTTradeLine& Line) { return Line.InstanceId == SelectedItem.InstanceId; });
		SelectedItemText->SetText(FText::Format(UiText(TEXT("Trade.Line")), ItemName(this, SelectedItem.ItemId),
			FText::AsNumber(SelectedLine ? SelectedLine->Count : 0), FText::AsNumber(SelectedItem.Count)));
	}
	BagGrid->ClearChildren();
	for (int32 Row = 0; Row < Stacks.Num(); ++Row)
	{
		const FPTItemInstance& Item = Stacks[Row];
		const FPTTradeLine* Line = View.Mine.FindByPredicate([&Item](const FPTTradeLine& Each) { return Each.InstanceId == Item.InstanceId; });
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
		Size->SetWidthOverride(PTUIStyle::TradeBagCellSize);
		UVerticalBox* Cell = WidgetTree->ConstructWidget<UVerticalBox>();
		Size->SetContent(Cell);
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>();
		Frame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.04f), PTUIStyle::TradeBagRadius,
			Row == Highlight ? PTUIStyle::Cyan() : Line ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.12f), Row == Highlight || Line ? 2.f : 1.f));
		Frame->SetPadding(FMargin(0.f));
		Frame->SetToolTipText(FText::Format(UiText(TEXT("Trade.Line")), ItemName(this, Item.ItemId),
			FText::AsNumber(Line ? Line->Count : 0), FText::AsNumber(Item.Count)));
		USizeBox* PictureSize = WidgetTree->ConstructWidget<USizeBox>();
		PictureSize->SetWidthOverride(PTUIStyle::TradeBagCellSize);
		PictureSize->SetHeightOverride(PTUIStyle::TradeBagCellSize);
		UOverlay* Picture = WidgetTree->ConstructWidget<UOverlay>();
		PictureSize->SetContent(Frame);
		Frame->SetContent(Picture);
		UHorizontalBox* Icon = WidgetTree->ConstructWidget<UHorizontalBox>();
		AddItemPicture(Icon, Item.ItemId, 38.f);
		UOverlaySlot* IconSlot = Picture->AddChildToOverlay(Icon);
		IconSlot->SetHorizontalAlignment(HAlign_Center);
		IconSlot->SetVerticalAlignment(VAlign_Center);
		UTextBlock* Count = WidgetTree->ConstructWidget<UTextBlock>();
		Count->SetText(FText::Format(UiText(TEXT("Trade.Count")), FText::AsNumber(Line ? Line->Count : 0), FText::AsNumber(Item.Count)));
		PTUIStyle::SetFont(Count, EPTFont::Mono, PTUIStyle::TradeBagCountFont, TEXT("Bold"));
		Count->SetColorAndOpacity(White);
		UOverlaySlot* CountSlot = Picture->AddChildToOverlay(Count);
		CountSlot->SetHorizontalAlignment(HAlign_Right);
		CountSlot->SetVerticalAlignment(VAlign_Bottom);
		CountSlot->SetPadding(FMargin(3.f));
		// The canvas's whole 60px cell is clickable, using the same +1 request as the old small plus button.
		UPTIndexedButton* Add = WidgetTree->ConstructWidget<UPTIndexedButton>();
		Add->Setup(Row * 2 + 1, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Add->SetStyle(ClearButton());
		if (UButtonSlot* Content = Cast<UButtonSlot>(Add->SetContent(PictureSize)))
		{
			Content->SetPadding(FMargin(0.f));
		}
		Cell->AddChildToVerticalBox(Add);
		// Quantity changes for the selected stack stay below the grid, so every grid row keeps the canvas pitch.
		if (Row == Highlight)
		{
			UPTIndexedButton* Less = WidgetTree->ConstructWidget<UPTIndexedButton>();
			Less->Setup(Row * 2, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
			Less->SetStyle(ClearButton());
			USizeBox* LessSize = WidgetTree->ConstructWidget<USizeBox>();
			LessSize->SetWidthOverride(PTUIStyle::TradeBagCellSize);
			LessSize->SetHeightOverride(PTUIStyle::TradeBagStepHeight);
			UBorder* LessFrame = WidgetTree->ConstructWidget<UBorder>();
			LessFrame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.05f), PTUIStyle::TradeBagRadius));
			LessFrame->SetVerticalAlignment(VAlign_Center);
			UTextBlock* Glyph = WidgetTree->ConstructWidget<UTextBlock>();
			Glyph->SetText(UiText(TEXT("Trade.Less")));
			Glyph->SetJustification(ETextJustify::Center);
			Glyph->SetColorAndOpacity(Soft);
			PTUIStyle::SetFont(Glyph, EPTFont::Display, 18, TEXT("Bold"));
			LessFrame->SetContent(Glyph);
			LessSize->SetContent(LessFrame);
			if (UButtonSlot* Content = Cast<UButtonSlot>(Less->SetContent(LessSize)))
			{
				Content->SetPadding(FMargin(0.f));
			}
			UVerticalBoxSlot* LessSlot = MineList->AddChildToVerticalBox(Less);
			LessSlot->SetHorizontalAlignment(HAlign_Left);
			LessSlot->SetPadding(FMargin(0.f, 0.f, 0.f, PTUIStyle::TradeBagGap));
		}
		BagGrid->AddChildToWrapBox(Size);
	}
	// Six visible cells like the canvas, with further server-approved lines wrapping below them.
	const auto OfferCells = [this](UWrapBox* Grid, const TArray<FPTTradeLine>& Offer)
	{
		Grid->ClearChildren();
		for (int32 Index = 0; Index < FMath::Max(6, Offer.Num()); ++Index)
		{
			const FPTTradeLine* Line = Offer.IsValidIndex(Index) ? &Offer[Index] : nullptr;
			USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
			Size->SetWidthOverride(96.f);
			Size->SetHeightOverride(96.f);
			UBorder* Frame = WidgetTree->ConstructWidget<UBorder>();
			Frame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.04f), 18.f,
				Line ? ItemColour(this, Line->ItemId) : FLinearColor(1.f, 1.f, 1.f, 0.12f), 1.f));
			Frame->SetPadding(FMargin(0.f));
			Size->SetContent(Frame);
			UOverlay* Cell = WidgetTree->ConstructWidget<UOverlay>();
			Frame->SetContent(Cell);
			Frame->SetToolTipText(UiText(TEXT("Trade.Empty")));
			if (Line)
			{
				Frame->SetToolTipText(FText::Format(UiText(TEXT("Trade.TheirLine")), FText::AsNumber(Line->Count), ItemName(this, Line->ItemId)));
				UHorizontalBox* Icon = WidgetTree->ConstructWidget<UHorizontalBox>();
				AddItemPicture(Icon, Line->ItemId, 58.f);
				UOverlaySlot* IconSlot = Cell->AddChildToOverlay(Icon);
				IconSlot->SetHorizontalAlignment(HAlign_Center);
				IconSlot->SetVerticalAlignment(VAlign_Center);
				UTextBlock* Count = WidgetTree->ConstructWidget<UTextBlock>();
				Count->SetText(FText::AsNumber(Line->Count));
				Count->SetColorAndOpacity(White);
				PTUIStyle::SetFont(Count, EPTFont::Mono, 9, TEXT("Bold"));
				UOverlaySlot* CountSlot = Cell->AddChildToOverlay(Count);
				CountSlot->SetHorizontalAlignment(HAlign_Right);
				CountSlot->SetVerticalAlignment(VAlign_Bottom);
				CountSlot->SetPadding(FMargin(7.f, 5.f));
				// Item names remain readable without a mouse tooltip.
				UTextBlock* Name = WidgetTree->ConstructWidget<UTextBlock>();
				Name->SetText(ItemName(this, Line->ItemId));
				Name->SetAutoWrapText(true);
				Name->SetColorAndOpacity(Soft);
				PTUIStyle::SetFont(Name, EPTFont::Text, 8);
				USizeBox* NameSize = WidgetTree->ConstructWidget<USizeBox>();
				NameSize->SetWidthOverride(84.f);
				NameSize->SetHeightOverride(28.f);
				NameSize->SetClipping(EWidgetClipping::ClipToBounds);
				NameSize->SetContent(Name);
				UOverlaySlot* NameSlot = Cell->AddChildToOverlay(NameSize);
				NameSlot->SetHorizontalAlignment(HAlign_Left);
				NameSlot->SetVerticalAlignment(VAlign_Top);
				NameSlot->SetPadding(FMargin(6.f, 4.f));
			}
			Grid->AddChildToWrapBox(Size);
		}
	};
	OfferCells(MineGrid, View.Mine);
	OfferCells(TheirsGrid, View.Theirs);
	if (Stacks.IsEmpty())
	{
		UTextBlock* None = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		None->SetText(UiText(TEXT("Trade.Nothing")));
		None->SetColorAndOpacity(FSlateColor(PTUIStyle::Label()));
		PTUIStyle::SetFont(None, EPTFont::Text, 11);
		MineList->AddChildToVerticalBox(None);
	}
	// The creatures this character could give (the server checks again: never the one out, never the last of the team).
	Creatures.Reset();
	for (const UPTCreatureTeamComponent* List : { PS->GetCreatureTeam(), PS->GetCreatureDepot() })
	{
		for (const FPTCreatureInstance& Record : List ? List->GetRecords() : TArray<FPTCreatureInstance>())
		{
			if (Record.InstanceId != PS->GetActiveInstanceId())
			{
				Creatures.Add(Record);
			}
		}
	}
	if (!Creatures.IsEmpty())
	{
		UTextBlock* Heading = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Heading->SetText(UiText(TEXT("Trade.Creatures")).ToUpper());
		Heading->SetColorAndOpacity(FSlateColor(PTUIStyle::Label()));
		PTUIStyle::SetFont(Heading, EPTFont::Mono, 8, TEXT("Bold"));
		if (UVerticalBoxSlot* HeadingSlot = MineList->AddChildToVerticalBox(Heading))
		{
			HeadingSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 4.f));
		}
	}
	for (int32 Line = 0; Line < Creatures.Num(); ++Line)
	{
		const FPTCreatureInstance& Record = Creatures[Line];
		const bool bOffered = View.MyCreatures.ContainsByPredicate([&Record](const FPTTradeCreature& Each) { return Each.InstanceId == Record.InstanceId; });
		UPTIndexedButton* Toggle = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Toggle->Setup(FirstCreature + Line, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Toggle->SetStyle(ClearButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrush(PTUIStyle::Round(bOffered ? PTUIStyle::Gold(0.14f) : FLinearColor(1.f, 1.f, 1.f, 0.03f), 10.f,
			bOffered ? PTUIStyle::Gold(0.7f) : FLinearColor::Transparent, 1.f));
		Frame->SetPadding(FMargin(10.f, 6.f));
		UTextBlock* Words = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Words->SetText(FText::Format(UiText(bOffered ? TEXT("Trade.CreatureGiven") : TEXT("Trade.CreatureOffer")), CreatureName(this, Record.SpeciesId, Record.Nickname, Record.bShiny)));
		Words->SetColorAndOpacity(FSlateColor(bOffered ? White : Soft));
		PTUIStyle::SetFont(Words, EPTFont::Text, PTUIStyle::TradeBagTextFont, TEXT("SemiBold"));
		Frame->SetContent(Words);
		Frame->SetVerticalAlignment(VAlign_Center);
		USizeBox* RowSize = WidgetTree->ConstructWidget<USizeBox>();
		RowSize->SetMinDesiredHeight(PTUIStyle::TradeBagCellSize);
		RowSize->SetContent(Frame);
		if (UButtonSlot* Content = Cast<UButtonSlot>(Toggle->SetContent(RowSize)))
		{
			Content->SetPadding(FMargin(0.f));
		}
		if (UVerticalBoxSlot* LineSlot = MineList->AddChildToVerticalBox(Toggle))
		{
			LineSlot->SetPadding(FMargin(0.f, 0.f, 0.f, PTUIStyle::TradeBagGap));
		}
	}
	const int64 Balance = PS->GetWallet() ? PS->GetWallet()->GetBalance() : 0;
	MoneyText->SetText(FText::Format(UiText(TEXT("Trade.Money")), FText::AsNumber(View.MyMoney), FText::AsNumber(Balance)));

	TheirsText->SetText(FText::Format(UiText(TEXT("Trade.TheyGive")), FText::AsCultureInvariant(View.Partner)).ToUpper());
	TheirMoneyText->SetText(FText::Format(UiText(TEXT("Trade.TheirMoney")), FText::AsNumber(View.TheirMoney)));
	TheirsList->ClearChildren();
	for (const FPTTradeCreature& Creature : View.TheirCreatures)
	{
		UTextBlock* Words = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Words->SetText(FText::Format(UiText(TEXT("Trade.TheirCreature")), CreatureName(this, Creature.SpeciesId, Creature.Nickname, Creature.bShiny)));
		Words->SetColorAndOpacity(FSlateColor(PTUIStyle::Gold()));
		PTUIStyle::SetFont(Words, EPTFont::Text, 12, TEXT("SemiBold"));
		if (UVerticalBoxSlot* RowSlot = TheirsList->AddChildToVerticalBox(Words))
		{
			RowSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
		}
	}
	// A species whose data is not in memory yet (the other side's creature): load it, then draw again.
	TArray<int32> MissingSpecies;
	UPTCreatureDataSubsystem* CreatureCatalog = UPTCreatureDataSubsystem::Get(this);
	for (const FPTTradeCreature& Creature : View.TheirCreatures)
	{
		if (CreatureCatalog && !CreatureCatalog->FindLoadedSpecies(Creature.SpeciesId))
		{
			MissingSpecies.AddUnique(Creature.SpeciesId);
		}
	}
	if (!MissingSpecies.IsEmpty())
	{
		CreatureCatalog->RequestSpecies(MissingSpecies, [WeakThis = TWeakObjectPtr<ThisClass>(this)]() { if (WeakThis.IsValid()) { WeakThis->Refresh(); } });
	}
	// A picture that was not loaded yet: draw again a moment later (once per refresh).
	if (bPictureMissing && GetWorld())
	{
		bPictureMissing = false;
		FTimerHandle Again;
		GetWorld()->GetTimerManager().SetTimer(Again, FTimerDelegate::CreateWeakLambda(this, [this]() { Refresh(); }), 0.5f, false);
	}
	const bool bBothReady = View.bMineReady && View.bTheirsReady;
	StatusText->SetText(FText::Format(UiText(TEXT("Trade.Status")),
		UiText(View.bMineConfirmed ? TEXT("Trade.State.Confirmed") : View.bMineReady ? TEXT("Trade.State.Ready") : TEXT("Trade.State.Choosing")),
		UiText(View.bTheirsConfirmed ? TEXT("Trade.State.Confirmed") : View.bTheirsReady ? TEXT("Trade.State.Ready") : TEXT("Trade.State.Choosing"))));
	ReadyLabel->SetText(UiText(View.bMineReady ? TEXT("Trade.Unready") : TEXT("Trade.Ready")));

	const auto PaintState = [](UBorder* Frame, UBorder* Badge, UTextBlock* Label, bool bReady, bool bConfirmed)
	{
		const FLinearColor Green = PTUIStyle::Hex(107, 224, 143, 0.5f);
		Frame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.03f), 20.f,
			bReady ? Green : FLinearColor(1.f, 1.f, 1.f, 0.1f), 1.f));
		Badge->SetBrush(PTUIStyle::Round(bReady ? PTUIStyle::Hex(107, 224, 143, 0.18f) : FLinearColor(1.f, 1.f, 1.f, 0.08f), 99.f));
		Label->SetText(UiText(bConfirmed ? TEXT("Trade.State.Confirmed") : bReady ? TEXT("Trade.State.Ready") : TEXT("Trade.State.Choosing")).ToUpper());
		Label->SetColorAndOpacity(bReady ? PTUIStyle::Hex(184, 245, 201) : Soft);
	};
	PaintState(MineFrame, MineBadge, MineState, View.bMineReady, View.bMineConfirmed);
	PaintState(TheirsFrame, TheirsBadge, TheirsState, View.bTheirsReady, View.bTheirsConfirmed);
	ConfirmFrame->SetBrush(PTUIStyle::Round(View.bMineConfirmed ? PTUIStyle::Hex(107, 224, 143, 0.25f)
		: bBothReady ? PTUIStyle::Gold() : PTUIStyle::Gold(0.25f), 14.f));
	ConfirmLabel->SetColorAndOpacity(bBothReady && !View.bMineConfirmed ? PTUIStyle::Hex(29, 21, 0) : PTUIStyle::Hex(255, 231, 160));
	ConfirmFrame->SetRenderOpacity(bBothReady && !View.bMineConfirmed ? 1.f : 0.6f);
}

void UPTTradeWidget::AddItemPicture(UHorizontalBox* Row, int32 ItemId, float Pixels)
{
	// The item's picture (a widget asks again on the next refresh when it is not loaded yet).
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(Pixels);
	Size->SetHeightOverride(Pixels);
	UTexture2D* Picture = PTCreatureArt::GetItemIcon(ItemId);
	bPictureMissing |= Picture == nullptr;
	if (Picture)
	{
		UImage* Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		FSlateBrush Brush;
		Brush.SetResourceObject(Picture);
		Brush.ImageSize = FVector2D(Pixels, Pixels);
		Icon->SetBrush(Brush);
		Icon->SetDesiredSizeOverride(FVector2D(Pixels, Pixels));
		Size->AddChild(Icon);
	}
	if (UHorizontalBoxSlot* PictureSlot = Row->AddChildToHorizontalBox(Size))
	{
		PictureSlot->SetVerticalAlignment(VAlign_Center);
	}
}

void UPTTradeWidget::StepRow(int32 Row, int32 Delta)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner || !Stacks.IsValidIndex(Row) || Owner->GetTradeView().bMineReady)
	{
		return;
	}
	Highlight = Row;
	const FPTItemInstance& Item = Stacks[Row];
	Owner->ServerTradeOffer(Change(Owner->GetTradeView().Mine, Item.InstanceId, Item.ItemId, Item.Count, Delta, GetDefault<UPTTradeSettings>()->MaxLines),
		Owner->GetTradeView().MyMoney);
}

void UPTTradeWidget::StepMoney(int32 Delta)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	if (!PS || !PS->GetWallet() || Owner->GetTradeView().bMineReady)
	{
		return;
	}
	const int64 Money = FMath::Clamp(Owner->GetTradeView().MyMoney + Delta * PTTradeUi::MoneyStep, int64(0), PS->GetWallet()->GetBalance());
	Owner->ServerTradeOffer(Owner->GetTradeView().Mine, Money);
}

void UPTTradeWidget::Primary()
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner)
	{
		return;
	}
	const FPTTradeView& View = Owner->GetTradeView();
	if (View.bMineReady && View.bTheirsReady && !View.bMineConfirmed)
	{
		Owner->ServerTradeConfirm();
	}
	else
	{
		Owner->ServerTradeReady(!View.bMineReady);
	}
}

void UPTTradeWidget::HandleClicked(int32 Index)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner)
	{
		return;
	}
	switch (Index)
	{
	case CancelIndex:
		Owner->ServerTradeCancel();
		return;
	case ReadyIndex:
		Owner->ServerTradeReady(!Owner->GetTradeView().bMineReady);
		return;
	case ConfirmIndex:
		Owner->ServerTradeConfirm();
		return;
	case MoneyLess:
	case MoneyMore:
		StepMoney(Index == MoneyMore ? 1 : -1);
		return;
	default:
		break;
	}
	if (Index >= FirstCreature)
	{
		// Offer a creature, or take it back (a ready side changes nothing: the server ignores it too).
		if (!Creatures.IsValidIndex(Index - FirstCreature) || Owner->GetTradeView().bMineReady)
		{
			return;
		}
		const FGuid Id = Creatures[Index - FirstCreature].InstanceId;
		TArray<FGuid> Offer;
		for (const FPTTradeCreature& Each : Owner->GetTradeView().MyCreatures)
		{
			Offer.Add(Each.InstanceId);
		}
		if (Offer.Remove(Id) == 0 && Offer.Num() < GetDefault<UPTTradeSettings>()->MaxCreatures)
		{
			Offer.Add(Id);
		}
		Owner->ServerTradeCreatures(Offer);
		return;
	}
	StepRow(Index / 2, Index % 2 == 0 ? -1 : 1);
}
