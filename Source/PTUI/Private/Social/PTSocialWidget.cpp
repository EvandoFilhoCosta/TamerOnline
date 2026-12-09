// Copyright TamerOnline. All Rights Reserved.

#include "Social/PTSocialWidget.h"
#include "Common/PTIndexedButton.h"
#include "Framework/PTPlayerController.h"
#include "Characters/PTTrainerCharacter.h"
#include "PTOnlineSubsystem.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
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
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "Misc/CommandLine.h"
#include "Misc/App.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace PTSocialPanel
{
	// The buttons, by the index their click carries.
	constexpr int32 CloseButton = 0;
	constexpr int32 InviteButton = 1;
	constexpr int32 LeaveButtonIndex = 2;
	constexpr int32 FirstRemove = 100;
	constexpr int32 FirstNearby = 200;
	constexpr int32 FirstLead = 300;
	constexpr int32 FirstTab = 10;
	/** The party's three options (experience, loot, capture), in the order of PTPartyOption's bits. */
	constexpr int32 FirstOption = 70;
	const TCHAR* OptionKeys[] = { TEXT("Social.Group.Option.Xp"), TEXT("Social.Group.Option.Loot"), TEXT("Social.Group.Option.Capture") };
	constexpr int32 FirstNearbyFriend = 400;
	constexpr int32 FirstFriendRemove = 500;
	constexpr int32 FirstRequestAccept = 600;
	constexpr int32 FirstRequestDecline = 700;
	constexpr int32 FirstNearbyTrade = 800;
	// The owner, 18/10: friends get group, message and trade; group members get "add friend".
	constexpr int32 FirstFriendInvite = 900;
	constexpr int32 FirstFriendMessage = 1000;
	constexpr int32 FirstFriendTrade = 1100;
	constexpr int32 FirstMemberFriend = 1200;
	const TCHAR* const TabKeys[] = { TEXT("Social.Tab.Group"), TEXT("Social.Tab.Nearby"), TEXT("Social.Tab.Friends"), TEXT("Social.Tab.Requests") };
	/** The requests tab (the owner, 18/10): only while someone asked, with how many. */
	constexpr int32 RequestsTab = 3;
	/** How often the open panel looks again at who is near (seconds). */
	constexpr float NearbyInterval = 1.f;

	const FLinearColor White = PTUIStyle::Hex(0xf1, 0xf3, 0xf8);
	const FLinearColor Soft = PTUIStyle::Hex(0xc7, 0xd2, 0xec);

	FText PanelText(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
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

bool UPTSocialWidget::IsLeader(const TArray<FString>& InNames, const FString& MyName)
{
	return InNames.Num() > 0 && !MyName.IsEmpty() && InNames[0] == MyName;
}

TArray<FString> UPTSocialWidget::PickNearby(const TArray<FString>& InSight, const TArray<FString>& Party, const FString& MyName)
{
	TArray<FString> Picked;
	for (const FString& Name : InSight)
	{
		if (!Name.IsEmpty() && Name != MyName && !Party.Contains(Name))
		{
			Picked.AddUnique(Name);
		}
	}
	Picked.Sort();
	return Picked;
}

int32 UPTSocialWidget::MoveHighlight(int32 Index, int32 Delta, int32 Num)
{
	return Num <= 0 ? 0 : FMath::Clamp(Index + FMath::Sign(Delta), 0, Num - 1);
}

void UPTSocialWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTSocialWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		ToggleHandle = Owner->OnSocialToggle.AddUObject(this, &ThisClass::Toggle);
		PartyHandle = Owner->OnPartyChanged.AddUObject(this, &ThisClass::Refresh);
		PanelCloseHandle = Owner->OnPanelShouldClose.AddUObject(this, &ThisClass::HandlePanelShouldClose);
	}
	// The requests tab shows only while someone asked; new requests are looked for while playing (the owner, 18/10).
	if (TabButtons.IsValidIndex(PTSocialPanel::RequestsTab))
	{
		TabButtons[PTSocialPanel::RequestsTab]->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (UWorld* World = GetWorld(); World && !FApp::IsUnattended())
	{
		const float Every = GetDefault<UPTSocialSettings>()->FriendRequestsCheckSeconds;
		World->GetTimerManager().SetTimer(RequestsTimer, this, &ThisClass::CheckRequests, Every, true, 10.f);
	}
	// -PTSocialPreview: the panel with a party of three, to look at it (a local picture, then the game closes).
	if (FParse::Param(FCommandLine::Get(), TEXT("PTSocialPreview")))
	{
		bPreview = true;
		const APlayerState* Me = GetOwningPlayerState();
		Names = { Me ? Me->GetPlayerName() : FString(TEXT("Me")), TEXT("Ana"), TEXT("Duda") };
		Nearby = { TEXT("Leo"), TEXT("Rafa") };
		int32 PreviewTab = 0;
		FParse::Value(FCommandLine::Get(), TEXT("PTSocialTab="), PreviewTab);
		SetTab(PreviewTab);
		SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		Refresh();
		FTimerHandle ShotTimer;
		GetWorld()->GetTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateWeakLambda(this, []()
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/TamerOnline_Local/Social/0.png"), true, false);
		}), 6.f, false);
		FTimerHandle ExitTimer;
		GetWorld()->GetTimerManager().SetTimer(ExitTimer, FTimerDelegate::CreateWeakLambda(this, []() { FPlatformMisc::RequestExit(false); }), 9.f, false);
	}
}

void UPTSocialWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RequestsTimer);
	}
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnSocialToggle.Remove(ToggleHandle);
		Owner->OnPartyChanged.Remove(PartyHandle);
		Owner->OnPanelShouldClose.Remove(PanelCloseHandle);
		Owner->NotifyPanelClosed(this);
	}
	Super::NativeDestruct();
}

