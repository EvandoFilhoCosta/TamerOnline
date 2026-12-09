// Copyright TamerOnline. All Rights Reserved.

#include "Social/PTChatWidget.h"
#include "Common/PTIndexedButton.h"
#include "Framework/PTPlayerController.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/IInputProcessor.h"
#include "GameFramework/PlayerState.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace PTChatPrivate
{
	// The buttons of the widget, by the index their click carries.
	constexpr int32 FirstTab = 0;
	constexpr int32 AcceptButton = 10;
	constexpr int32 DeclineButton = 11;
	constexpr int32 BubbleButton = 20;
	/** What the server answers this player (an invite sent, nobody by that name): the reddish line of the canvas. */
	const FLinearColor NoticeColor = PTUIStyle::Hex(0xff, 0x9a, 0xa9);
	/** The lines kept in memory (the window shows the last MaxShown). */
	constexpr int32 MaxKept = 50;
	/** The channels with a tab, in the canvas's order. A private line is written with "/p Name". */
	const EPTChatChannel Tabs[] = { EPTChatChannel::Say, EPTChatChannel::World, EPTChatChannel::Party, EPTChatChannel::Trade, EPTChatChannel::Help, EPTChatChannel::Deal, EPTChatChannel::Guild };
	/** The "x" that closes (and wipes) the trade's talk. */
	constexpr int32 CloseDealButton = 33;
	/** The "+" that opens the channels a player adds, and its two lines (the owner, 18/10). */
	constexpr int32 AddChannelsButton = 30;
	constexpr int32 TradeToggleButton = 31;
	constexpr int32 HelpToggleButton = 32;

	const FLinearColor White = PTUIStyle::Hex(0xf1, 0xf3, 0xf8);

	FText ChatText(const FString& Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}

	FLinearColor ChannelColor(EPTChatChannel Channel)
	{
		switch (Channel)
		{
		case EPTChatChannel::World: return PTUIStyle::Gold();
		case EPTChatChannel::Party: return PTUIStyle::HealthGreen();
		case EPTChatChannel::Whisper: return PTUIStyle::Hex(0xb5, 0x8c, 0xff);
		case EPTChatChannel::Trade: return PTUIStyle::Hex(0xff, 0xb5, 0x47);
		case EPTChatChannel::Help: return PTUIStyle::Cyan();
		case EPTChatChannel::Deal: return PTUIStyle::Gold();
		case EPTChatChannel::Announce: return PTUIStyle::Hex(0xff, 0xa0, 0x5a);
		case EPTChatChannel::Guild: return PTUIStyle::Hex(0x7c, 0xd9, 0x9a);
		default: return White;
		}
	}

	FButtonStyle FlatButton()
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
}

FString UPTChatWidget::NoticeKey(EPTSocialNotice Notice)
{
	return TEXT("Social.Notice.") + StaticEnum<EPTSocialNotice>()->GetNameStringByValue(static_cast<int64>(Notice));
}

bool UPTChatWidget::ShowsLine(EPTChatChannel Tab, EPTChatChannel LineChannel, bool bSystem)
{
	return bSystem || LineChannel == Tab || LineChannel == EPTChatChannel::Whisper || LineChannel == EPTChatChannel::Announce;
}

FString UPTChatWidget::ChannelKey(EPTChatChannel InChannel)
{
	return TEXT("Chat.Tab.") + StaticEnum<EPTChatChannel>()->GetNameStringByValue(static_cast<int64>(InChannel));
}

void UPTChatWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTChatWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		ChatHandle = Owner->OnChat.AddUObject(this, &ThisClass::HandleChat);
		ChannelsHandle = Owner->OnChatChannelsChanged.AddUObject(this, &ThisClass::RefreshTabs);
		PrivateHandle = Owner->OnPrivateMessageWanted.AddUObject(this, &ThisClass::StartPrivate);
		TradeHandle = Owner->OnTradeView.AddUObject(this, &ThisClass::HandleTradeView);
		NoticeHandle = Owner->OnSocialNotice.AddUObject(this, &ThisClass::HandleNotice);
		InviteHandle = Owner->OnPartyInvite.AddUObject(this, &ThisClass::HandleInvite);
	}
	if (FSlateApplication::IsInitialized())
	{
		// Every key reaches the chat first (Enter opens it), in the editor and in a packaged game alike.
		class FPTChatKeys : public IInputProcessor
		{
		public:
			explicit FPTChatKeys(UPTChatWidget* InChat) : Chat(InChat) {}
			virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}
			virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& Event) override
			{
				if (UPTChatWidget* Live = Chat.Get())
				{
					Live->HandleKeyDown(Event);
				}
				return false;
			}
			virtual const TCHAR* GetDebugName() const override { return TEXT("PTChatKeys"); }
			TWeakObjectPtr<UPTChatWidget> Chat;
		};
		KeyProcessor = MakeShared<FPTChatKeys>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(KeyProcessor);
	}
	RefreshTabs();
	Refresh();
	RefreshInvite();
	SetOpen(false);
	// -PTChatPreview: the box with a line of each channel and an invite, to look at it (a local picture, then the game closes).
	if (FParse::Param(FCommandLine::Get(), TEXT("PTChatPreview")))
	{
		SetOpen(!FParse::Param(FCommandLine::Get(), TEXT("PTChatClosed")));
		HandleChat(EPTChatChannel::Say, TEXT("Ana"), FString(), TEXT("anyone going to the lake?"));
		HandleChat(EPTChatChannel::World, TEXT("Rafa"), FString(), TEXT("selling claws, two for the price of one, come to the village square before I change my mind"));
		HandleChat(EPTChatChannel::Party, TEXT("Duda"), FString(), TEXT("wait for me at the gate"));
		HandleChat(EPTChatChannel::Whisper, TEXT("Leo"), TEXT("Me"), TEXT("thanks for the potion"));
		if (bOpen)
		{
			HandleNotice(EPTSocialNotice::Joined, TEXT("Duda"));
		}
		HandleInvite(TEXT("Ana"), 60.f);
		FTimerHandle ShotTimer;
		GetWorld()->GetTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateWeakLambda(this, []()
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/TamerOnline_Local/Chat/0.png"), true, false);
		}), 6.f, false);
		FTimerHandle ExitTimer;
		GetWorld()->GetTimerManager().SetTimer(ExitTimer, FTimerDelegate::CreateWeakLambda(this, []() { FPlatformMisc::RequestExit(false); }), 9.f, false);
	}
}

void UPTChatWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->PopUiList(this);
		bInviteHasGamepad = false;
		Owner->OnChat.Remove(ChatHandle);
		Owner->OnChatChannelsChanged.Remove(ChannelsHandle);
		Owner->OnPrivateMessageWanted.Remove(PrivateHandle);
		Owner->OnTradeView.Remove(TradeHandle);
		Owner->OnSocialNotice.Remove(NoticeHandle);
		Owner->OnPartyInvite.Remove(InviteHandle);
	}
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(KeyProcessor);
		KeyProcessor.Reset();
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(InviteTimer);
	}
	Super::NativeDestruct();
}

