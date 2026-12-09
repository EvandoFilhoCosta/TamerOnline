// Copyright TamerOnline. All Rights Reserved.
#include "Social/PTCommunityWidget.h"
#include "PTOnlineSubsystem.h"
#include "Common/PTIndexedButton.h"
#include "Common/PTOnScreenKeyboard.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTItemCatalog.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/MultiLineEditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

namespace PTCommunity
{
	FText T(const TCHAR* Key) { return FText::FromStringTable(PTUIStringTables::UI, Key); }
	FText User(const FString& Value) { return FText::AsCultureInvariant(Value); }
	const FLinearColor CommunityWhite = PTUIStyle::Hex(241, 243, 248);
	FText Item(const UObject* Context, int32 Id)
	{
		const UPTItemSubsystem* Items = UPTItemSubsystem::Get(Context);
		const FPTItemDefinition* Def = Items ? Items->FindItem(Id) : nullptr;
		return Def ? Def->GetDisplayName() : FText::AsNumber(Id);
	}
}
using namespace PTCommunity;

bool UPTCommunityWidget::IsServiceOffline() const
{
	const UPTOnlineSubsystem* Online = UPTOnlineSubsystem::Get(this);
	return !Online || !Online->IsConfigured() || !Online->IsLoggedIn() || Online->GetPlayingCharacterId().IsEmpty();
}

void UPTCommunityWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree || WidgetTree->RootWidget) { return; }
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>();
	WidgetTree->RootWidget = Root;
	UBorder* Shade = WidgetTree->ConstructWidget<UBorder>();
	Shade->SetBrushColor(PTUIStyle::Hex(11, 15, 26));
	UOverlaySlot* ShadePlacement = Root->AddChildToOverlay(Shade);
	ShadePlacement->SetHorizontalAlignment(HAlign_Fill); ShadePlacement->SetVerticalAlignment(VAlign_Fill);
	UScaleBox* Scale = WidgetTree->ConstructWidget<UScaleBox>();
	Scale->SetStretch(EStretch::ScaleToFit);
	UOverlaySlot* ScalePlacement = Root->AddChildToOverlay(Scale);
	ScalePlacement->SetHorizontalAlignment(HAlign_Fill); ScalePlacement->SetVerticalAlignment(VAlign_Fill);
	USizeBox* Stage = WidgetTree->ConstructWidget<USizeBox>();
	Stage->SetWidthOverride(1600); Stage->SetHeightOverride(900);
	Scale->SetContent(Stage);
	UBorder* WindowPadding = WidgetTree->ConstructWidget<UBorder>();
	WindowPadding->SetBrushColor(PTUIStyle::Hex(11, 15, 26)); WindowPadding->SetPadding(FMargin(60, 40));
	Stage->SetContent(WindowPadding);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(); WindowPadding->SetContent(Column);
	Header = WidgetTree->ConstructWidget<UHorizontalBox>(); Column->AddChildToVerticalBox(Header);
	Title = WidgetTree->ConstructWidget<UTextBlock>();
	PTUIStyle::SetFont(Title, EPTFont::Display, 40, TEXT("Bold"));
	Title->SetColorAndOpacity(CommunityWhite);
	Header->AddChildToHorizontalBox(Title)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	Header->AddChildToHorizontalBox(PTUIStyle::MakeCloseButton(WidgetTree, -1, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::Click)));
	Status = WidgetTree->ConstructWidget<UTextBlock>();
	PTUIStyle::SetFont(Status, EPTFont::Text, 12); Status->SetColorAndOpacity(PTUIStyle::Gold()); Status->SetAutoWrapText(true);
	Column->AddChildToVerticalBox(Status)->SetPadding(FMargin(0, 12, 0, 16));
	Scroller = WidgetTree->ConstructWidget<UScrollBox>();
	Column->AddChildToVerticalBox(Scroller)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	Page = WidgetTree->ConstructWidget<UVerticalBox>(); Scroller->AddChild(Page);
	Keyboard = CreateWidget<UPTOnScreenKeyboard>(GetOwningPlayer());
	Column->AddChildToVerticalBox(Keyboard);
	Keyboard->SetVisibility(ESlateVisibility::Collapsed);
	Keyboard->OnKey = [this](TCHAR Key)
	{
		FString& Value = Fields.FindOrAdd(Editing);
		if (Key == 0) { Value = Value.LeftChop(1); }
		else if (Value.Len() < EditingMax) { Value.AppendChar(Key); }
		Status->SetText(User(Value));
	};
}