void UPTSocialWidget::BuildLayout()
{
	using namespace PTSocialPanel;
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	const auto MakeText = [this](const FText& Content, EPTFont Font, int32 Points, const FLinearColor& Color, FName Weight)
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Content);
		Block->SetColorAndOpacity(FSlateColor(Color));
		PTUIStyle::SetFont(Block, Font, Points, Weight);
		return Block;
	};
	const auto MakeButton = [this, &MakeText](int32 Index, const FText& Label, const FSlateBrush& Brush, const FLinearColor& Ink)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(PTSocialPanel::FlatButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrush(Brush);
		Frame->SetPadding(FMargin(14.f, 11.f));
		Frame->SetHorizontalAlignment(HAlign_Center);
		Frame->SetContent(MakeText(Label, EPTFont::Text, 11, Ink, TEXT("Bold")));
		Button->SetContent(Frame);
		if (UButtonSlot* ContentSlot = Cast<UButtonSlot>(Button->GetContentSlot()))
		{
			ContentSlot->SetHorizontalAlignment(HAlign_Fill);
			ContentSlot->SetPadding(FMargin(0.f));
		}
		return Button;
	};

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	// The canvas's window: 560 wide, the height of the screen less its margins, on the right.
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(560.f);
	if (UOverlaySlot* SizeSlot = Root->AddChildToOverlay(Size))
	{
		SizeSlot->SetHorizontalAlignment(HAlign_Right);
		SizeSlot->SetVerticalAlignment(VAlign_Fill);
		SizeSlot->SetPadding(FMargin(0.f, 22.f, 22.f, 22.f));
	}
	UBorder* Window = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Window"));
	Window->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.92f), 22.f, PTUIStyle::Cyan(0.3f), 1.f));
	Window->SetPadding(FMargin(22.f));
	Size->AddChild(Window);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Window->SetContent(Column);
	const auto Add = [Column](UWidget* Widget, float Top)
	{
		UVerticalBoxSlot* WidgetSlot = Column->AddChildToVerticalBox(Widget);
		if (WidgetSlot)
		{
			WidgetSlot->SetPadding(FMargin(0.f, Top, 0.f, 0.f));
		}
		return WidgetSlot;
	};

	UHorizontalBox* Head = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UHorizontalBoxSlot* TitleSlot = Head->AddChildToHorizontalBox(MakeText(PanelText(TEXT("Social.Title")).ToUpper(), EPTFont::Display, 30, White, TEXT("Bold"))))
	{
		TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	if (UHorizontalBoxSlot* ClosePlacement = Head->AddChildToHorizontalBox(PTUIStyle::MakeCloseButton(WidgetTree, CloseButton,
		FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked))))
	{
		ClosePlacement->SetVerticalAlignment(VAlign_Center);
	}
	Add(Head, 0.f);

	// The tabs (ADR-033): the party, who is near, the friends.
	UHorizontalBox* TabRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(TabKeys); ++Index)
	{
		UPTIndexedButton* TabButton = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		TabButton->Setup(FirstTab + Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		TabButton->SetStyle(FlatButton());
		UBorder* TabFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		TabFrame->SetPadding(FMargin(16.f, 9.f));
		UTextBlock* TabLabel = MakeText(PanelText(TabKeys[Index]), EPTFont::Text, 12, White, TEXT("SemiBold"));
		TabFrame->SetContent(TabLabel);
		TabLabels.Add(TabLabel);
		TabButtons.Add(TabButton);
		TabButton->SetContent(TabFrame);
		if (UButtonSlot* ContentSlot = Cast<UButtonSlot>(TabButton->GetContentSlot()))
		{
			ContentSlot->SetPadding(FMargin(0.f));
		}
		if (UHorizontalBoxSlot* TabSlot = TabRow->AddChildToHorizontalBox(TabButton))
		{
			TabSlot->SetPadding(FMargin(0.f, 0.f, 6.f, 0.f));
		}
		TabFrames.Add(TabFrame);
	}
	Add(TabRow, 14.f);
	UHorizontalBox* Community = WidgetTree->ConstructWidget<UHorizontalBox>();
	const TCHAR* CommunityKeys[] = { TEXT("Community.Mail"), TEXT("Community.Ranking"), TEXT("Community.Finder"), TEXT("Community.Guild") };
	for (int32 Index = 0; Index < 4; ++Index)
	{
		Community->AddChildToHorizontalBox(MakeButton(2000 + Index, PanelText(CommunityKeys[Index]), PTUIStyle::Round(PTUIStyle::Cyan(0.12f), 10.f), White));
	}
	Add(Community, 10.f);
	Add(MakeText(PanelText(TEXT("Community.SocialHint")), EPTFont::Text, 10, Soft, TEXT("Regular")), 4.f);

	UHorizontalBox* CountRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	CountText = MakeText(FText::GetEmpty(), EPTFont::Display, 18, White, TEXT("SemiBold"));
	if (UHorizontalBoxSlot* CountSlot = CountRow->AddChildToHorizontalBox(CountText))
	{
		CountSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	LeaderText = MakeText(PanelText(TEXT("Social.Group.Leader")).ToUpper(), EPTFont::Mono, 8, PTUIStyle::Gold(), TEXT("Bold"));
	if (UHorizontalBoxSlot* LeaderSlot = CountRow->AddChildToHorizontalBox(LeaderText))
	{
		LeaderSlot->SetVerticalAlignment(VAlign_Center);
	}
	Add(CountRow, 18.f);
	PartyWidgets.Add(CountRow);

	MembersBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Members"));
	Add(MembersBox, 6.f);
	PartyWidgets.Add(MembersBox);

	OptionsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PartyOptions"));
	Add(OptionsBox, 10.f);
	PartyWidgets.Add(OptionsBox);

	UTextBlock* XpNote = MakeText(PanelText(TEXT("Social.Group.Xp")), EPTFont::Text, 10, Soft, TEXT("Regular"));
	XpNote->SetAutoWrapText(true);
	Add(XpNote, 14.f);
	PartyWidgets.Add(XpNote);

	NearbyTitle = MakeText(PanelText(TEXT("Social.Nearby.Title")).ToUpper(), EPTFont::Mono, 8, PTUIStyle::Label(), TEXT("Bold"));
	Add(NearbyTitle, 18.f);
	NearWidgets.Add(NearbyTitle);
	NearbyBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Nearby"));
	Add(NearbyBox, 0.f);
	NearWidgets.Add(NearbyBox);

	FriendsNote = MakeText(FText::GetEmpty(), EPTFont::Text, 10, Soft, TEXT("Regular"));
	FriendsNote->SetAutoWrapText(true);
	Add(FriendsNote, 18.f);
	FriendWidgets.Add(FriendsNote);
	FriendsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Friends"));
	Add(FriendsBox, 0.f);
	FriendWidgets.Add(FriendsBox);

	if (UVerticalBoxSlot* GapSlot = Column->AddChildToVerticalBox(WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass())))
	{
		GapSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	UHorizontalBox* InviteRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	InviteBox = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("InviteName"));
	InviteBox->SetHintText(PanelText(TEXT("Social.Group.InviteHint")));
	FEditableTextBoxStyle BoxStyle = InviteBox->WidgetStyle;
	BoxStyle.SetFont(PTUIStyle::Font(EPTFont::Text, 10, TEXT("Regular")));
	BoxStyle.SetForegroundColor(FSlateColor(White));
	BoxStyle.SetFocusedForegroundColor(FSlateColor(White));
	BoxStyle.SetBackgroundImageNormal(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.04f), 12.f, FLinearColor(1.f, 1.f, 1.f, 0.14f), 1.f));
	BoxStyle.SetBackgroundImageHovered(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.07f), 12.f, FLinearColor(1.f, 1.f, 1.f, 0.2f), 1.f));
	BoxStyle.SetBackgroundImageFocused(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.07f), 12.f, PTUIStyle::Cyan(0.6f), 1.f));
	BoxStyle.SetPadding(FMargin(12.f, 10.f));
	InviteBox->WidgetStyle = BoxStyle;
	InviteBox->OnTextCommitted.AddDynamic(this, &ThisClass::HandleCommitted);
	if (UHorizontalBoxSlot* BoxSlot = InviteRow->AddChildToHorizontalBox(InviteBox))
	{
		BoxSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		BoxSlot->SetVerticalAlignment(VAlign_Center);
		BoxSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
	}
	UPTIndexedButton* NameButton = MakeButton(InviteButton, PanelText(TEXT("Social.Group.Invite")), PTUIStyle::Round(PTUIStyle::Gold(), 12.f), PTUIStyle::Hex(0x1d, 0x15, 0x00));
	if (const UBorder* NameFrame = Cast<UBorder>(NameButton->GetContent()))
	{
		NameButtonText = Cast<UTextBlock>(NameFrame->GetContent());
	}
	InviteRow->AddChildToHorizontalBox(NameButton);
	Add(InviteRow, 0.f);

	LeaveButton = MakeButton(LeaveButtonIndex, PanelText(TEXT("Social.Group.Leave")),
		PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.05f), 12.f, FLinearColor(1.f, 1.f, 1.f, 0.18f), 1.f), White);
	Add(LeaveButton, 10.f);
	SetTab(0);
}

