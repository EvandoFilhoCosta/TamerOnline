// Copyright TamerOnline. All Rights Reserved.

#include "Economy/PTMarketWidget.h"
#include "Common/PTIndexedButton.h"
#include "Creatures/PTCreatureArt.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTItemTypes.h"
#include "Items/PTWalletComponent.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace PTMarketUi
{
	const FLinearColor White = PTUIStyle::Hex(0xf1, 0xf3, 0xf8);
	const FLinearColor Soft = PTUIStyle::Hex(0xc7, 0xd2, 0xec);
	const FLinearColor PriceInk = PTUIStyle::Hex(0xff, 0xe7, 0xa0);
	// PlayerShop.dc.html: the window (.win), a cell (.sl), the detail column.
	constexpr float WindowWidth = 900.f;
	constexpr float WindowHeight = 760.f;
	constexpr float CellWidth = 118.f;
	constexpr float CellHeight = 150.f;
	constexpr float GridWidth = 520.f;
	constexpr float DetailWidth = 300.f;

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

	const FPTItemDefinition* Item(const UObject* Context, int32 ItemId)
	{
		const UPTItemSubsystem* Items = UPTItemSubsystem::Get(Context);
		return Items ? Items->FindItem(ItemId) : nullptr;
	}

	FText ItemName(const UObject* Context, int32 ItemId)
	{
		const FPTItemDefinition* Definition = Item(Context, ItemId);
		return Definition ? Definition->GetDisplayName() : FText::AsNumber(ItemId);
	}

	FText Money(int64 Amount)
	{
		return FText::Format(UiText(TEXT("MarketUi.Money")), FText::AsNumber(Amount));
	}
}

int64 UPTMarketWidget::StepPrice(int64 Price, int64 Delta, int64 MaxPrice)
{
	return FMath::Clamp<int64>(Price + Delta, 1, FMath::Max<int64>(MaxPrice, 1));
}

int64 UPTMarketWidget::SellerGets(int64 Price, int32 FeePercent)
{
	return Price - FPTMarketBook::Fee(Price, FeePercent);
}

void UPTMarketWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTMarketWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		ScreenHandle = Owner->OnMarketScreen.AddUObject(this, &ThisClass::HandleScreen);
		MarketHandle = Owner->OnMarket.AddUObject(this, &ThisClass::HandleMarket);
		CloseHandle = Owner->OnPanelShouldClose.AddUObject(this, &ThisClass::HandlePanelShouldClose);
	}
}

void UPTMarketWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnMarketScreen.Remove(ScreenHandle);
		Owner->OnMarket.Remove(MarketHandle);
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