void UPTCommunityWidget::NativeConstruct()
{
	Super::NativeConstruct(); SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* PC = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		ScreenHandle = PC->OnCommunityScreen.AddUObject(this, &ThisClass::Show);
		CloseHandle = PC->OnPanelShouldClose.AddUObject(this, &ThisClass::PanelClose);
		ExchangeHandle = PC->OnExchange.AddUObject(this, &ThisClass::Exchange);
	}
}
void UPTCommunityWidget::NativeDestruct()
{
	Close();
	if (APTPlayerController* PC = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		PC->OnCommunityScreen.Remove(ScreenHandle); PC->OnPanelShouldClose.Remove(CloseHandle); PC->OnExchange.Remove(ExchangeHandle);
	}
	Super::NativeDestruct();
}
void UPTCommunityWidget::Show(FName Name)
{
	if (Name.IsNone()) { Close(); return; }
	// The pad's cursor starts on this screen's own button of the navigation row (the first four buttons).
	const int32 NavIndex = TArray<FName>({ TEXT("Mail"), TEXT("Ranking"), TEXT("Finder"), TEXT("Guild") }).IndexOfByKey(Name);
	if (NavIndex == INDEX_NONE) { return; }
	Close(); Screen = Name; Tab = 0; Highlight = NavIndex; Message = FText::GetEmpty();
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (APTPlayerController* PC = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		PC->NotifyPanelOpened(this, TEXT("Full")); PC->SetFullScreenUi(this, true);
		FPTUiListHandler Handler;
		Handler.Move = [this](int32 Delta) { Move(Delta); };
		Handler.Side = [this](int32 Delta) { if (!Editing.IsEmpty()) { Keyboard->Side(Delta); } else { Move(Delta); } };
		Handler.Activate = [this]() { if (!Editing.IsEmpty()) { Keyboard->Press(); } else { Click(Highlight); } };
		Handler.Page = [this](int32 Delta)
		{
			if (!Editing.IsEmpty()) { Editing.Empty(); Keyboard->SetVisibility(ESlateVisibility::Collapsed); Refresh(); }
			else { Tab = (Tab + Delta + (Screen == TEXT("Mail") ? 2 : 5)) % (Screen == TEXT("Mail") ? 2 : 5); Refresh(); }
		};
		PC->PushUiList(this, MoveTemp(Handler));
	}
	Refresh(); Ask();
}
void UPTCommunityWidget::Close()
{
	++Generation; bBusy = false; Confirmation = nullptr; Editing.Empty();
	if (Keyboard) { Keyboard->SetVisibility(ESlateVisibility::Collapsed); }
	if (!Screen.IsNone())
	{
		if (APTPlayerController* PC = Cast<APTPlayerController>(GetOwningPlayer()))
		{ PC->PopUiList(this); PC->SetFullScreenUi(this, false); PC->NotifyPanelClosed(this); }
	}
	Screen = NAME_None; SetVisibility(ESlateVisibility::Collapsed);
}
void UPTCommunityWidget::PanelClose(const UObject* Panel) { if (Panel == this) { Close(); } }
void UPTCommunityWidget::Move(int32 Delta)
{
	if (!Editing.IsEmpty())
	{
		if (!Keyboard->Move(Delta)) { Editing.Empty(); Keyboard->SetVisibility(ESlateVisibility::Collapsed); Refresh(); }
		return;
	}
	Highlight = FMath::Clamp(Highlight + FMath::Sign(Delta), 0, FMath::Max(0, Buttons.Num() - 1)); Paint();
	if (Buttons.IsValidIndex(Highlight)) { Scroller->ScrollWidgetIntoView(Buttons[Highlight], true); }
}
void UPTCommunityWidget::Paint()
{
	for (int32 I = 0; I < Labels.Num(); ++I)
	{
		Labels[I]->SetColorAndOpacity(I == Highlight ? PTUIStyle::Gold() : CommunityWhite);
	}
}
void UPTCommunityWidget::Click(int32 Index)
{
	if (Index == -1) { Close(); return; }
	if (!bBusy && Actions.IsValidIndex(Index) && Buttons[Index]->GetIsEnabled())
	{
		Highlight = Index;
		for (const auto& Entry : Edits) { Fields.Add(Entry.Key, Entry.Value->GetText().ToString()); }
		if (BodyEdit) { Fields.Add(TEXT("Body"), BodyEdit->GetText().ToString()); }
		// A callback may rebuild Actions: copy it before invoking.
		TFunction<void()> Run = Actions[Index]; Run();
	}
}
UTextBlock* UPTCommunityWidget::Text(UVerticalBox* Box, const FText& Value, int32 Size, bool bGold)
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(); Block->SetText(Value); Block->SetAutoWrapText(true);
	PTUIStyle::SetFont(Block, Size > 20 ? EPTFont::Display : EPTFont::Text, Size);
	Block->SetColorAndOpacity(bGold ? PTUIStyle::Gold() : CommunityWhite);
	Box->AddChildToVerticalBox(Block)->SetPadding(FMargin(10, 8)); return Block;
}
void UPTCommunityWidget::Action(UVerticalBox* Box, const FText& Label, TFunction<void()> Run, bool bEnabled)
{
	UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>();
	FSlateBrush None; None.DrawAs = ESlateBrushDrawType::NoDrawType;
	FButtonStyle ButtonStyle; ButtonStyle.SetNormal(None); ButtonStyle.SetHovered(None); ButtonStyle.SetPressed(None);
	Button->SetStyle(ButtonStyle);
	Button->Setup(Actions.Num(), FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::Click));
	UBorder* Frame = WidgetTree->ConstructWidget<UBorder>();
	Frame->SetBrush(PTUIStyle::Round(PTUIStyle::Cyan(0.07f), 12, PTUIStyle::Cyan(0.22f), 1)); Frame->SetPadding(FMargin(12, 8));
	UTextBlock* LabelBlock = WidgetTree->ConstructWidget<UTextBlock>(); LabelBlock->SetText(Label); LabelBlock->SetAutoWrapText(true);
	PTUIStyle::SetFont(LabelBlock, EPTFont::Text, 12, TEXT("SemiBold")); Frame->SetContent(LabelBlock); Button->SetContent(Frame);
	if (UButtonSlot* ContentPlacement = Cast<UButtonSlot>(Button->GetContentSlot())) { ContentPlacement->SetHorizontalAlignment(HAlign_Fill); ContentPlacement->SetPadding(FMargin(0)); }
	Button->SetIsEnabled(bEnabled && !bBusy); Box->AddChildToVerticalBox(Button)->SetPadding(FMargin(0, 4));
	Actions.Add(MoveTemp(Run)); Buttons.Add(Button); Labels.Add(LabelBlock);
}
void UPTCommunityWidget::Field(UVerticalBox* Box, const TCHAR* Key, const TCHAR* Hint, int32 MaxLength)
{
	if (FString(Key) == TEXT("Body"))
	{
		BodyEdit = WidgetTree->ConstructWidget<UMultiLineEditableTextBox>();
		BodyEdit->SetText(User(Fields.FindRef(Key))); BodyEdit->SetHintText(T(Hint)); BodyEdit->SetIsReadOnly(bBusy);
		BodyEdit->WidgetStyle.SetFont(PTUIStyle::Font(EPTFont::Text, 12));
		BodyEdit->WidgetStyle.SetForegroundColor(CommunityWhite);
		BodyEdit->WidgetStyle.SetFocusedForegroundColor(CommunityWhite);
		const FSlateBrush BodyBrush = PTUIStyle::Round(PTUIStyle::Hex(16, 24, 42), 12, PTUIStyle::Cyan(0.3f), 1);
		BodyEdit->WidgetStyle.SetBackgroundImageNormal(BodyBrush); BodyEdit->WidgetStyle.SetBackgroundImageHovered(BodyBrush); BodyEdit->WidgetStyle.SetBackgroundImageFocused(BodyBrush);
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(); Size->SetHeightOverride(150); Size->SetContent(BodyEdit); Box->AddChildToVerticalBox(Size);
		Action(Box, T(Hint), [this, MaxLength]() { Editing = TEXT("Body"); EditingMax = MaxLength; Keyboard->SetVisibility(ESlateVisibility::Visible); Keyboard->Enter(true); Keyboard->SetLit(true); });
		return;
	}
	UEditableTextBox* Edit = WidgetTree->ConstructWidget<UEditableTextBox>();
	Edit->SetHintText(T(Hint)); Edit->SetText(User(Fields.FindRef(Key)));
	FEditableTextBoxStyle Style = Edit->WidgetStyle;
	Style.SetFont(PTUIStyle::Font(EPTFont::Text, 12));
	Style.SetForegroundColor(CommunityWhite);
	Style.SetFocusedForegroundColor(CommunityWhite);
	Style.SetBackgroundImageNormal(PTUIStyle::Round(PTUIStyle::Hex(16, 24, 42), 12, PTUIStyle::Cyan(0.3f), 1));
	Style.SetBackgroundImageHovered(PTUIStyle::Round(PTUIStyle::Hex(20, 30, 50), 12, PTUIStyle::Cyan(0.5f), 1));
	Style.SetBackgroundImageFocused(PTUIStyle::Round(PTUIStyle::Hex(20, 30, 50), 12, PTUIStyle::Cyan(), 1));
	Style.SetPadding(FMargin(12, 10)); Edit->WidgetStyle = Style;
	Box->AddChildToVerticalBox(Edit)->SetPadding(FMargin(0, 4));
	// Read native edits when any action runs, using a named field and a weak widget reference.
	const FString FieldKey(Key);
	Action(Box, T(Hint), [this, FieldKey, MaxLength]()
	{
		Editing = FieldKey; EditingMax = MaxLength; Keyboard->SetVisibility(ESlateVisibility::Visible); Keyboard->Enter(true); Keyboard->SetLit(true);
		Status->SetText(T(TEXT("Community.Keyboard")));
	});
	Edit->SetToolTipText(T(Hint));
	// OnTextChanged is a dynamic delegate; keep the boxes by key and collect them before actions.
	
	Edit->SetIsReadOnly(bBusy);
	Edits.Add(FieldKey, Edit);
}
FPTOnlineDone UPTCommunityWidget::Done(bool bReload)
{
	const int32 RequestGeneration = Generation;
	return [Weak = TWeakObjectPtr<ThisClass>(this), RequestGeneration, bReload](bool bOk, const FString& Error)
	{
		if (ThisClass* Self = Weak.Get(); Self && Self->Generation == RequestGeneration && !Self->Screen.IsNone())
		{
			Self->bBusy = false;
			Self->Message = bOk ? T(TEXT("Community.Updated")) : T(*(Error.IsEmpty() ? FString(TEXT("Login.Error.Unknown")) : Error));
			if (bOk && bReload) { Self->Ask(); } else { Self->Refresh(); }
		}
	};
}
void UPTCommunityWidget::Ask()
{
	if (IsServiceOffline()) { Message = T(TEXT("Exchange.Offline")); Refresh(); return; }
	bBusy = true; Refresh();
	UPTOnlineSubsystem* Online = UPTOnlineSubsystem::Get(this);
	if (Screen == TEXT("Mail")) { Online->FetchMail(Done(false)); }
	else if (Screen == TEXT("Ranking")) { Online->FetchRanking(100, Done(false)); }
	else { Online->FetchGuild(Done(false)); }
}
void UPTCommunityWidget::Exchange(EPTExchangeNotice Notice)
{
	if (Screen.IsNone()) { return; }
	bBusy = false;
	static const TCHAR* Keys[] = { TEXT("Community.Updated"), TEXT("Exchange.Offline"), TEXT("Exchange.MailSent"), TEXT("Exchange.MailTaken"), TEXT("Exchange.Donated"), TEXT("Exchange.NotEnoughMoney"), TEXT("Exchange.NotEnoughItems"), TEXT("Exchange.BadLetter"), TEXT("Exchange.PlayerNotFound"), TEXT("Exchange.InboxFull"), TEXT("Exchange.MailNotFound"), TEXT("Exchange.NotInGuild"), TEXT("Exchange.DonationLimit") };
	const int32 I = static_cast<int32>(Notice); Message = T(Keys[FMath::Clamp(I, 0, UE_ARRAY_COUNT(Keys) - 1)]);
	if (Notice == EPTExchangeNotice::MailSent) { Fields.Remove(TEXT("Subject")); Fields.Remove(TEXT("Body")); Attachments.Empty(); }
	if (Notice == EPTExchangeNotice::MailTaken || Notice == EPTExchangeNotice::Donated) { Ask(); } else { Refresh(); }
}
void UPTCommunityWidget::Confirm(const FText& Label, TFunction<void()> Run)
{
	ConfirmationText = Label; Confirmation = MoveTemp(Run); Refresh();
}
void UPTCommunityWidget::Refresh()
{
	if (!Page || Screen.IsNone()) { return; }
	Page->ClearChildren(); BodyEdit = nullptr; Edits.Empty(); Actions.Empty(); Buttons.Empty(); Labels.Empty();
	Title->SetText(T(*(FString(TEXT("Community.")) + Screen.ToString())).ToUpper());
	Status->SetText(bBusy ? T(TEXT("Community.Loading")) : Message);
	UHorizontalBox* ScreenNavigation = WidgetTree->ConstructWidget<UHorizontalBox>(); Page->AddChildToVerticalBox(ScreenNavigation);
	for (const FName Name : { FName(TEXT("Mail")), FName(TEXT("Ranking")), FName(TEXT("Finder")), FName(TEXT("Guild")) })
	{
		UVerticalBox* Cell = WidgetTree->ConstructWidget<UVerticalBox>(); ScreenNavigation->AddChildToHorizontalBox(Cell)->SetPadding(FMargin(0, 0, 12, 12));
		Action(Cell, T(*(FString(TEXT("Community.")) + Name.ToString())), [this, Name]() { Show(Name); });
	}
	Action(Page, T(TEXT("Community.Refresh")), [this]() { Ask(); });
	if (Confirmation)
	{
		Text(Page, ConfirmationText, 22, true);
		Action(Page, T(TEXT("Community.Confirm")), [this]() { TFunction<void()> Run = MoveTemp(Confirmation); Run(); });
		Action(Page, T(TEXT("Community.Cancel")), [this]() { Confirmation = nullptr; Refresh(); }); Paint(); return;
	}
	UHorizontalBox* Columns = WidgetTree->ConstructWidget<UHorizontalBox>(); Page->AddChildToVerticalBox(Columns);
	UVerticalBox* List = WidgetTree->ConstructWidget<UVerticalBox>();
	UVerticalBox* Detail = WidgetTree->ConstructWidget<UVerticalBox>();
	FSlateChildSize LeftSize(ESlateSizeRule::Fill); LeftSize.Value = Screen == TEXT("Finder") ? 0.62f : Screen == TEXT("Guild") ? 0.18f : Screen == TEXT("Mail") ? 0.32f : 0.36f;
	Columns->AddChildToHorizontalBox(List)->SetSize(LeftSize);
	UBorder* Card = WidgetTree->ConstructWidget<UBorder>(); Card->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(9, 14, 30), 24, PTUIStyle::Cyan(0.3f), 1)); Card->SetPadding(FMargin(24)); USizeBox* DetailSize = WidgetTree->ConstructWidget<USizeBox>(); DetailSize->SetMinDesiredHeight(480); DetailSize->SetContent(Detail); Card->SetContent(DetailSize);
	UHorizontalBoxSlot* CardSlot = Columns->AddChildToHorizontalBox(Card); FSlateChildSize RightSize(ESlateSizeRule::Fill); RightSize.Value = 1.f - LeftSize.Value; CardSlot->SetSize(RightSize); CardSlot->SetPadding(FMargin(30, 0, 0, 0));
	if (Screen == TEXT("Mail")) { Mail(List, Detail); }
	else if (Screen == TEXT("Ranking")) { Ranking(List, Detail); }
	else if (Screen == TEXT("Finder")) { Finder(List, Detail); }
	else { Guild(List, Detail); }
	Highlight = FMath::Clamp(Highlight, 0, FMath::Max(0, Buttons.Num() - 1)); Paint();
}