void UPTSocialWidget::Refresh()
{
	using namespace PTSocialPanel;
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!MembersBox || !Owner)
	{
		return;
	}
	// The friends tab open: who is online is asked again now and then (F24 of 18/10: a friend that left stayed "online").
	if (const UWorld* World = GetWorld(); World && Tab >= 2 && !bPreview && World->GetTimeSeconds() - LastFriendsAsk >= GetDefault<UPTSocialSettings>()->FriendsOpenRefreshSeconds)
	{
		LastFriendsAsk = World->GetTimeSeconds();
		AskFriends();
	}
	const APlayerState* Me = GetOwningPlayerState();
	const FString MyName = Me ? Me->GetPlayerName() : FString();
	if (!bPreview)
	{
		Names = Owner->GetPartyNames();
		// Who is near: the trainers this machine has (the server only sends the ones in range).
		TArray<FString> InSight;
		for (TActorIterator<APTTrainerCharacter> It(GetWorld()); It; ++It)
		{
			if (const APlayerState* State = It->GetPlayerState())
			{
				InSight.Add(State->GetPlayerName());
			}
		}
		Nearby = PickNearby(InSight, Names, MyName);
	}
	Highlight = MoveHighlight(Highlight, 0, Nearby.Num());
	const bool bLead = IsLeader(Names, MyName);
	const int32 Max = GetDefault<UPTSocialSettings>()->MaxPartySize;
	CountText->SetText(Names.IsEmpty() ? PanelText(TEXT("Social.Group.None"))
		: FText::Format(PanelText(TEXT("Social.Group.Count")), FText::AsNumber(Names.Num()), FText::AsNumber(Max)).ToUpper());
	LeaderText->SetVisibility(bLead && Tab == 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	LeaveButton->SetVisibility(Names.IsEmpty() || Tab != 0 ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);

	MembersBox->ClearChildren();
	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		UBorder* RowFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		RowFrame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.03f), 14.f));
		RowFrame->SetPadding(FMargin(12.f, 10.f));
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		RowFrame->SetContent(Row);
		// The canvas draws a round picture of the player; the game has none yet: the name's first letter.
		UBorder* Avatar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Avatar->SetBrush(PTUIStyle::Round(Index == 0 ? PTUIStyle::Gold(0.9f) : PTUIStyle::Cyan(0.5f), 20.f));
		Avatar->SetHorizontalAlignment(HAlign_Center);
		Avatar->SetVerticalAlignment(VAlign_Center);
		UTextBlock* Letter = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Letter->SetText(FText::AsCultureInvariant(Names[Index].Left(1).ToUpper()));
		Letter->SetColorAndOpacity(FSlateColor(PTUIStyle::Ink()));
		PTUIStyle::SetFont(Letter, EPTFont::Display, 16, TEXT("Bold"));
		Avatar->SetContent(Letter);
		USizeBox* AvatarSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		AvatarSize->SetWidthOverride(40.f);
		AvatarSize->SetHeightOverride(40.f);
		AvatarSize->AddChild(Avatar);
		Row->AddChildToHorizontalBox(AvatarSize);

		UTextBlock* Name = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Name->SetText(FText::AsCultureInvariant(Names[Index]));
		Name->SetColorAndOpacity(FSlateColor(White));
		PTUIStyle::SetFont(Name, EPTFont::Text, 11, TEXT("Bold"));
		if (UHorizontalBoxSlot* NameSlot = Row->AddChildToHorizontalBox(Name))
		{
			NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			NameSlot->SetVerticalAlignment(VAlign_Center);
			NameSlot->SetPadding(FMargin(12.f, 0.f));
		}
		if (Names[Index] != MyName && !IsFriend(Names[Index]))
		{
			// The owner, 18/10: a member becomes a friend from here, without leaving the group.
			UPTIndexedButton* Befriend = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
			Befriend->Setup(FirstMemberFriend + Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
			Befriend->SetStyle(FlatButton());
			UBorder* BefriendFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			BefriendFrame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.05f), 10.f, PTUIStyle::HealthGreen(), 1.f));
			BefriendFrame->SetPadding(FMargin(10.f, 7.f));
			UTextBlock* BefriendLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			BefriendLabel->SetText(PanelText(TEXT("Social.Nearby.AddFriend")));
			BefriendLabel->SetColorAndOpacity(FSlateColor(PTUIStyle::HealthGreen()));
			PTUIStyle::SetFont(BefriendLabel, EPTFont::Text, 9, TEXT("SemiBold"));
			BefriendFrame->SetContent(BefriendLabel);
			Befriend->SetContent(BefriendFrame);
			if (UHorizontalBoxSlot* BefriendSlot = Row->AddChildToHorizontalBox(Befriend))
			{
				BefriendSlot->SetVerticalAlignment(VAlign_Center);
				BefriendSlot->SetPadding(FMargin(0.f, 0.f, 6.f, 0.f));
			}
		}
		if (Index == 0)
		{
			UTextBlock* Tag = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Tag->SetText(PanelText(TEXT("Social.Group.LeaderTag")).ToUpper());
			Tag->SetColorAndOpacity(FSlateColor(PTUIStyle::Gold()));
			PTUIStyle::SetFont(Tag, EPTFont::Mono, 8, TEXT("Bold"));
			if (UHorizontalBoxSlot* TagSlot = Row->AddChildToHorizontalBox(Tag))
			{
				TagSlot->SetVerticalAlignment(VAlign_Center);
			}
		}
		else if (bLead)
		{
			UPTIndexedButton* Remove = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
			Remove->Setup(FirstRemove + Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
			Remove->SetStyle(FlatButton());
			UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			Frame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.05f), 10.f, FLinearColor(1.f, 1.f, 1.f, 0.14f), 1.f));
			Frame->SetPadding(FMargin(10.f, 7.f));
			UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Label->SetText(PanelText(TEXT("Social.Group.Remove")));
			Label->SetColorAndOpacity(FSlateColor(Soft));
			PTUIStyle::SetFont(Label, EPTFont::Text, 9, TEXT("SemiBold"));
			Frame->SetContent(Label);
			Remove->SetContent(Frame);
			UPTIndexedButton* Lead = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
			Lead->Setup(FirstLead + Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
			Lead->SetStyle(FlatButton());
			UBorder* LeadFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			LeadFrame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.05f), 10.f, PTUIStyle::Gold(0.4f), 1.f));
			LeadFrame->SetPadding(FMargin(10.f, 7.f));
			UTextBlock* LeadLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			LeadLabel->SetText(PanelText(TEXT("Social.Group.MakeLeader")));
			LeadLabel->SetColorAndOpacity(FSlateColor(PTUIStyle::Gold()));
			PTUIStyle::SetFont(LeadLabel, EPTFont::Text, 9, TEXT("SemiBold"));
			LeadFrame->SetContent(LeadLabel);
			Lead->SetContent(LeadFrame);
			if (UHorizontalBoxSlot* LeadSlot = Row->AddChildToHorizontalBox(Lead))
			{
				LeadSlot->SetVerticalAlignment(VAlign_Center);
				LeadSlot->SetPadding(FMargin(0.f, 0.f, 6.f, 0.f));
			}
			if (UHorizontalBoxSlot* RemoveSlot = Row->AddChildToHorizontalBox(Remove))
			{
				RemoveSlot->SetVerticalAlignment(VAlign_Center);
			}
		}
		if (UVerticalBoxSlot* RowSlot = MembersBox->AddChildToVerticalBox(RowFrame))
		{
			RowSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
		}
	}

	// What the party shares, each switched by the leader alone (the owner, 18/10); the others see it.
	OptionsBox->ClearChildren();
	const uint8 Options = bPreview ? PTPartyOption::Xp : Owner->GetPartyOptions();
	for (int32 Option = 0; Option < UE_ARRAY_COUNT(OptionKeys) && !Names.IsEmpty(); ++Option)
	{
		const bool bOn = (Options & (1 << Option)) != 0;
		UPTIndexedButton* Switch = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Switch->Setup(FirstOption + Option, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Switch->SetStyle(FlatButton());
		Switch->SetIsEnabled(bLead);
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrush(PTUIStyle::Round(bOn ? PTUIStyle::Cyan(0.12f) : FLinearColor(1.f, 1.f, 1.f, 0.03f), 12.f,
			bOn ? PTUIStyle::Cyan(0.6f) : FLinearColor(1.f, 1.f, 1.f, 0.12f), 1.f));
		Frame->SetPadding(FMargin(12.f, 8.f));
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(FText::Format(PanelText(OptionKeys[Option]), PanelText(bOn ? TEXT("Social.Group.Option.On") : TEXT("Social.Group.Option.Off"))));
		Label->SetColorAndOpacity(FSlateColor(bOn ? White : Soft));
		PTUIStyle::SetFont(Label, EPTFont::Text, 10, TEXT("SemiBold"));
		Frame->SetContent(Label);
		Switch->SetContent(Frame);
		if (UVerticalBoxSlot* OptionSlot = OptionsBox->AddChildToVerticalBox(Switch))
		{
			OptionSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));
		}
	}

	NearbyTitle->SetText((Nearby.IsEmpty() ? PanelText(TEXT("Social.Nearby.None")) : PanelText(TEXT("Social.Nearby.Title"))).ToUpper());
	NearbyBox->ClearChildren();
	const bool bPad = Owner->IsUsingGamepad();
	for (int32 Index = 0; Index < Nearby.Num(); ++Index)
	{
		const bool bOn = bPad && Index == Highlight;
		UBorder* RowFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		RowFrame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, bOn ? 0.1f : 0.03f), 14.f, bOn ? PTUIStyle::Cyan(0.6f) : FLinearColor::Transparent, bOn ? 1.f : 0.f));
		RowFrame->SetPadding(FMargin(12.f, 8.f));
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		RowFrame->SetContent(Row);
		UTextBlock* Name = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Name->SetText(FText::AsCultureInvariant(Nearby[Index]));
		Name->SetColorAndOpacity(FSlateColor(White));
		PTUIStyle::SetFont(Name, EPTFont::Text, 11, TEXT("Bold"));
		if (UHorizontalBoxSlot* NameSlot = Row->AddChildToHorizontalBox(Name))
		{
			NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			NameSlot->SetVerticalAlignment(VAlign_Center);
		}
		UPTIndexedButton* Invite = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Invite->Setup(FirstNearby + Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Invite->SetStyle(FlatButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrush(PTUIStyle::Round(PTUIStyle::Gold(), 10.f));
		Frame->SetPadding(FMargin(12.f, 7.f));
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(PanelText(TEXT("Social.Nearby.Invite")));
		Label->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0x1d, 0x15, 0x00)));
		PTUIStyle::SetFont(Label, EPTFont::Text, 9, TEXT("Bold"));
		Frame->SetContent(Label);
		Invite->SetContent(Frame);
		if (UHorizontalBoxSlot* InviteSlot = Row->AddChildToHorizontalBox(Invite))
		{
			InviteSlot->SetVerticalAlignment(VAlign_Center);
		}
		UPTIndexedButton* Befriend = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Befriend->Setup(FirstNearbyFriend + Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Befriend->SetStyle(FlatButton());
		UBorder* FriendFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		FriendFrame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.05f), 10.f, FLinearColor(1.f, 1.f, 1.f, 0.14f), 1.f));
		FriendFrame->SetPadding(FMargin(12.f, 7.f));
		UTextBlock* FriendLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		FriendLabel->SetText(PanelText(TEXT("Social.Nearby.AddFriend")));
		FriendLabel->SetColorAndOpacity(FSlateColor(Soft));
		PTUIStyle::SetFont(FriendLabel, EPTFont::Text, 9, TEXT("SemiBold"));
		FriendFrame->SetContent(FriendLabel);
		Befriend->SetContent(FriendFrame);
		if (UHorizontalBoxSlot* FriendSlot = Row->AddChildToHorizontalBox(Befriend))
		{
			FriendSlot->SetVerticalAlignment(VAlign_Center);
			FriendSlot->SetPadding(FMargin(6.f, 0.f, 0.f, 0.f));
		}
		// A trade with this player (social.md, provisional): the server asks them (Net.Action.TradeInvite).
		UPTIndexedButton* Trade = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Trade->Setup(FirstNearbyTrade + Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Trade->SetStyle(FlatButton());
		UBorder* TradeFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		TradeFrame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.05f), 10.f, PTUIStyle::Gold(0.4f), 1.f));
		TradeFrame->SetPadding(FMargin(12.f, 7.f));
		UTextBlock* TradeLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TradeLabel->SetText(PanelText(TEXT("Social.Nearby.Trade")));
		TradeLabel->SetColorAndOpacity(FSlateColor(PTUIStyle::Gold()));
		PTUIStyle::SetFont(TradeLabel, EPTFont::Text, 9, TEXT("SemiBold"));
		TradeFrame->SetContent(TradeLabel);
		Trade->SetContent(TradeFrame);
		if (UHorizontalBoxSlot* TradeSlot = Row->AddChildToHorizontalBox(Trade))
		{
			TradeSlot->SetVerticalAlignment(VAlign_Center);
			TradeSlot->SetPadding(FMargin(6.f, 0.f, 0.f, 0.f));
		}
		if (UVerticalBoxSlot* RowSlot = NearbyBox->AddChildToVerticalBox(RowFrame))
		{
			RowSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
		}
	}
}