void UPTChatWidget::BuildLayout()
{
	using namespace PTChatPrivate;
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;

	// The window: 540 x 320 in the canvas's corner.
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(540.f);
	Size->SetHeightOverride(320.f);
	Size->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WindowBox = Size;
	if (UOverlaySlot* SizeSlot = Root->AddChildToOverlay(Size))
	{
		SizeSlot->SetHorizontalAlignment(HAlign_Left);
		SizeSlot->SetVerticalAlignment(VAlign_Bottom);
		// Above the trainer experience strip of the corner.
		SizeSlot->SetPadding(FMargin(22.f, 0.f, 0.f, 70.f));
	}
	UBorder* Window = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Window"));
	Window->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.92f), 16.f, PTUIStyle::Cyan(0.3f), 1.f));
	Window->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	Size->AddChild(Window);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Column->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	Window->SetContent(Column);

	UHorizontalBox* TabRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Tabs); ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(FirstTab + Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(FlatButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetPadding(FMargin(9.f, 6.f));
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(ChatText(ChannelKey(Tabs[Index])));
		Label->SetColorAndOpacity(FSlateColor(ChannelColor(Tabs[Index])));
		PTUIStyle::SetFont(Label, EPTFont::Text, 9);
		Frame->SetContent(Label);
		Button->SetContent(Frame);
		if (UButtonSlot* ContentSlot = Cast<UButtonSlot>(Button->GetContentSlot()))
		{
			ContentSlot->SetPadding(FMargin(0.f));
		}
		if (UHorizontalBoxSlot* TabSlot = TabRow->AddChildToHorizontalBox(Button))
		{
			TabSlot->SetPadding(FMargin(0.f, 0.f, 2.f, 0.f));
		}
		TabFrames.Add(Frame);
		TabButtons.Add(Button);
	}
	// "+": the channels a player adds (selling, help); each line adds or removes one.
	const auto AddSmallButton = [this](UPanelWidget* Parent, int32 Index, UTextBlock*& OutLabel)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(PTChatPrivate::FlatButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetPadding(FMargin(9.f, 6.f));
		Frame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.06f), 8.f));
		OutLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		OutLabel->SetColorAndOpacity(FSlateColor(PTChatPrivate::White));
		PTUIStyle::SetFont(OutLabel, EPTFont::Text, 9);
		Frame->SetContent(OutLabel);
		Button->SetContent(Frame);
		if (UPanelSlot* Placed = Parent->AddChild(Button))
		{
			if (UHorizontalBoxSlot* RowSlot = Cast<UHorizontalBoxSlot>(Placed))
			{
				RowSlot->SetPadding(FMargin(0.f, 0.f, 4.f, 0.f));
			}
		}
		return Button;
	};
	UTextBlock* CloseDealLabel = nullptr;
	CloseDealWidget = AddSmallButton(TabRow, CloseDealButton, CloseDealLabel);
	CloseDealLabel->SetText(FText::AsCultureInvariant(TEXT("x")));
	UTextBlock* PlusLabel = nullptr;
	AddSmallButton(TabRow, AddChannelsButton, PlusLabel);
	PlusLabel->SetText(FText::AsCultureInvariant(TEXT("+")));
	if (UVerticalBoxSlot* TabSlot = Column->AddChildToVerticalBox(TabRow))
	{
		TabSlot->SetPadding(FMargin(8.f, 8.f, 8.f, 0.f));
	}
	ChannelsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UTextBlock* TradeLabel = nullptr;
	UTextBlock* HelpLabel = nullptr;
	AddSmallButton(ChannelsRow, TradeToggleButton, TradeLabel);
	AddSmallButton(ChannelsRow, HelpToggleButton, HelpLabel);
	TradeToggleLabel = TradeLabel;
	HelpToggleLabel = HelpLabel;
	ChannelsRow->SetVisibility(ESlateVisibility::Collapsed);
	if (UVerticalBoxSlot* RowSlot = Column->AddChildToVerticalBox(ChannelsRow))
	{
		RowSlot->SetPadding(FMargin(8.f, 4.f, 8.f, 0.f));
	}

	LinesBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Lines"));
	LinesBox->SetVisibility(ESlateVisibility::HitTestInvisible);
	LinesBox->SetClipping(EWidgetClipping::ClipToBounds);
	if (UVerticalBoxSlot* LinesSlot = Column->AddChildToVerticalBox(LinesBox))
	{
		LinesSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		LinesSlot->SetVerticalAlignment(VAlign_Bottom);
		LinesSlot->SetPadding(FMargin(14.f, 8.f));
	}

	UBorder* Rule = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Rule->SetBrushColor(FLinearColor(1.f, 1.f, 1.f, 0.08f));
	USizeBox* RuleSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	RuleSize->SetHeightOverride(1.f);
	RuleSize->AddChild(Rule);
	Column->AddChildToVerticalBox(RuleSize);

	UHorizontalBox* InputRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UBorder* TagFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	TagFrame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.08f), 8.f));
	TagFrame->SetPadding(FMargin(10.f, 6.f));
	TagFrame->SetVerticalAlignment(VAlign_Center);
	ChannelTag = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	PTUIStyle::SetFont(ChannelTag, EPTFont::Mono, 8, TEXT("Bold"));
	TagFrame->SetContent(ChannelTag);
	if (UHorizontalBoxSlot* TagSlot = InputRow->AddChildToHorizontalBox(TagFrame))
	{
		TagSlot->SetVerticalAlignment(VAlign_Center);
		TagSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
	}
	Input = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("Input"));
	Input->SetHintText(ChatText(TEXT("Chat.Hint")));
	FEditableTextBoxStyle BoxStyle = Input->WidgetStyle;
	BoxStyle.SetFont(PTUIStyle::Font(EPTFont::Text, 10, TEXT("Regular")));
	BoxStyle.SetForegroundColor(FSlateColor(White));
	BoxStyle.SetFocusedForegroundColor(FSlateColor(White));
	BoxStyle.SetBackgroundImageNormal(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.04f), 8.f, FLinearColor(1.f, 1.f, 1.f, 0.12f), 1.f));
	BoxStyle.SetBackgroundImageHovered(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.07f), 8.f, FLinearColor(1.f, 1.f, 1.f, 0.2f), 1.f));
	BoxStyle.SetBackgroundImageFocused(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.07f), 8.f, PTUIStyle::Cyan(0.6f), 1.f));
	BoxStyle.SetPadding(FMargin(10.f, 7.f));
	Input->WidgetStyle = BoxStyle;
	Input->OnTextCommitted.AddDynamic(this, &ThisClass::HandleCommitted);
	if (UHorizontalBoxSlot* BoxSlot = InputRow->AddChildToHorizontalBox(Input))
	{
		BoxSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		BoxSlot->SetVerticalAlignment(VAlign_Center);
	}
	if (UVerticalBoxSlot* InputSlot = Column->AddChildToVerticalBox(InputRow))
	{
		InputSlot->SetPadding(FMargin(8.f));
	}

	// Closed, the chat is this bubble: a round button with three dots, and a gold dot when something arrived.
	UPTIndexedButton* BubbleButtonWidget = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass(), TEXT("Bubble"));
	BubbleButtonWidget->Setup(BubbleButton, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
	BubbleButtonWidget->SetStyle(FlatButton());
	UOverlay* BubbleLayers = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	UBorder* BubbleFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	BubbleFrame->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.92f), 22.f, PTUIStyle::Cyan(0.3f), 1.f));
	BubbleFrame->SetHorizontalAlignment(HAlign_Center);
	BubbleFrame->SetVerticalAlignment(VAlign_Center);
	UTextBlock* BubbleDots = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	BubbleDots->SetText(FText::AsCultureInvariant(TEXT("...")));
	BubbleDots->SetColorAndOpacity(FSlateColor(White));
	PTUIStyle::SetFont(BubbleDots, EPTFont::Text, 13, TEXT("Bold"));
	BubbleFrame->SetContent(BubbleDots);
	USizeBox* BubbleSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	BubbleSize->SetWidthOverride(44.f);
	BubbleSize->SetHeightOverride(44.f);
	BubbleSize->AddChild(BubbleFrame);
	BubbleLayers->AddChildToOverlay(BubbleSize);
	UBorder* Dot = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Dot->SetBrush(PTUIStyle::Round(PTUIStyle::Gold(), 6.f));
	USizeBox* DotSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	DotSize->SetWidthOverride(12.f);
	DotSize->SetHeightOverride(12.f);
	DotSize->AddChild(Dot);
	DotSize->SetVisibility(ESlateVisibility::Collapsed);
	UnreadDot = DotSize;
	if (UOverlaySlot* DotSlot = BubbleLayers->AddChildToOverlay(DotSize))
	{
		DotSlot->SetHorizontalAlignment(HAlign_Right);
		DotSlot->SetVerticalAlignment(VAlign_Top);
	}
	BubbleButtonWidget->SetContent(BubbleLayers);
	if (UButtonSlot* ContentSlot = Cast<UButtonSlot>(BubbleButtonWidget->GetContentSlot()))
	{
		ContentSlot->SetPadding(FMargin(0.f));
	}
	Bubble = BubbleButtonWidget;
	if (UOverlaySlot* BubbleSlot = Root->AddChildToOverlay(BubbleButtonWidget))
	{
		BubbleSlot->SetHorizontalAlignment(HAlign_Left);
		BubbleSlot->SetVerticalAlignment(VAlign_Bottom);
		BubbleSlot->SetPadding(FMargin(22.f, 0.f, 0.f, 70.f));
	}

	BuildInvite(Root);
}