void UPTCommunityWidget::Mail(UVerticalBox* List, UVerticalBox* Detail)
{
	Action(List, T(TEXT("Community.Inbox")), [this]() { Tab = 0; Refresh(); });
	Action(List, T(TEXT("Community.Write")), [this]() { Tab = 1; Refresh(); });
	UPTOnlineSubsystem* Online = UPTOnlineSubsystem::Get(this);
	if (Tab == 0)
	{
		if (!Online || IsServiceOffline()) { Text(Detail, T(TEXT("Exchange.Offline"))); return; }
		if (Online->GetMail().IsEmpty()) { Text(List, T(TEXT("Community.Empty"))); }
		for (const FPTOnlineMail& Letter : Online->GetMail())
		{
			const FString Id = Letter.MailId;
			Action(List, FText::Format(T(TEXT("Community.Letter")), T(Letter.bRead ? TEXT("Community.Read") : TEXT("Community.Unread")), User(Letter.FromName), User(Letter.Subject)), [this, Id]()
			{
				SelectedMail = Id; bBusy = true;
				UPTOnlineSubsystem::Get(this)->MarkMailRead(Id, Done()); Refresh();
			});
			if (SelectedMail == Id)
			{
				Text(Detail, User(Letter.Subject), 30); Text(Detail, User(Letter.FromName)); Text(Detail, User(Letter.Body));
				Text(Detail, FText::Format(T(TEXT("Community.Money")), FText::AsNumber(Letter.Money)), 22, true);
				for (const auto& ItemLine : Letter.Items) { Text(Detail, FText::Format(T(TEXT("Community.ItemCount")), Item(this, ItemLine.Key), FText::AsNumber(ItemLine.Value))); }
				Action(Detail, T(Letter.bTaken ? TEXT("Community.Taken") : TEXT("Community.Take")), [this, Id]()
				{
					FGuid Guid;
					if (FGuid::Parse(Id, Guid)) { bBusy = true; CastChecked<APTPlayerController>(GetOwningPlayer())->ServerMailTake(Guid); Refresh(); }
				}, !Letter.bTaken);
			}
		}
		if (SelectedMail.IsEmpty()) { Text(Detail, T(TEXT("Community.SelectLetter")), 24); }
		return;
	}
	Field(Detail, TEXT("To"), TEXT("Community.Recipient"), PTOnline::MaxNameLength);
	Field(Detail, TEXT("Subject"), TEXT("Community.Subject"), 40);
	Field(Detail, TEXT("Body"), TEXT("Community.Body"), 500);
	Field(Detail, TEXT("Money"), TEXT("Community.MoneyHint"), 18);
	for (const int64 Delta : { -1000LL, -100LL, -1LL, 1LL, 100LL, 1000LL })
	{
		Action(Detail, FText::Format(T(TEXT("Community.MoneyStep")), FText::AsNumber(Delta)), [this, Delta]()
		{
			int64 Amount = 0; LexTryParseString(Amount, *Fields.FindRef(TEXT("Money")));
			Amount = FMath::Clamp<int64>(Amount, 0, GetDefault<UPTGuildSettings>()->MaxMailMoney);
			Fields.Add(TEXT("Money"), LexToString(FMath::Clamp<int64>(Amount + Delta, 0, GetDefault<UPTGuildSettings>()->MaxMailMoney))); Refresh();
		});
	}
	Text(List, T(TEXT("Community.Attachments")), 24);
	Text(List, T(TEXT("Community.Binding")));
	const APTPlayerState* PS = GetOwningPlayerState<APTPlayerState>();
	if (PS && PS->GetInventory())
	{
		for (const FPTItemInstance& Stack : PS->GetInventory()->GetItems())
		{
			if (Stack.Binding != EPTBinding::Free || (Stack.Location.Kind != EPTContainerKind::Bag && Stack.Location.Kind != EPTContainerKind::Backpack)) { continue; }
			const FGuid Id = Stack.InstanceId;
			const FPTMailLine* Attached = Attachments.FindByPredicate([Id](const FPTMailLine& Line) { return Line.InstanceId == Id; });
			Action(List, FText::Format(T(TEXT("Community.Attach")), Item(this, Stack.ItemId), FText::AsNumber(Stack.Count), FText::AsNumber(Attached ? Attached->Count : 0)), [this, Id, Count = Stack.Count]()
			{
				FPTMailLine* Line = Attachments.FindByPredicate([Id](const FPTMailLine& L) { return L.InstanceId == Id; });
				if (Line) { Line->Count = Line->Count < Count ? Line->Count + 1 : 0; if (!Line->Count) { Attachments.RemoveAll([Id](const FPTMailLine& L) { return L.InstanceId == Id; }); } }
				else if (Attachments.Num() < GetDefault<UPTGuildSettings>()->MaxMailItems) { FPTMailLine New; New.InstanceId = Id; New.Count = 1; Attachments.Add(New); }
				Refresh();
			});
		}
	}
	Action(Detail, T(TEXT("Community.Send")), [this]()
	{
		int64 Money = 0;
		const FString Amount = Fields.FindRef(TEXT("Money"));
		if ((!Amount.IsEmpty() && !LexTryParseString(Money, *Amount)) || Money < 0 || Money > GetDefault<UPTGuildSettings>()->MaxMailMoney
			|| !PTGuild::IsLetterValid(Fields.FindRef(TEXT("Subject")), Fields.FindRef(TEXT("Body"))) || PTOnline::CheckCharacterName(PTOnline::NormalizeName(Fields.FindRef(TEXT("To")))) != EPTNameCheck::Ok)
		{ Message = T(TEXT("Community.BadInput")); Refresh(); return; }
		bBusy = true;
		CastChecked<APTPlayerController>(GetOwningPlayer())->ServerMailSend(Fields.FindRef(TEXT("To")), Fields.FindRef(TEXT("Subject")), Fields.FindRef(TEXT("Body")), Money, Attachments); Refresh();
	});
}