void UPTSocialWidget::SetTab(int32 InTab)
{
	Tab = FMath::Clamp(InTab, 0, PTSocialPanel::RequestsTab);
	for (int32 Index = 0; Index < TabFrames.Num(); ++Index)
	{
		TabFrames[Index]->SetBrush(PTUIStyle::Round(Index == Tab ? PTUIStyle::Cyan(0.14f) : FLinearColor::Transparent, 12.f));
		TabFrames[Index]->SetRenderOpacity(Index == Tab ? 1.f : 0.6f);
	}
	const auto Show = [](const TArray<TObjectPtr<UWidget>>& Widgets, bool bShown)
	{
		for (UWidget* Widget : Widgets)
		{
			if (Widget)
			{
				Widget->SetVisibility(bShown ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
			}
		}
	};
	Show(PartyWidgets, Tab == 0);
	Show(NearWidgets, Tab == 1);
	Show(FriendWidgets, Tab >= 2);
	if (InviteBox)
	{
		// The name box asks for the party on the first tabs and for a friend on the last.
		InviteBox->SetHintText(PTSocialPanel::PanelText(Tab == 2 ? TEXT("Social.Friends.AddHint") : TEXT("Social.Group.InviteHint")));
		if (NameButtonText)
		{
			NameButtonText->SetText(PTSocialPanel::PanelText(Tab == 2 ? TEXT("Social.Friends.Add") : TEXT("Social.Group.Invite")));
		}
	}
	if (Tab >= 2)
	{
		AskFriends();
	}
	Refresh();
}

void UPTSocialWidget::AskFriends()
{
	UGameInstance* Instance = GetGameInstance();
	UPTOnlineSubsystem* Online = Instance ? Instance->GetSubsystem<UPTOnlineSubsystem>() : nullptr;
	if (Online)
	{
		Online->FetchFriends([WeakThis = TWeakObjectPtr<ThisClass>(this)](bool bOk, const FString& ErrorKey)
		{
			if (ThisClass* Self = WeakThis.Get())
			{
				Self->HandleFriendsDone(bOk, ErrorKey);
			}
		});
	}
	RefreshFriends();
}

void UPTSocialWidget::HandleFriendsDone(bool bOk, const FString& ErrorKey)
{
	RefreshFriends();
	if (!bOk && FriendsNote)
	{
		FriendsNote->SetText(PTSocialPanel::PanelText(ErrorKey == TEXT("Social.Friends.NoLogin") ? TEXT("Social.Friends.NoLogin") : TEXT("Social.Friends.Failed")));
	}
}

bool UPTSocialWidget::IsFriend(const FString& Name) const
{
	UGameInstance* Instance = GetGameInstance();
	const UPTOnlineSubsystem* Online = Instance ? Instance->GetSubsystem<UPTOnlineSubsystem>() : nullptr;
	return Online && Online->GetFriends().ContainsByPredicate([&Name](const FPTOnlineFriend& Friend)
	{
		return Friend.Names.ContainsByPredicate([&Name](const FString& Each) { return Each.Equals(Name, ESearchCase::IgnoreCase); });
	});
}

bool UPTSocialWidget::IsHere(const FString& Name) const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	return GameState && GameState->PlayerArray.ContainsByPredicate([&Name](const APlayerState* Player)
	{
		return Player && Player->GetPawn() && Player->GetPlayerName().Equals(Name, ESearchCase::IgnoreCase);
	});
}