void UPTMarketWidget::BuildLayout()
{
	using namespace PTMarketUi;
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	UBorder* Shade = WidgetTree->ConstructWidget<UBorder>();
	Shade->SetBrushColor(PTUIStyle::Hex(0x06, 0x0a, 0x16, 0.55f));
	if (UOverlaySlot* ShadeSlot = Root->AddChildToOverlay(Shade))
	{
		ShadeSlot->SetHorizontalAlignment(HAlign_Fill);
		ShadeSlot->SetVerticalAlignment(VAlign_Fill);
	}
	// Canvas units on a 1600 x 900 stage, scaled to the viewport.
	UScaleBox* Scale = WidgetTree->ConstructWidget<UScaleBox>();
	Scale->SetStretch(EStretch::ScaleToFit);
	Root->AddChildToOverlay(Scale);
	USizeBox* Design = WidgetTree->ConstructWidget<USizeBox>();
	Design->SetWidthOverride(1600.f);
	Design->SetHeightOverride(900.f);
	Scale->SetContent(Design);
	UOverlay* Stage = WidgetTree->ConstructWidget<UOverlay>();
	Design->SetContent(Stage);
	USizeBox* Window = WidgetTree->ConstructWidget<USizeBox>();
	Window->SetWidthOverride(WindowWidth);
	Window->SetHeightOverride(WindowHeight);
	if (UOverlaySlot* WindowSlot = Stage->AddChildToOverlay(Window))
	{
		WindowSlot->SetHorizontalAlignment(HAlign_Left);
		WindowSlot->SetVerticalAlignment(VAlign_Top);
		WindowSlot->SetPadding(FMargin(640.f, 70.f, 0.f, 0.f));
	}
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(9, 14, 30, 0.96f), 26.f, PTUIStyle::Cyan(0.32f), 1.f));
	Panel->SetPadding(FMargin(24.f));
	Window->SetContent(Panel);
	UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>();
	Panel->SetContent(Page);
	const auto MakeText = [this](const FText& Content, EPTFont Font, int32 Points, const FLinearColor& Colour, FName Weight = TEXT("SemiBold"))
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>();
		Block->SetText(Content);
		Block->SetColorAndOpacity(FSlateColor(Colour));
		PTUIStyle::SetFont(Block, Font, Points, Weight);
		return Block;
	};
	const auto MakeButton = [this, &MakeText](int32 Index, const FText& Label, const FLinearColor& Fill, const FLinearColor& Ink, UTextBlock** OutLabel = nullptr,
		UBorder** OutFrame = nullptr, float Radius = 12.f)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>();
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(ClearButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>();
		Frame->SetBrush(PTUIStyle::Round(Fill, Radius, FLinearColor(1.f, 1.f, 1.f, 0.16f), 1.f));
		Frame->SetPadding(FMargin(12.f, 8.f));
		Frame->SetHorizontalAlignment(HAlign_Center);
		Frame->SetVerticalAlignment(VAlign_Center);
		UTextBlock* Text = MakeText(Label, EPTFont::Text, 11, Ink);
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

	// The title row: the Market, the wallet, the close X.
	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Page->AddChildToVerticalBox(TitleRow);
	UTextBlock* Title = MakeText(UiText(TEXT("Market.Title")).ToUpper(), EPTFont::Display, 30, White, TEXT("Bold"));
	TitleRow->AddChildToHorizontalBox(Title)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	WalletText = MakeText(FText::GetEmpty(), EPTFont::Display, 16, PriceInk);
	UHorizontalBoxSlot* WalletSlot = TitleRow->AddChildToHorizontalBox(WalletText);
	WalletSlot->SetVerticalAlignment(VAlign_Center);
	WalletSlot->SetPadding(FMargin(0.f, 0.f, 16.f, 0.f));
	TitleRow->AddChildToHorizontalBox(PTUIStyle::MakeCloseButton(WidgetTree, CloseIndex, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked)));

	// The tabs (the canvas's .seg pills).
	Tabs = WidgetTree->ConstructWidget<UHorizontalBox>();
	Page->AddChildToVerticalBox(Tabs)->SetPadding(FMargin(0.f, 12.f, 0.f, 12.f));
	const TCHAR* TabKeys[] = { TEXT("MarketUi.TabBuy"), TEXT("MarketUi.TabSell"), TEXT("MarketUi.TabMine") };
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Tabs->AddChildToHorizontalBox(MakeButton(TabIndex + Index, UiText(TabKeys[Index]), FLinearColor::Transparent, Soft, nullptr, nullptr, 16.f))
			->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
	}

	// The body: the cells at the left, the chosen one at the right.
	UHorizontalBox* Body = WidgetTree->ConstructWidget<UHorizontalBox>();
	UVerticalBoxSlot* BodySlot = Page->AddChildToVerticalBox(Body);
	BodySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	UOverlay* GridArea = WidgetTree->ConstructWidget<UOverlay>();
	USizeBox* GridSize = WidgetTree->ConstructWidget<USizeBox>();
	GridSize->SetWidthOverride(GridWidth);
	GridSize->SetContent(GridArea);
	Body->AddChildToHorizontalBox(GridSize)->SetPadding(FMargin(0.f, 0.f, 24.f, 0.f));
	Grid = WidgetTree->ConstructWidget<UWrapBox>();
	Grid->SetInnerSlotPadding(FVector2D(10.f, 10.f));
	Grid->SetExplicitWrapSize(true);
	Grid->SetWrapSize(GridWidth);
	GridArea->AddChildToOverlay(Grid);
	EmptyText = MakeText(FText::GetEmpty(), EPTFont::Text, 12, PTUIStyle::Label());
	EmptyText->SetAutoWrapText(true);
	GridArea->AddChildToOverlay(EmptyText);

	USizeBox* DetailSize = WidgetTree->ConstructWidget<USizeBox>();
	DetailSize->SetWidthOverride(DetailWidth);
	Body->AddChildToHorizontalBox(DetailSize);
	UBorder* DetailFrame = WidgetTree->ConstructWidget<UBorder>();
	DetailFrame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.04f), 18.f, FLinearColor(1.f, 1.f, 1.f, 0.08f), 1.f));
	DetailFrame->SetPadding(FMargin(18.f));
	DetailSize->SetContent(DetailFrame);
	UVerticalBox* Detail = WidgetTree->ConstructWidget<UVerticalBox>();
	DetailFrame->SetContent(Detail);
	DetailName = MakeText(FText::GetEmpty(), EPTFont::Display, 20, White);
	DetailName->SetAutoWrapText(true);
	Detail->AddChildToVerticalBox(DetailName);
	DetailSub = MakeText(FText::GetEmpty(), EPTFont::Text, 11, Soft);
	DetailSub->SetAutoWrapText(true);
	Detail->AddChildToVerticalBox(DetailSub)->SetPadding(FMargin(0.f, 4.f, 0.f, 10.f));
	DetailNumbers = MakeText(FText::GetEmpty(), EPTFont::Text, 12, White);
	DetailNumbers->SetAutoWrapText(true);
	Detail->AddChildToVerticalBox(DetailNumbers)->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));

	// Selling: the count and the price, each with its - and + (the canvas's .qb buttons around .in).
	SellControls = WidgetTree->ConstructWidget<UBorder>();
	SellControls->SetBrush(PTUIStyle::Round(FLinearColor::Transparent, 0.f));
	SellControls->SetPadding(FMargin(0.f));
	Detail->AddChildToVerticalBox(SellControls);
	UVerticalBox* Controls = WidgetTree->ConstructWidget<UVerticalBox>();
	SellControls->SetContent(Controls);
	// The count: - [value] +. The price: its value on a line of its own, then -1k - + +1k under it.
	const auto ValueBox = [this, &MakeText](UTextBlock*& Value)
	{
		UBorder* Box = WidgetTree->ConstructWidget<UBorder>();
		Box->SetBrush(PTUIStyle::Round(FLinearColor(0.f, 0.f, 0.f, 0.35f), 9.f, PTUIStyle::Gold(0.5f), 1.f));
		Box->SetHorizontalAlignment(HAlign_Center);
		Box->SetVerticalAlignment(VAlign_Center);
		Box->SetPadding(FMargin(8.f, 6.f));
		Value = MakeText(FText::GetEmpty(), EPTFont::Display, 15, PriceInk);
		Box->SetContent(Value);
		return Box;
	};
	const auto Step = [this, &MakeButton](int32 Index, const TCHAR* Key)
	{
		return MakeButton(Index, PTMarketUi::UiText(Key), FLinearColor(1.f, 1.f, 1.f, 0.05f), White);
	};
	UTextBlock* Count = nullptr;
	UTextBlock* PriceValue = nullptr;
	Controls->AddChildToVerticalBox(MakeText(UiText(TEXT("MarketUi.Count")).ToUpper(), EPTFont::Mono, 8, PTUIStyle::Label(), TEXT("Bold")));
	UHorizontalBox* CountRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Controls->AddChildToVerticalBox(CountRow)->SetPadding(FMargin(0.f, 6.f, 0.f, 12.f));
	CountRow->AddChildToHorizontalBox(Step(CountLess, TEXT("MarketUi.Less")));
	UHorizontalBoxSlot* CountSlot = CountRow->AddChildToHorizontalBox(ValueBox(Count));
	CountSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	CountSlot->SetPadding(FMargin(6.f, 0.f));
	CountRow->AddChildToHorizontalBox(Step(CountMore, TEXT("MarketUi.More")));
	Controls->AddChildToVerticalBox(MakeText(UiText(TEXT("MarketUi.Price")).ToUpper(), EPTFont::Mono, 8, PTUIStyle::Label(), TEXT("Bold")));
	Controls->AddChildToVerticalBox(ValueBox(PriceValue))->SetPadding(FMargin(0.f, 6.f, 0.f, 6.f));
	UHorizontalBox* PriceRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Controls->AddChildToVerticalBox(PriceRow)->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
	const int32 PriceSteps[] = { PriceLessBig, PriceLess, PriceMore, PriceMoreBig };
	const TCHAR* PriceKeys[] = { TEXT("MarketUi.LessBig"), TEXT("MarketUi.Less"), TEXT("MarketUi.More"), TEXT("MarketUi.MoreBig") };
	for (int32 Index = 0; Index < 4; ++Index)
	{
		UHorizontalBoxSlot* StepSlot = PriceRow->AddChildToHorizontalBox(Step(PriceSteps[Index], PriceKeys[Index]));
		StepSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		StepSlot->SetPadding(FMargin(Index == 0 ? 0.f : 3.f, 0.f, Index == 3 ? 0.f : 3.f, 0.f));
	}
	CountText = Count;
	PriceText = PriceValue;

	UTextBlock* Action = nullptr;
	UBorder* ActionFrame = nullptr;
	Detail->AddChildToVerticalBox(MakeButton(PrimaryIndex, FText::GetEmpty(), PTUIStyle::Gold(), PTUIStyle::Ink(), &Action, &ActionFrame, 14.f));
	PrimaryLabel = Action;
	PrimaryFrame = ActionFrame;
	MessageText = MakeText(FText::GetEmpty(), EPTFont::Text, 11, Soft);
	MessageText->SetAutoWrapText(true);
	Detail->AddChildToVerticalBox(MessageText)->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));

	UTextBlock* Note = MakeText(UiText(TEXT("MarketUi.Note")), EPTFont::Text, 10, PTUIStyle::Label());
	Note->SetAutoWrapText(true);
	Page->AddChildToVerticalBox(Note)->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
}

