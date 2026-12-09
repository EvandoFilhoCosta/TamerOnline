// Copyright TamerOnline. All Rights Reserved.

#include "Social/PTPlayerMenuWidget.h"
#include "Common/PTIndexedButton.h"
#include "Framework/PTPlayerController.h"
#include "PTOnlineSubsystem.h"
#include "PTUI.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace PTPlayerMenuPrivate
{
	FText Text(const FString& Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}

	FButtonStyle Flat()
	{
		FSlateBrush Empty;
		Empty.DrawAs = ESlateBrushDrawType::NoDrawType;
		FButtonStyle Style;
		Style.SetNormal(Empty);
		Style.SetHovered(Empty);
		Style.SetPressed(Empty);
		return Style;
	}
}

TArray<FName> UPTPlayerMenuWidget::Lines()
{
	return { TEXT("Friend"), TEXT("Group"), TEXT("Trade"), TEXT("Message") };
}

void UPTPlayerMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Card"));
	Card->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.96f), 12.f, PTUIStyle::Cyan(0.4f), 1.f));
	Card->SetPadding(FMargin(6.f));
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Card->SetContent(Column);
	Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Title->SetColorAndOpacity(FSlateColor(PTUIStyle::Gold()));
	PTUIStyle::SetFont(Title, EPTFont::Text, 10, TEXT("Bold"));
	if (UVerticalBoxSlot* TitleSlot = Column->AddChildToVerticalBox(Title))
	{
		TitleSlot->SetPadding(FMargin(8.f, 4.f, 8.f, 6.f));
	}
	const TArray<FName> Names = Lines();
	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(PTPlayerMenuPrivate::Flat());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.05f), 8.f));
		Frame->SetPadding(FMargin(12.f, 7.f));
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(PTPlayerMenuPrivate::Text(FString::Printf(TEXT("PlayerMenu.%s"), *Names[Index].ToString())));
		Label->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xf1, 0xf3, 0xf8)));
		PTUIStyle::SetFont(Label, EPTFont::Text, 10, TEXT("SemiBold"));
		Frame->SetContent(Label);
		Button->SetContent(Frame);
		if (UVerticalBoxSlot* LineSlot = Column->AddChildToVerticalBox(Button))
		{
			LineSlot->SetPadding(FMargin(0.f, 2.f));
		}
	}
	if (UCanvasPanelSlot* CardSlot = Root->AddChildToCanvas(Card))
	{
		CardSlot->SetAutoSize(true);
	}
	Card->SetVisibility(ESlateVisibility::Collapsed);
}

void UPTPlayerMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	SetIsFocusable(true);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		MenuHandle = Owner->OnPlayerMenuWanted.AddUObject(this, &ThisClass::Open);
	}
	// -PTPlayerMenuPreview: the menu opened on a made-up player, to look at it.
	if (FParse::Param(FCommandLine::Get(), TEXT("PTPlayerMenuPreview")))
	{
		Open(TEXT("Ana"), FVector2D(700.f, 380.f));
	}
}

void UPTPlayerMenuWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnPlayerMenuWanted.Remove(MenuHandle);
	}
	Super::NativeDestruct();
}

void UPTPlayerMenuWidget::Open(const FString& Name, const FVector2D& Screen)
{
	Who = Name;
	Title->SetText(FText::AsCultureInvariant(Name));
	// The whole view takes the next click: a click outside the card closes it (and does not walk).
	SetVisibility(ESlateVisibility::Visible);
	Card->SetVisibility(ESlateVisibility::Visible);
	if (UCanvasPanelSlot* CardSlot = Cast<UCanvasPanelSlot>(Card->Slot))
	{
		CardSlot->SetPosition(Screen / FMath::Max(UWidgetLayoutLibrary::GetViewportScale(this), 0.01f));
	}
	SetKeyboardFocus();
}

void UPTPlayerMenuWidget::Close()
{
	Who.Reset();
	SetVisibility(ESlateVisibility::Collapsed);
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
}

FReply UPTPlayerMenuWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Reaches here only outside the card (its buttons take their own clicks).
	Close();
	return FReply::Handled();
}

FReply UPTPlayerMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		Close();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UPTPlayerMenuWidget::HandleClicked(int32 Index)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const TArray<FName> Names = Lines();
	const FString Name = Who;
	Close();
	if (!Owner || Name.IsEmpty() || !Names.IsValidIndex(Index))
	{
		return;
	}
	// The same requests as the social panel: the answers come back as lines of the chat box or as the friends list.
	const FName Line = Names[Index];
	if (Line == TEXT("Friend"))
	{
		UGameInstance* Instance = GetGameInstance();
		if (UPTOnlineSubsystem* Online = Instance ? Instance->GetSubsystem<UPTOnlineSubsystem>() : nullptr)
		{
			Online->RequestFriend(Name, [](bool, const FString&) {});
		}
	}
	else if (Line == TEXT("Group"))
	{
		Owner->RequestPartyInvite(Name);
	}
	else if (Line == TEXT("Trade"))
	{
		Owner->RequestTradeInvite(Name);
	}
	else if (Line == TEXT("Message"))
	{
		Owner->OpenPrivateMessage(Name);
	}
}