int32 UPTSocialWidget::FriendRoomLeft(int32 NumFriends, int32 NumSent, int32 MaxFriends, int32 MaxPending)
{
	// MaxPending 0 = requests waiting have no limit (the owner, 19/10): only the friends list is full at MaxFriends.
	const int32 FriendsLeft = MaxFriends - NumFriends;
	return FMath::Max(0, MaxPending > 0 ? FMath::Min(FriendsLeft, MaxPending - NumSent) : FriendsLeft);
}

bool UPTSocialWidget::CanAskFriend()
{
	UGameInstance* Instance = GetGameInstance();
	const UPTOnlineSubsystem* Online = Instance ? Instance->GetSubsystem<UPTOnlineSubsystem>() : nullptr;
	if (!Online)
	{
		return false;
	}
	const UPTSocialSettings* Settings = GetDefault<UPTSocialSettings>();
	const int32 Sent = Online->GetFriendRequests().FilterByPredicate([](const FPTOnlineFriendRequest& Request) { return !Request.bIncoming; }).Num();
	if (FriendRoomLeft(Online->GetFriends().Num(), Sent, Settings->MaxFriends, Settings->MaxPendingRequests) > 0)
	{
		return true;
	}
	if (FriendsNote)
	{
		FriendsNote->SetText(FText::Format(PTSocialPanel::PanelText(TEXT("Social.Friends.Full")), FText::AsNumber(Settings->MaxFriends)));
	}
	return false;
}