void UPTMarketWidget::HandleScreen(bool bShow)
{
	Open(bShow);
}

void UPTMarketWidget::Open(bool bShow)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner || bShow == bOpen)
	{
		return;
	}
	bOpen = bShow;
	SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	Owner->SetFullScreenUi(this, bOpen);
	if (!bOpen)
	{
		Owner->PopUiList(this);
		Owner->NotifyPanelClosed(this);
		return;
	}
	Owner->NotifyPanelOpened(this, TEXT("Full"));
	FPTUiListHandler Handler;
	Handler.Move = [this](int32 Delta) { Move(Delta); };
	Handler.Side = [this](int32 Delta)
	{
		if (Tab == ETab::Sell)
		{
			StepCount(Delta);
		}
		else
		{
			Move(Delta);
		}
	};
	Handler.Page = [this](int32 Delta) { ShowTab(static_cast<ETab>((static_cast<int32>(Tab) + Delta + 3) % 3)); };
	Handler.Activate = [this]() { Primary(); };
	Owner->PushUiList(this, MoveTemp(Handler));
	MessageText->SetText(FText::GetEmpty());
	ShowTab(ETab::Buy);
}

void UPTMarketWidget::HandlePanelShouldClose(const UObject* Panel)
{
	if (Panel == this && bOpen)
	{
		Open(false);
	}
}