void UPTCommunityWidget::Ranking(UVerticalBox* List, UVerticalBox* Detail)
{
	Text(List, T(TEXT("Community.LevelRanking")), 28, true);
	Text(List, T(TEXT("Community.RankingRule")));
	const UPTOnlineSubsystem* Online = UPTOnlineSubsystem::Get(this);
	if (!Online || IsServiceOffline()) { Text(Detail, T(TEXT("Exchange.Offline"))); return; }
	const FString Mine = GetOwningPlayerState() ? GetOwningPlayerState()->GetPlayerName() : FString();
	bool bFound = false;
	for (const FPTOnlineRankLine& Line : Online->GetRanking())
	{
		const bool bMine = Line.Name.Equals(Mine, ESearchCase::IgnoreCase); bFound |= bMine;
		const FText Value = FText::Format(T(TEXT("Community.RankLine")), FText::AsNumber(Line.Place), User(Line.Name), User(Line.GuildTag), FText::AsNumber(Line.Level), FText::AsNumber(Line.Xp));
		if (Line.Place <= 3) { Text(List, Value, 24, true); }
		Text(Detail, Value, 13, bMine);
	}
	if (!bFound) { Text(List, T(TEXT("Community.OutsideRanking"))); }
}
void UPTCommunityWidget::Finder(UVerticalBox* List, UVerticalBox* Detail)
{
	Field(List, TEXT("Search"), TEXT("Community.SearchHint"), 20);
	Action(List, T(TEXT("Community.Search")), [this]() { Refresh(); });
	Text(List, T(TEXT("Community.DirectoryNote")));
	const UPTOnlineSubsystem* Online = UPTOnlineSubsystem::Get(this);
	if (Online && !IsServiceOffline())
	{
		const FString Query = Fields.FindRef(TEXT("Search"));
		int32 Found = 0;
		for (const FPTOnlineGuildInvite& Invite : Online->GetGuild().Invites)
		{
			if (!Invite.GuildName.Contains(Query) && !Invite.Tag.Contains(Query)) { continue; }
			++Found;
			Text(List, FText::Format(T(TEXT("Community.GuildName")), User(Invite.GuildName), User(Invite.Tag)), 24);
			for (const bool bAccept : { true, false })
			{
				Action(List, T(bAccept ? TEXT("Community.Accept") : TEXT("Community.Decline")), [this, Id = Invite.InviteId, bAccept]()
				{ bBusy = true; UPTOnlineSubsystem::Get(this)->AnswerGuild(Id, bAccept, Done()); Refresh(); });
			}
		}
		if (!Found) { Text(List, T(TEXT("Community.Empty"))); }
	}
	Text(Detail, T(TEXT("Community.Create")), 30);
	Field(Detail, TEXT("GuildName"), TEXT("Community.NameHint"), 20);
	Field(Detail, TEXT("GuildTag"), TEXT("Community.TagHint"), 4);
	Action(Detail, T(TEXT("Community.Create")), [this]()
	{
		if (IsServiceOffline()) { Message = T(TEXT("Exchange.Offline")); Refresh(); return; }
		const FString Name = Fields.FindRef(TEXT("GuildName")).TrimStartAndEnd(); const FString Tag = Fields.FindRef(TEXT("GuildTag")).TrimStartAndEnd();
		if (Name.Len() < 3 || Name.Len() > 20 || Tag.Len() < 2 || Tag.Len() > 4) { Message = T(TEXT("Community.BadInput")); Refresh(); return; }
		bBusy = true; UPTOnlineSubsystem::Get(this)->CreateGuild(Name, Tag, Done()); Refresh();
	});
}
void UPTCommunityWidget::Guild(UVerticalBox* List, UVerticalBox* Detail)
{
	const TCHAR* Tabs[] = { TEXT("Community.Overview"), TEXT("Community.Members"), TEXT("Community.LevelDonation"), TEXT("Community.Boss"), TEXT("Community.Shop") };
	for (int32 I = 0; I < 5; ++I) { Action(List, T(Tabs[I]), [this, I]() { Tab = I; Refresh(); }); }
	if (Tab >= 3) { Text(Detail, T(Tabs[Tab]), 30); Text(Detail, T(TEXT("Community.Soon"))); return; }
	const UPTOnlineSubsystem* Online = UPTOnlineSubsystem::Get(this);
	if (!Online || IsServiceOffline()) { Text(Detail, T(TEXT("Exchange.Offline"))); return; }
	const FPTOnlineGuild& G = Online->GetGuild();
	if (!G.IsMember()) { Text(Detail, T(TEXT("Exchange.NotInGuild"))); Action(Detail, T(TEXT("Community.Finder")), [this]() { Show(TEXT("Finder")); }); return; }
	Text(Detail, FText::Format(T(TEXT("Community.GuildName")), User(G.Name), User(G.Tag)), 30, true);
	const UPTGuildSettings* Settings = GetDefault<UPTGuildSettings>();
	Text(Detail, FText::Format(T(TEXT("Community.GuildLevel")), FText::AsNumber(PTGuild::LevelOf(G.Xp, Settings->LevelXp)), FText::AsNumber(G.Xp), FText::AsNumber(PTGuild::NextLevelXp(G.Xp, Settings->LevelXp))), 22);
	const FPTOnlineGuildMember* Me = G.Members.FindByPredicate([Online](const FPTOnlineGuildMember& M) { return M.CharacterId == Online->GetPlayingCharacterId(); });
	const int32 Rank = Me ? Me->Rank : -1;
	if (Tab == 0) { Text(Detail, FText::Format(T(TEXT("Community.MemberCount")), FText::AsNumber(G.Members.Num()))); Text(Detail, T(TEXT("Community.Provisional"))); }
	if (Tab == 1)
	{
		Field(List, TEXT("Invite"), TEXT("Community.Recipient"), PTOnline::MaxNameLength);
		Action(List, T(TEXT("Community.Invite")), [this]() { bBusy = true; UPTOnlineSubsystem::Get(this)->InviteToGuild(Fields.FindRef(TEXT("Invite")), Done()); Refresh(); }, Rank >= 1);
		for (const FPTOnlineGuildMember& M : G.Members)
		{
			const TCHAR* RankKeys[] = { TEXT("Community.Member"), TEXT("Community.Officer"), TEXT("Community.Leader") };
			Text(Detail, FText::Format(T(TEXT("Community.MemberLine")), User(M.Name), T(RankKeys[FMath::Clamp(M.Rank, 0, 2)]), FText::AsNumber(M.Level), FText::AsNumber(M.Points), FText::AsNumber(M.Week), T(M.bOnline ? TEXT("Community.Online") : TEXT("Community.Offline"))));
			if (M.CharacterId == Online->GetPlayingCharacterId()) { continue; }
			if (Rank >= 1 && M.Rank < Rank)
			{
				Action(Detail, FText::Format(T(TEXT("Community.Kick")), User(M.Name)), [this, Id = M.CharacterId, Name = M.Name]()
				{ Confirm(FText::Format(T(TEXT("Community.Kick")), User(Name)), [this, Id]() { bBusy = true; UPTOnlineSubsystem::Get(this)->KickFromGuild(Id, Done()); Refresh(); }); });
			}
			if (Rank == 2)
			{
				for (int32 NewRank = 0; NewRank <= 2; ++NewRank)
				{
					if (NewRank == M.Rank) { continue; }
					const FText Label = FText::Format(T(TEXT("Community.SetRank")), User(M.Name), T(RankKeys[NewRank]));
					Action(Detail, Label, [this, Id = M.CharacterId, NewRank, Label]()
					{ Confirm(Label, [this, Id, NewRank]() { bBusy = true; UPTOnlineSubsystem::Get(this)->SetGuildRank(Id, NewRank, Done()); Refresh(); }); });
				}
			}
		}
	}
	if (Tab == 2)
	{
		for (int32 I = 0; I < Settings->Donations.Num(); ++I)
		{
			const FPTGuildDonationTier& Gift = Settings->Donations[I]; const int32 Left = FMath::Max(0, Gift.PerDay - G.Today.FindRef(I));
			Action(Detail, FText::Format(T(TEXT("Community.Donation")), FText::AsNumber(Gift.Money), FText::AsNumber(Gift.GuildXp), FText::AsNumber(Gift.Points), FText::AsNumber(Left)), [this, I]()
			{ bBusy = true; CastChecked<APTPlayerController>(GetOwningPlayer())->ServerGuildDonate(I); Refresh(); }, Left > 0);
		}
		TArray<FPTOnlineGuildMember> Top = G.Members;
		Top.Sort([](const FPTOnlineGuildMember& A, const FPTOnlineGuildMember& B) { return A.Week > B.Week; });
		Text(Detail, T(TEXT("Community.Weekly")), 22, true);
		for (int32 I = 0; I < FMath::Min(3, Top.Num()); ++I) { Text(Detail, FText::Format(T(TEXT("Community.WeekLine")), User(Top[I].Name), FText::AsNumber(Top[I].Week))); }
	}
	Action(List, T(TEXT("Community.Leave")), [this]() { Confirm(T(TEXT("Community.LeaveConfirm")), [this]() { bBusy = true; UPTOnlineSubsystem::Get(this)->LeaveGuild(Done()); Refresh(); }); });
}