void UPTSocialWidget::RefreshRequestsTab(int32 Incoming)
{
	using namespace PTSocialPanel;
	if (TabButtons.IsValidIndex(RequestsTab) && TabLabels.IsValidIndex(RequestsTab))
	{
		TabButtons[RequestsTab]->SetVisibility(Incoming > 0 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		TabLabels[RequestsTab]->SetText(FText::Format(PanelText(TEXT("Social.Tab.RequestsCount")), FText::AsNumber(Incoming)));
	}
	if (Incoming == 0 && Tab == RequestsTab)
	{
		SetTab(2);
	}
	// A request that came since the last look: a notice, even with the panel closed (the owner, 18/10).
	if (Incoming > KnownIncoming && bRequestsLooked)
	{
		if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
		{
			Owner->PushToast(EPTToastKind::Info, PanelText(TEXT("Social.Friends.NewRequest")), PanelText(TEXT("Social.Friends.NewRequestHint")));
		}
	}
	KnownIncoming = Incoming;
	bRequestsLooked = true;
}

void UPTSocialWidget::CheckRequests()
{
	UGameInstance* Instance = GetGameInstance();
	UPTOnlineSubsystem* Online = Instance ? Instance->GetSubsystem<UPTOnlineSubsystem>() : nullptr;
	if (!Online || !Online->IsLoggedIn())
	{
		return;
	}
	Online->FetchFriends([WeakThis = TWeakObjectPtr<ThisClass>(this)](bool bOk, const FString&)
	{
		if (ThisClass* Self = WeakThis.Get(); Self && bOk)
		{
			Self->RefreshFriends();
		}
	});
}

void UPTSocialWidget::RefreshFriends()
{
	using namespace PTSocialPanel;
	if (!FriendsBox || !FriendsNote)
	{
		return;
	}
	UGameInstance* Instance = GetGameInstance();
	const UPTOnlineSubsystem* Online = Instance ? Instance->GetSubsystem<UPTOnlineSubsystem>() : nullptr;
	FriendsBox->ClearChildren();
	if (!Online || !Online->IsLoggedIn())
	{
		FriendsNote->SetText(PanelText(TEXT("Social.Friends.NoLogin")));
		return;
	}
	const TArray<FPTOnlineFriend>& Friends = Online->GetFriends();
	const TArray<FPTOnlineFriendRequest>& Requests = Online->GetFriendRequests();
	FriendsNote->SetText(Friends.IsEmpty() && Requests.IsEmpty() ? PanelText(TEXT("Social.Friends.None")) : PanelText(TEXT("Social.Friends.Note")));
	// The requests tab shows only who asked; the friends tab shows the friends and what this account sent.
	const int32 Incoming = Requests.FilterByPredicate([](const FPTOnlineFriendRequest& Request) { return Request.bIncoming; }).Num();
	RefreshRequestsTab(Incoming);
	const bool bRequestsPage = Tab == RequestsTab;
	const auto AddRow = [this](const FText& Name, const FText& Sub, const FLinearColor& Dot, const TArray<TPair<int32, const TCHAR*>>& Buttons)
	{
		UBorder* RowFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		RowFrame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.03f), 14.f));
		RowFrame->SetPadding(FMargin(12.f, 8.f));
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		RowFrame->SetContent(Row);
		UBorder* Mark = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Mark->SetBrush(PTUIStyle::Round(Dot, 5.f));
		USizeBox* MarkSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		MarkSize->SetWidthOverride(10.f);
		MarkSize->SetHeightOverride(10.f);
		MarkSize->AddChild(Mark);
		if (UHorizontalBoxSlot* MarkSlot = Row->AddChildToHorizontalBox(MarkSize))
		{
			MarkSlot->SetVerticalAlignment(VAlign_Center);
			MarkSlot->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
		}
		UVerticalBox* Words = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UTextBlock* NameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		NameText->SetText(Name);
		NameText->SetColorAndOpacity(FSlateColor(PTSocialPanel::White));
		PTUIStyle::SetFont(NameText, EPTFont::Text, 11, TEXT("Bold"));
		Words->AddChildToVerticalBox(NameText);
		UTextBlock* SubText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		SubText->SetText(Sub);
		SubText->SetColorAndOpacity(FSlateColor(PTUIStyle::Label()));
		PTUIStyle::SetFont(SubText, EPTFont::Text, 9, TEXT("Regular"));
		Words->AddChildToVerticalBox(SubText);
		if (UHorizontalBoxSlot* WordsSlot = Row->AddChildToHorizontalBox(Words))
		{
			WordsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			WordsSlot->SetVerticalAlignment(VAlign_Center);
		}
		const auto AddButton = [this, Row](int32 Code, const TCHAR* Key, bool bMain)
		{
			UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
			Button->Setup(Code, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
			Button->SetStyle(PTSocialPanel::FlatButton());
			UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			Frame->SetBrush(bMain ? PTUIStyle::Round(PTUIStyle::HealthGreen(), 10.f) : PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.05f), 10.f, FLinearColor(1.f, 1.f, 1.f, 0.14f), 1.f));
			Frame->SetPadding(FMargin(10.f, 7.f));
			UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Label->SetText(PTSocialPanel::PanelText(Key));
			Label->SetColorAndOpacity(FSlateColor(bMain ? PTUIStyle::Hex(0x08, 0x30, 0x1a) : PTSocialPanel::Soft));
			PTUIStyle::SetFont(Label, EPTFont::Text, 9, TEXT("SemiBold"));
			Frame->SetContent(Label);
			Button->SetContent(Frame);
			if (UHorizontalBoxSlot* ButtonSlot = Row->AddChildToHorizontalBox(Button))
			{
				ButtonSlot->SetVerticalAlignment(VAlign_Center);
				ButtonSlot->SetPadding(FMargin(6.f, 0.f, 0.f, 0.f));
			}
		};
		for (int32 ButtonIndex = 0; ButtonIndex < Buttons.Num(); ++ButtonIndex)
		{
			AddButton(Buttons[ButtonIndex].Key, Buttons[ButtonIndex].Value, ButtonIndex == 0);
		}
		if (UVerticalBoxSlot* RowSlot = FriendsBox->AddChildToVerticalBox(RowFrame))
		{
			RowSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
		}
	};
	const auto NameOf = [](const TArray<FString>& InNames)
	{
		return InNames.Num() > 0 ? FText::AsCultureInvariant(FString::Join(InNames, TEXT(", "))) : PTSocialPanel::PanelText(TEXT("Social.Friends.NoCharacter"));
	};
	// Who asked first (an answer is wanted), then what this account sent, then the friends.
	for (int32 Index = 0; Index < Requests.Num(); ++Index)
	{
		if (Requests[Index].bIncoming && bRequestsPage)
		{
			AddRow(NameOf(Requests[Index].Names), PanelText(TEXT("Social.Friends.Asked")), PTUIStyle::Gold(),
				{ { FirstRequestAccept + Index, TEXT("Social.Friends.Accept") }, { FirstRequestDecline + Index, TEXT("Invite.Decline") } });
		}
	}
	for (int32 Index = 0; Index < Requests.Num() && !bRequestsPage; ++Index)
	{
		if (!Requests[Index].bIncoming)
		{
			AddRow(NameOf(Requests[Index].Names), PanelText(TEXT("Social.Friends.Sent")), PTUIStyle::Label(), {});
		}
	}
	for (int32 Index = 0; Index < Friends.Num() && !bRequestsPage; ++Index)
	{
		// An online friend: invite to the group, a private line, and a trade when it is here (the server checks the reach).
		TArray<TPair<int32, const TCHAR*>> Buttons;
		if (Friends[Index].bOnline && !Friends[Index].Names.IsEmpty())
		{
			Buttons.Add({ FirstFriendInvite + Index, TEXT("Social.Friends.Invite") });
			Buttons.Add({ FirstFriendMessage + Index, TEXT("Social.Friends.Message") });
			if (IsHere(Friends[Index].Names[0]))
			{
				Buttons.Add({ FirstFriendTrade + Index, TEXT("Social.Nearby.Trade") });
			}
		}
		Buttons.Add({ FirstFriendRemove + Index, TEXT("Social.Group.Remove") });
		AddRow(NameOf(Friends[Index].Names), PanelText(Friends[Index].bOnline ? TEXT("Social.Friends.Online") : TEXT("Social.Friends.Offline")),
			Friends[Index].bOnline ? PTUIStyle::HealthGreen() : PTUIStyle::Label(), Buttons);
	}
}