void UPTMarketWidget::HandleClicked(int32 Index)
{
	if (Index == CloseIndex)
	{
		Open(false);
		return;
	}
	if (Index >= TabIndex && Index < TabIndex + 3)
	{
		ShowTab(static_cast<ETab>(Index - TabIndex));
		return;
	}
	switch (Index)
	{
	case PrimaryIndex: Primary(); return;
	case CountLess: StepCount(-1); return;
	case CountMore: StepCount(1); return;
	case PriceLess: ChangePrice(-PriceStep); return;
	case PriceMore: ChangePrice(PriceStep); return;
	case PriceLessBig: ChangePrice(-PriceStepBig); return;
	case PriceMoreBig: ChangePrice(PriceStepBig); return;
	default: break;
	}
	if (Index >= 0 && Index < NumCells())
	{
		Selected = Index;
		if (Tab == ETab::Sell && Sellables.IsValidIndex(Selected))
		{
			SellCount = 1;
			const FPTItemDefinition* Definition = PTMarketUi::Item(this, Sellables[Selected].ItemId);
			SellPrice = FMath::Max<int64>(Definition ? Definition->Value : 0, 1);
		}
		Refresh();
	}
}

void UPTMarketWidget::ShowTab(ETab NewTab)
{
	Tab = NewTab;
	Selected = 0;
	PictureRetries = 0;
	Lines.Reset();
	if (Tab == ETab::Sell)
	{
		GatherSellables();
		SellCount = 1;
		const FPTItemDefinition* Definition = Sellables.IsValidIndex(0) ? PTMarketUi::Item(this, Sellables[0].ItemId) : nullptr;
		SellPrice = FMath::Max<int64>(Definition ? Definition->Value : 0, 1);
	}
	Ask();
	Refresh();
}