void UPTChatWidget::SetOpen(bool bInOpen)
{
	bOpen = bInOpen;
	if (WindowBox && Bubble && UnreadDot)
	{
		WindowBox->SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		Bubble->SetVisibility(bOpen ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
		if (bOpen)
		{
			UnreadDot->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UPTChatWidget::HandleTradeView()
{
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	// A trade that opens brings its talk tab, chosen; the tab stays after the trade until it is closed by hand.
	if (Owner && Owner->GetTradeView().bOpen && !bDealTab)
	{
		bDealTab = true;
		Channel = EPTChatChannel::Deal;
		SetOpen(true);
		RefreshTabs();
		Refresh();
	}
}

void UPTChatWidget::StartPrivate(const FString& Name)
{
	if (!Input || Name.IsEmpty())
	{
		return;
	}
	SetOpen(true);
	Input->SetText(FText::AsCultureInvariant(FString::Printf(TEXT("/p %s "), *Name)));
	FocusInput();
}

void UPTChatWidget::FocusInput()
{
	// On the next frame: the key press or the click that asked for it is still being handled.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (Input && bOpen)
			{
				Input->SetKeyboardFocus();
			}
		}));
	}
}

void UPTChatWidget::BuildInvite(UOverlay* Root)
{
	using namespace PTChatPrivate;
	const FLinearColor Green = PTUIStyle::HealthGreen();
	const auto MakeText = [this](const FText& Content, EPTFont Font, int32 Points, const FLinearColor& Color, FName Weight)
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Content);
		Block->SetColorAndOpacity(FSlateColor(Color));
		PTUIStyle::SetFont(Block, Font, Points, Weight);
		return Block;
	};

	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Invite"));
	Size->SetWidthOverride(440.f);
	InviteCard = Size;
	if (UOverlaySlot* SizeSlot = Root->AddChildToOverlay(Size))
	{
		SizeSlot->SetHorizontalAlignment(HAlign_Left);
		// The top left corner: nothing of the HUD lives there (the canvas only says "in the corner").
		SizeSlot->SetVerticalAlignment(VAlign_Top);
		SizeSlot->SetPadding(FMargin(22.f, 22.f, 0.f, 0.f));
	}
	UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Card->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x0c, 0x12, 0x24, 0.95f), 18.f, FLinearColor(Green.R, Green.G, Green.B, 0.53f), 1.f));
	Card->SetPadding(FMargin(18.f, 16.f));
	Size->AddChild(Card);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Card->SetContent(Column);

	UHorizontalBox* Top = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Column->AddChildToVerticalBox(Top);
	UVerticalBox* Words = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Words->AddChildToVerticalBox(MakeText(ChatText(TEXT("Invite.Kind")).ToUpper(), EPTFont::Mono, 8, Green, TEXT("Bold")));
	InviteTitle = MakeText(FText::GetEmpty(), EPTFont::Text, 12, White, TEXT("Bold"));
	InviteTitle->SetAutoWrapText(true);
	if (UVerticalBoxSlot* TitleSlot = Words->AddChildToVerticalBox(InviteTitle))
	{
		TitleSlot->SetPadding(FMargin(0.f, 3.f, 0.f, 0.f));
	}
	if (UHorizontalBoxSlot* WordsSlot = Top->AddChildToHorizontalBox(Words))
	{
		WordsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		WordsSlot->SetVerticalAlignment(VAlign_Center);
	}
	// The canvas draws a ring that empties; here the seconds inside a ring.
	UBorder* Ring = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Ring->SetBrush(PTUIStyle::Round(FLinearColor::Transparent, 20.f, Green, 3.f));
	Ring->SetHorizontalAlignment(HAlign_Center);
	Ring->SetVerticalAlignment(VAlign_Center);
	InviteSeconds = MakeText(FText::GetEmpty(), EPTFont::Mono, 9, White, TEXT("Bold"));
	Ring->SetContent(InviteSeconds);
	USizeBox* RingSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	RingSize->SetWidthOverride(40.f);
	RingSize->SetHeightOverride(40.f);
	RingSize->AddChild(Ring);
	if (UHorizontalBoxSlot* RingSlot = Top->AddChildToHorizontalBox(RingSize))
	{
		RingSlot->SetVerticalAlignment(VAlign_Center);
		RingSlot->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));
	}

	UHorizontalBox* Buttons = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* ButtonsSlot = Column->AddChildToVerticalBox(Buttons))
	{
		ButtonsSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
	}
	const auto AddButton = [this, Buttons, &MakeText](int32 Index, const TCHAR* Key, const FSlateBrush& Brush,
		const FLinearColor& Ink, TObjectPtr<UTextBlock>& OutLabel)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(PTChatPrivate::FlatButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrush(Brush);
		Frame->SetPadding(FMargin(14.f, 10.f));
		OutLabel = MakeText(PTChatPrivate::ChatText(Key), EPTFont::Text, 11, Ink, TEXT("Bold"));
		Frame->SetContent(OutLabel);
		Button->SetContent(Frame);
		if (UButtonSlot* ContentSlot = Cast<UButtonSlot>(Button->GetContentSlot()))
		{
			ContentSlot->SetPadding(FMargin(0.f));
		}
		if (UHorizontalBoxSlot* ButtonSlot = Buttons->AddChildToHorizontalBox(Button))
		{
			ButtonSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
		}
	};
	AddButton(AcceptButton, TEXT("Invite.Accept"), PTUIStyle::Round(Green, 12.f), PTUIStyle::Hex(0x08, 0x30, 0x1a), InviteAcceptLabel);
	AddButton(DeclineButton, TEXT("Invite.Decline"), PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.06f), 12.f,
		FLinearColor(1.f, 1.f, 1.f, 0.18f), 1.f), White, InviteDeclineLabel);
}