void UPTSocialWidget::Toggle()
{
	const bool bOpen = GetVisibility() == ESlateVisibility::Collapsed;
	SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return;
	}
	if (bOpen)
	{
		Owner->NotifyPanelOpened(this, TEXT("Side"));
		Highlight = 0;
		Refresh();
		// The gamepad: the right stick walks "near you", Interact invites the line it is on.
		FPTUiListHandler Handler;
		Handler.Move = [this](int32 Delta)
		{
			Highlight = MoveHighlight(Highlight, Delta, Nearby.Num());
			Refresh();
		};
		Handler.Side = [](int32) {};
		Handler.Page = [this](int32) { if (APTPlayerController* PC = Cast<APTPlayerController>(GetOwningPlayer())) { PC->ShowCommunityScreen(TEXT("Mail")); } };
		Handler.Activate = [this]()
		{
			if (Nearby.IsValidIndex(Highlight))
			{
				HandleClicked(PTSocialPanel::FirstNearby + Highlight);
			}
		};
		Owner->PushUiList(this, MoveTemp(Handler));
		World->GetTimerManager().SetTimer(RefreshTimer, this, &ThisClass::Refresh, PTSocialPanel::NearbyInterval, true);
	}
	else
	{
		Owner->NotifyPanelClosed(this);
		Owner->PopUiList(this);
		World->GetTimerManager().ClearTimer(RefreshTimer);
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().SetAllUserFocusToGameViewport();
		}
	}
}

void UPTSocialWidget::HandlePanelShouldClose(const UObject* Panel)
{
	if (Panel == this && GetVisibility() != ESlateVisibility::Collapsed)
	{
		Toggle();
	}
}