void UPTMarketWidget::Ask()
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner || Tab == ETab::Sell)
	{
		return;
	}
	// The answer (Results / Mine) comes through OnMarket.
	Owner->ServerMarketSearch(0, Tab == ETab::Mine);
}

void UPTMarketWidget::HandleMarket(EPTMarketNotice Notice, const TArray<FPTMarketLine>& NewLines)
{
	if (!bOpen)
	{
		return;
	}
	if (Notice == EPTMarketNotice::Results || Notice == EPTMarketNotice::Mine)
	{
		if ((Notice == EPTMarketNotice::Mine) == (Tab == ETab::Mine) && Tab != ETab::Sell)
		{
			Lines = NewLines;
			Selected = FMath::Clamp(Selected, 0, FMath::Max(Lines.Num() - 1, 0));
		}
	}
	else
	{
		MessageText->SetText(FText::FromStringTable(PTUIStringTables::UI, FString(TEXT("Market.")) + StaticEnum<EPTMarketNotice>()->GetNameStringByValue(static_cast<int64>(Notice))));
		if (Notice == EPTMarketNotice::Listed || Notice == EPTMarketNotice::Delivered || Notice == EPTMarketNotice::Bought || Notice == EPTMarketNotice::Cancelled)
		{
			// What the bag and the lines are now (the server already moved the goods).
			if (Tab == ETab::Sell)
			{
				GatherSellables();
				Selected = FMath::Clamp(Selected, 0, FMath::Max(Sellables.Num() - 1, 0));
				SellCount = FMath::Clamp(SellCount, 1, Sellables.IsValidIndex(Selected) ? FMath::Max(Sellables[Selected].Have, 1) : 1);
			}
			Ask();
		}
	}
	if (GetWorld())
	{
		// Not inside the click that asked for it (the cells are made again).
		GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]() { if (bOpen) { Refresh(); } }));
	}
}

void UPTMarketWidget::GatherSellables()
{
	Sellables.Reset();
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	const UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	if (!Inventory)
	{
		return;
	}
	// What the server would take: free stacks in the bag and its backpacks, of items that may go to another account.
	for (const FPTItemInstance& Stack : Inventory->GetItems())
	{
		const FPTItemDefinition* Definition = PTMarketUi::Item(this, Stack.ItemId);
		if (!Definition || !FPTMarketBook::IsTradeable(*Definition) || Stack.Binding != EPTBinding::Free
			|| (Stack.Location.Kind != EPTContainerKind::Bag && Stack.Location.Kind != EPTContainerKind::Backpack))
		{
			continue;
		}
		if (FSellable* Known = Sellables.FindByPredicate([&Stack](const FSellable& Each) { return Each.ItemId == Stack.ItemId; }))
		{
			Known->Have += Stack.Count;
		}
		else
		{
			Sellables.Add({ Stack.ItemId, Stack.Count });
		}
	}
}

int32 UPTMarketWidget::NumCells() const
{
	return Tab == ETab::Sell ? Sellables.Num() : Lines.Num();
}

void UPTMarketWidget::Move(int32 Delta)
{
	Selected = FMath::Clamp(Selected + Delta, 0, FMath::Max(NumCells() - 1, 0));
	if (Tab == ETab::Sell && Sellables.IsValidIndex(Selected))
	{
		SellCount = FMath::Clamp(SellCount, 1, FMath::Max(Sellables[Selected].Have, 1));
	}
	Refresh();
}

void UPTMarketWidget::StepCount(int32 Delta)
{
	if (Tab != ETab::Sell || !Sellables.IsValidIndex(Selected))
	{
		return;
	}
	SellCount = FMath::Clamp(SellCount + Delta, 1, FMath::Max(Sellables[Selected].Have, 1));
	Refresh();
}

void UPTMarketWidget::ChangePrice(int64 Delta)
{
	if (Tab != ETab::Sell)
	{
		return;
	}
	SellPrice = StepPrice(SellPrice, Delta, GetDefault<UPTMarketSettings>()->MaxPrice);
	Refresh();
}