void UPTChatWidget::RefreshTabs()
{
	using namespace PTChatPrivate;
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const uint8 Joined = Owner ? Owner->GetJoinedChatChannels() : 0;
	// A removed channel's tab goes; if it was the chosen one, the box writes nearby again.
	if (const uint8 Bit = PTSocial::OptionalChannelBit(Channel); Bit != 0 && (Joined & Bit) == 0)
	{
		Channel = EPTChatChannel::Say;
	}
	if (Channel == EPTChatChannel::Deal && !bDealTab)
	{
		Channel = EPTChatChannel::Say;
	}
	for (int32 Index = 0; Index < TabButtons.Num(); ++Index)
	{
		const uint8 Bit = PTSocial::OptionalChannelBit(Tabs[Index]);
		const bool bShown = Tabs[Index] == EPTChatChannel::Deal ? bDealTab : Bit == 0 || (Joined & Bit) != 0;
		TabButtons[Index]->SetVisibility(bShown ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (CloseDealWidget)
	{
		CloseDealWidget->SetVisibility(bDealTab ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (TradeToggleLabel && HelpToggleLabel)
	{
		const auto Toggle = [](bool bJoined, const FText& Name)
		{
			return FText::Format(ChatText(bJoined ? TEXT("Chat.Channel.Remove") : TEXT("Chat.Channel.Add")), Name);
		};
		TradeToggleLabel->SetText(Toggle((Joined & PTSocial::OptionalChannelBit(EPTChatChannel::Trade)) != 0, ChatText(ChannelKey(EPTChatChannel::Trade))));
		HelpToggleLabel->SetText(Toggle((Joined & PTSocial::OptionalChannelBit(EPTChatChannel::Help)) != 0, ChatText(ChannelKey(EPTChatChannel::Help))));
	}
	for (int32 Index = 0; Index < TabFrames.Num(); ++Index)
	{
		const bool bOn = Tabs[Index] == Channel;
		TabFrames[Index]->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, bOn ? 0.1f : 0.f), 8.f));
		TabFrames[Index]->SetRenderOpacity(bOn ? 1.f : 0.6f);
	}
	if (ChannelTag)
	{
		ChannelTag->SetText(ChatText(ChannelKey(Channel)).ToUpper());
		ChannelTag->SetColorAndOpacity(FSlateColor(ChannelColor(Channel)));
	}
}

void UPTChatWidget::Refresh()
{
	using namespace PTChatPrivate;
	if (!LinesBox)
	{
		return;
	}
	LinesBox->ClearChildren();
	const APlayerState* Me = GetOwningPlayerState();
	const FString MyName = Me ? Me->GetPlayerName() : FString();
	// Only the chosen tab's lines (and private lines and notices), the last MaxShown of them.
	TArray<int32> Shown;
	for (int32 Index = Lines.Num() - 1; Index >= 0 && Shown.Num() < MaxShown; --Index)
	{
		if (ShowsLine(Channel, Lines[Index].Channel, Lines[Index].bSystem))
		{
			Shown.Insert(Index, 0);
		}
	}
	for (const int32 Index : Shown)
	{
		const FLine& Line = Lines[Index];
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		const FLinearColor Color = Line.bSystem ? NoticeColor : ChannelColor(Line.Channel);
		if (!Line.bSystem)
		{
			// A private line this player sent says whom it went to; every other line says who spoke.
			const bool bSent = Line.Channel == EPTChatChannel::Whisper && Line.From == MyName && !Line.Target.IsEmpty();
			const FText Who = bSent ? FText::Format(ChatText(TEXT("Chat.WhisperTo")), FText::AsCultureInvariant(Line.Target)) : FText::AsCultureInvariant(Line.From);
			UTextBlock* Name = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Name->SetText(FText::Format(Line.Channel == EPTChatChannel::Announce ? ChatText(TEXT("Chat.AnnounceFrom")) : FText::AsCultureInvariant(TEXT("{0}:")), Who));
			Name->SetColorAndOpacity(FSlateColor(Color));
			PTUIStyle::SetFont(Name, EPTFont::Text, 10, TEXT("Bold"));
			if (UHorizontalBoxSlot* NameSlot = Row->AddChildToHorizontalBox(Name))
			{
				NameSlot->SetPadding(FMargin(0.f, 0.f, 6.f, 0.f));
			}
		}
		UTextBlock* Body = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Body->SetText(Line.Text);
		Body->SetColorAndOpacity(FSlateColor(Line.bSystem || Line.Channel != EPTChatChannel::Say ? Color : PTUIStyle::Hex(0xc7, 0xd2, 0xec)));
		Body->SetAutoWrapText(true);
		PTUIStyle::SetFont(Body, EPTFont::Text, 10, TEXT("Regular"));
		if (UHorizontalBoxSlot* BodySlot = Row->AddChildToHorizontalBox(Body))
		{
			BodySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
		if (UVerticalBoxSlot* RowSlot = LinesBox->AddChildToVerticalBox(Row))
		{
			RowSlot->SetPadding(FMargin(0.f, 2.f));
		}
	}
}

void UPTChatWidget::RefreshInvite()
{
	UWorld* World = GetWorld();
	if (!InviteCard || !World)
	{
		return;
	}
	const double Remaining = InviteEnd - World->GetTimeSeconds();
	if (Remaining <= 0.0)
	{
		InviteCard->SetVisibility(ESlateVisibility::Collapsed);
		World->GetTimerManager().ClearTimer(InviteTimer);
		RefreshInviteGamepad(false);
		return;
	}
	InviteCard->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	InviteSeconds->SetText(FText::AsNumber(FMath::CeilToInt32(Remaining)));
	RefreshInviteGamepad(true);
}

void UPTChatWidget::RefreshInviteGamepad(bool bCardUp)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const bool bGamepad = bCardUp && Owner && Owner->IsUsingGamepad();
	if (InviteAcceptLabel && InviteDeclineLabel)
	{
		InviteAcceptLabel->SetText(PTChatPrivate::ChatText(bGamepad ? TEXT("Invite.Accept.Pad") : TEXT("Invite.Accept")));
		InviteDeclineLabel->SetText(PTChatPrivate::ChatText(bGamepad ? TEXT("Invite.Decline.Pad") : TEXT("Invite.Decline")));
	}
	if (!Owner)
	{
		bInviteHasGamepad = false;
		return;
	}
	if (bInviteHasGamepad && !bGamepad)
	{
		Owner->PopUiList(this);
		bInviteHasGamepad = false;
	}
	if (bGamepad && !bInviteHasGamepad && !Owner->HasUiList())
	{
		FPTUiListHandler Handler;
		Handler.Side = [this](int32) { HandleClicked(PTChatPrivate::DeclineButton); };
		Handler.Activate = [this]() { HandleClicked(PTChatPrivate::AcceptButton); };
		Owner->PushUiList(this, MoveTemp(Handler));
		bInviteHasGamepad = true;
	}
}

void UPTChatWidget::AddSystemLine(const FText& Text)
{
	FLine& Line = Lines.AddDefaulted_GetRef();
	Line.bSystem = true;
	Line.Text = Text;
	if (Lines.Num() > PTChatPrivate::MaxKept)
	{
		Lines.RemoveAt(0);
	}
	Refresh();
	// What the server answered to this player is read now: the window opens for it.
	SetOpen(true);
}

void UPTChatWidget::HandleChat(EPTChatChannel InChannel, const FString& From, const FString& Target, const FString& Text)
{
	FLine& Line = Lines.AddDefaulted_GetRef();
	Line.Channel = InChannel;
	Line.From = From;
	Line.Target = Target;
	// What a player wrote is shown as it is, never looked up as a text of the game.
	Line.Text = FText::AsCultureInvariant(Text);
	if (Lines.Num() > PTChatPrivate::MaxKept)
	{
		Lines.RemoveAt(0);
	}
	Refresh();
	if (!bOpen && UnreadDot)
	{
		UnreadDot->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UPTChatWidget::HandleNotice(EPTSocialNotice Notice, const FString& Name)
{
	AddSystemLine(FText::Format(PTChatPrivate::ChatText(NoticeKey(Notice)), FText::AsCultureInvariant(Name)));
	// An answer about the invite on screen (joined, gone) takes the card away.
	if (Notice == EPTSocialNotice::Joined || Notice == EPTSocialNotice::InviteGone || Notice == EPTSocialNotice::PartyFull)
	{
		InviteEnd = 0.0;
		RefreshInvite();
	}
}

void UPTChatWidget::HandleInvite(const FString& From, float Seconds)
{
	UWorld* World = GetWorld();
	if (!World || !InviteTitle)
	{
		return;
	}
	InviteTitle->SetText(FText::Format(PTChatPrivate::ChatText(TEXT("Invite.Title")), FText::AsCultureInvariant(From)));
	InviteEnd = World->GetTimeSeconds() + Seconds;
	World->GetTimerManager().SetTimer(InviteTimer, this, &ThisClass::RefreshInvite, 0.25f, true);
	RefreshInvite();
}

void UPTChatWidget::HandleClicked(int32 Index)
{
	using namespace PTChatPrivate;
	if (Index >= FirstTab && Index < FirstTab + UE_ARRAY_COUNT(Tabs))
	{
		Channel = Tabs[Index - FirstTab];
		RefreshTabs();
		Refresh(); // the lines of the chosen tab (F09 of 18/10)
		return;
	}
	if (Index == CloseDealButton)
	{
		// The trade's talk goes, and what was said in it with it (the owner, 18/10).
		bDealTab = false;
		Lines.RemoveAll([](const FLine& Line) { return Line.Channel == EPTChatChannel::Deal; });
		RefreshTabs();
		Refresh();
		return;
	}
	if (Index == AddChannelsButton && ChannelsRow)
	{
		ChannelsRow->SetVisibility(ChannelsRow->IsVisible() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
		return;
	}
	if (Index == TradeToggleButton || Index == HelpToggleButton)
	{
		if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
		{
			const EPTChatChannel Wanted = Index == TradeToggleButton ? EPTChatChannel::Trade : EPTChatChannel::Help;
			Owner->RequestChatChannel(Wanted, (Owner->GetJoinedChatChannels() & PTSocial::OptionalChannelBit(Wanted)) == 0);
		}
		return;
	}
	if (Index == BubbleButton)
	{
		SetOpen(true);
		FocusInput();
		return;
	}
	if (Index == AcceptButton || Index == DeclineButton)
	{
		if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
		{
			Owner->RequestPartyAnswer(Index == AcceptButton);
		}
		InviteEnd = 0.0;
		RefreshInvite();
	}
}

void UPTChatWidget::HandleKeyDown(const FKeyEvent& Event)
{
	// Enter with no text box in use puts the cursor in the chat box. The focus moves on the next frame: this same
	// key press would otherwise reach the box and send an empty line.
	if (Event.GetKey() != EKeys::Enter || !Input || !IsVisible() || !FSlateApplication::IsInitialized())
	{
		return;
	}
	const TSharedPtr<SWidget> Focused = FSlateApplication::Get().GetKeyboardFocusedWidget();
	if (Focused.IsValid() && Focused->GetType().ToString().Contains(TEXT("EditableText")))
	{
		return;
	}
	SetOpen(true);
	FocusInput();
}

void UPTChatWidget::HandleCommitted(const FText& Text, ETextCommit::Type Method)
{
	if (Method != ETextCommit::OnEnter && Method != ETextCommit::OnCleared)
	{
		return;
	}
	// Enter on an empty line, or Esc, puts the chat away.
	if (Method == ETextCommit::OnCleared || Text.ToString().TrimStartAndEnd().IsEmpty())
	{
		SetOpen(false);
	}
	if (Method == ETextCommit::OnEnter)
	{
		const FString Line = Text.ToString();
		const int32 Max = GetDefault<UPTSocialSettings>()->MaxChatLength;
		if (!Line.TrimStartAndEnd().IsEmpty() && PTSocial::CleanMessage(Line, Max).IsEmpty())
		{
			AddSystemLine(FText::Format(PTChatPrivate::ChatText(TEXT("Chat.TooLong")), FText::AsNumber(Max)));
		}
		else if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
		{
			Owner->RequestChatLine(Channel, Line);
		}
	}
	Input->SetText(FText::GetEmpty());
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
}