void UPTSocialWidget::SendInvite()
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const FString Name = InviteBox ? InviteBox->GetText().ToString().TrimStartAndEnd() : FString();
	if (Owner && !Name.IsEmpty() && Tab >= 2)
	{
		if (!CanAskFriend())
		{
			return;
		}
		UGameInstance* Instance = GetGameInstance();
		if (UPTOnlineSubsystem* Online = Instance ? Instance->GetSubsystem<UPTOnlineSubsystem>() : nullptr)
		{
			Online->RequestFriend(Name, [WeakThis = TWeakObjectPtr<ThisClass>(this)](bool bOk, const FString& ErrorKey)
			{
				if (ThisClass* Self = WeakThis.Get())
				{
					bOk ? Self->AskFriends() : Self->HandleFriendsDone(false, ErrorKey);
				}
			});
		}
		InviteBox->SetText(FText::GetEmpty());
		return;
	}
	if (Owner && !Name.IsEmpty())
	{
		// The answer (sent, nobody by that name, full) comes back as a line of the chat box.
		Owner->RequestPartyInvite(Name);
		InviteBox->SetText(FText::GetEmpty());
	}
}

void UPTSocialWidget::HandleClicked(int32 Index)
{
	using namespace PTSocialPanel;
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner)
	{
		return;
	}
	if (Index >= 2000 && Index < 2004)
	{
		const FName Screens[] = { TEXT("Mail"), TEXT("Ranking"), TEXT("Finder"), TEXT("Guild") };
		Owner->ShowCommunityScreen(Screens[Index - 2000]);
		return;
	}
	UGameInstance* Instance = GetGameInstance();
	UPTOnlineSubsystem* Online = Instance ? Instance->GetSubsystem<UPTOnlineSubsystem>() : nullptr;
	const auto Again = [WeakThis = TWeakObjectPtr<ThisClass>(this)](bool bOk, const FString& ErrorKey)
	{
		if (ThisClass* Self = WeakThis.Get())
		{
			bOk ? Self->AskFriends() : Self->HandleFriendsDone(false, ErrorKey);
		}
	};
	const TArray<FPTOnlineFriend> NoFriends;
	const TArray<FPTOnlineFriend>& Friends = Online ? Online->GetFriends() : NoFriends;
	const auto FriendName = [&Friends](int32 FriendIndex) { return Friends.IsValidIndex(FriendIndex) && !Friends[FriendIndex].Names.IsEmpty() ? Friends[FriendIndex].Names[0] : FString(); };
	if (Index >= FirstOption && Index < FirstOption + static_cast<int32>(UE_ARRAY_COUNT(OptionKeys)))
	{
		Owner->ServerPartyOptions(Owner->GetPartyOptions() ^ static_cast<uint8>(1 << (Index - FirstOption)));
		return;
	}
	if (Index >= FirstMemberFriend)
	{
		if (Online && Names.IsValidIndex(Index - FirstMemberFriend) && CanAskFriend())
		{
			Online->RequestFriend(Names[Index - FirstMemberFriend], Again);
		}
	}
	else if (Index >= FirstFriendTrade)
	{
		if (const FString Name = FriendName(Index - FirstFriendTrade); !Name.IsEmpty())
		{
			Owner->RequestTradeInvite(Name);
		}
	}
	else if (Index >= FirstFriendMessage)
	{
		if (const FString Name = FriendName(Index - FirstFriendMessage); !Name.IsEmpty())
		{
			Owner->OpenPrivateMessage(Name);
		}
	}
	else if (Index >= FirstFriendInvite)
	{
		if (const FString Name = FriendName(Index - FirstFriendInvite); !Name.IsEmpty())
		{
			Owner->RequestPartyInvite(Name); // the answer comes back as a line of the chat box
		}
	}
	else if (Index >= FirstNearbyTrade && Nearby.IsValidIndex(Index - FirstNearbyTrade))
	{
		Owner->RequestTradeInvite(Nearby[Index - FirstNearbyTrade]);
	}
	else if (Index >= FirstTab && Index < FirstTab + UE_ARRAY_COUNT(TabKeys))
	{
		SetTab(Index - FirstTab);
	}
	else if (Online && Online->GetFriendRequests().IsValidIndex(Index - FirstRequestAccept))
	{
		// A request still arrives with a full list, but it is only accepted after removing a friend (the owner, 19/10).
		if (FriendRoomLeft(Online->GetFriends().Num(), 0, GetDefault<UPTSocialSettings>()->MaxFriends, 0) <= 0)
		{
			if (FriendsNote)
			{
				FriendsNote->SetText(FText::Format(PTSocialPanel::PanelText(TEXT("Social.Friends.Full")), FText::AsNumber(GetDefault<UPTSocialSettings>()->MaxFriends)));
			}
			return;
		}
		Online->AnswerFriend(Online->GetFriendRequests()[Index - FirstRequestAccept].RequestId, true, Again);
	}
	else if (Online && Online->GetFriendRequests().IsValidIndex(Index - FirstRequestDecline))
	{
		Online->AnswerFriend(Online->GetFriendRequests()[Index - FirstRequestDecline].RequestId, false, Again);
	}
	else if (Online && Online->GetFriends().IsValidIndex(Index - FirstFriendRemove))
	{
		Online->RemoveFriend(Online->GetFriends()[Index - FirstFriendRemove].AccountId, Again);
	}
	else if (Online && Nearby.IsValidIndex(Index - FirstNearbyFriend) && CanAskFriend())
	{
		Online->RequestFriend(Nearby[Index - FirstNearbyFriend], Again);
		SetTab(2);
	}
	else if (Index == CloseButton)
	{
		Toggle();
	}
	else if (Index == InviteButton)
	{
		SendInvite();
	}
	else if (Index == LeaveButtonIndex)
	{
		Owner->RequestPartyLeave();
	}
	else if (Names.IsValidIndex(Index - FirstLead))
	{
		Owner->RequestPartyLead(Names[Index - FirstLead]);
	}
	else if (Nearby.IsValidIndex(Index - FirstNearby))
	{
		// The answer (sent, already in a party, busy) comes back as a line of the chat box.
		Owner->RequestPartyInvite(Nearby[Index - FirstNearby]);
	}
	else if (Names.IsValidIndex(Index - FirstRemove))
	{
		Owner->RequestPartyKick(Names[Index - FirstRemove]);
	}
}

void UPTSocialWidget::HandleCommitted(const FText& Text, ETextCommit::Type Method)
{
	if (Method == ETextCommit::OnEnter)
	{
		SendInvite();
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().SetAllUserFocusToGameViewport();
		}
	}
}