void UPTMarketWidget::Primary()
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner)
	{
		return;
	}
	if (Tab == ETab::Sell)
	{
		if (Sellables.IsValidIndex(Selected))
		{
			Owner->ServerMarketSell(Sellables[Selected].ItemId, SellCount, SellPrice);
		}
		return;
	}
	if (!Lines.IsValidIndex(Selected))
	{
		return;
	}
	// The server numbers the lines of its last answer to this player: the same order as shown.
	if (Tab == ETab::Buy)
	{
		Owner->ServerMarketBuy(Selected + 1);
	}
	else
	{
		Owner->ServerMarketCancel(Selected + 1);
	}
}

void UPTMarketWidget::Refresh()
{
	using namespace PTMarketUi;
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	if (!Owner || !PS)
	{
		return;
	}
	const int64 Wallet = PS->GetWallet() ? PS->GetWallet()->GetBalance() : 0;
	WalletText->SetText(Money(Wallet));
	for (int32 Index = 0; Index < Tabs->GetChildrenCount(); ++Index)
	{
		const UPTIndexedButton* Button = Cast<UPTIndexedButton>(Tabs->GetChildAt(Index));
		if (UBorder* Frame = Button ? Cast<UBorder>(Button->GetContent()) : nullptr)
		{
			const bool bOn = Index == static_cast<int32>(Tab);
			Frame->SetBrush(PTUIStyle::Round(bOn ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.04f), 16.f, FLinearColor(1.f, 1.f, 1.f, bOn ? 0.f : 0.16f), 1.f));
			if (UTextBlock* Label = Cast<UTextBlock>(Frame->GetContent()))
			{
				Label->SetColorAndOpacity(FSlateColor(bOn ? PTUIStyle::Ink() : Soft));
			}
		}
	}

	bPictureMissing = false;
	Grid->ClearChildren();
	const int32 Cells = NumCells();
	Selected = FMath::Clamp(Selected, 0, FMath::Max(Cells - 1, 0));
	for (int32 Index = 0; Index < Cells; ++Index)
	{
		const bool bSell = Tab == ETab::Sell;
		const int32 ItemId = bSell ? Sellables[Index].ItemId : Lines[Index].ItemId;
		const int32 Count = bSell ? Sellables[Index].Have : Lines[Index].Count;
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
		Size->SetWidthOverride(CellWidth);
		Size->SetHeightOverride(CellHeight);
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>();
		const bool bOn = Index == Selected;
		Frame->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x14, 0x1d, 0x38), 18.f, bOn ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.08f), bOn ? 2.f : 1.f));
		Frame->SetPadding(FMargin(10.f));
		Size->SetContent(Frame);
		UVerticalBox* Cell = WidgetTree->ConstructWidget<UVerticalBox>();
		Frame->SetContent(Cell);
		UTextBlock* Quantity = WidgetTree->ConstructWidget<UTextBlock>();
		Quantity->SetText(FText::Format(UiText(TEXT("MarketUi.Stock")), FText::AsNumber(Count)));
		Quantity->SetColorAndOpacity(FSlateColor(Soft));
		PTUIStyle::SetFont(Quantity, EPTFont::Mono, 8, TEXT("Bold"));
		Cell->AddChildToVerticalBox(Quantity);
		UHorizontalBox* Picture = WidgetTree->ConstructWidget<UHorizontalBox>();
		AddItemPicture(Picture, ItemId, 56.f);
		Cell->AddChildToVerticalBox(Picture)->SetHorizontalAlignment(HAlign_Center);
		UTextBlock* Name = WidgetTree->ConstructWidget<UTextBlock>();
		Name->SetText(ItemName(this, ItemId));
		Name->SetJustification(ETextJustify::Center);
		Name->SetColorAndOpacity(FSlateColor(White));
		PTUIStyle::SetFont(Name, EPTFont::Text, 9);
		USizeBox* NameSize = WidgetTree->ConstructWidget<USizeBox>();
		NameSize->SetHeightOverride(16.f);
		NameSize->SetClipping(EWidgetClipping::ClipToBounds);
		NameSize->SetContent(Name);
		Cell->AddChildToVerticalBox(NameSize)->SetHorizontalAlignment(HAlign_Center);
		if (!bSell)
		{
			UTextBlock* Price = WidgetTree->ConstructWidget<UTextBlock>();
			Price->SetText(Money(Lines[Index].Price));
			Price->SetJustification(ETextJustify::Center);
			Price->SetColorAndOpacity(FSlateColor(PriceInk));
			PTUIStyle::SetFont(Price, EPTFont::Display, 13);
			Cell->AddChildToVerticalBox(Price)->SetHorizontalAlignment(HAlign_Center);
		}
		UPTIndexedButton* Pick = WidgetTree->ConstructWidget<UPTIndexedButton>();
		Pick->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Pick->SetStyle(ClearButton());
		if (UButtonSlot* Content = Cast<UButtonSlot>(Pick->SetContent(Size)))
		{
			Content->SetPadding(FMargin(0.f));
		}
		Grid->AddChildToWrapBox(Pick);
	}
	const TCHAR* EmptyKey = Tab == ETab::Sell ? TEXT("MarketUi.EmptySell") : Tab == ETab::Mine ? TEXT("MarketUi.EmptyMine") : TEXT("MarketUi.EmptyBuy");
	EmptyText->SetText(Cells == 0 ? UiText(EmptyKey) : FText::GetEmpty());

	// The chosen cell.
	const int32 FeePercent = GetDefault<UPTMarketSettings>()->FeePercent;
	SellControls->SetVisibility(Tab == ETab::Sell && Cells > 0 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	PrimaryFrame->SetVisibility(Cells > 0 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (Cells == 0)
	{
		DetailName->SetText(FText::GetEmpty());
		DetailSub->SetText(FText::GetEmpty());
		DetailNumbers->SetText(FText::GetEmpty());
	}
	else if (Tab == ETab::Sell)
	{
		const FSellable& Sellable = Sellables[Selected];
		DetailName->SetText(ItemName(this, Sellable.ItemId));
		DetailSub->SetText(FText::Format(UiText(TEXT("MarketUi.YouCarry")), FText::AsNumber(Sellable.Have)));
		CountText->SetText(FText::AsNumber(SellCount));
		PriceText->SetText(Money(SellPrice));
		DetailNumbers->SetText(FText::Format(UiText(TEXT("MarketUi.SellNumbers")), Money(SellPrice), FText::AsNumber(FeePercent),
			Money(SellerGets(SellPrice, FeePercent))));
		PrimaryLabel->SetText(UiText(TEXT("MarketUi.List")));
	}
	else
	{
		const FPTMarketLine& Line = Lines[Selected];
		DetailName->SetText(FText::Format(UiText(TEXT("MarketUi.LineName")), FText::AsNumber(Line.Count), ItemName(this, Line.ItemId)));
		DetailSub->SetText(FText::Format(UiText(TEXT("MarketUi.Seller")), FText::AsCultureInvariant(Line.SellerName)));
		if (Tab == ETab::Buy)
		{
			DetailNumbers->SetText(Wallet >= Line.Price
				? FText::Format(UiText(TEXT("MarketUi.BuyNumbers")), Money(Line.Price), Money(Wallet - Line.Price))
				: FText::Format(UiText(TEXT("MarketUi.BuyShort")), Money(Line.Price), Money(Line.Price - Wallet)));
			PrimaryLabel->SetText(UiText(TEXT("MarketUi.Buy")));
		}
		else
		{
			DetailNumbers->SetText(FText::Format(UiText(TEXT("MarketUi.MineNumbers")), Money(Line.Price), Money(SellerGets(Line.Price, FeePercent))));
			PrimaryLabel->SetText(UiText(TEXT("MarketUi.TakeBack")));
		}
	}
	if (bPictureMissing && PictureRetries < 4 && GetWorld())
	{
		++PictureRetries;
		// An item's picture still loading: ask again a moment later.
		FTimerHandle Again;
		GetWorld()->GetTimerManager().SetTimer(Again, FTimerDelegate::CreateWeakLambda(this, [this]() { if (bOpen) { Refresh(); } }), 0.5f, false);
	}
}

void UPTMarketWidget::AddItemPicture(UHorizontalBox* Row, int32 ItemId, float Pixels)
{
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
	Size->SetWidthOverride(Pixels);
	Size->SetHeightOverride(Pixels);
	UTexture2D* Picture = PTCreatureArt::GetItemIcon(ItemId);
	bPictureMissing |= Picture == nullptr;
	if (Picture)
	{
		UImage* Icon = WidgetTree->ConstructWidget<UImage>();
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
