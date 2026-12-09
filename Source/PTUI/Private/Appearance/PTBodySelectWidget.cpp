// Copyright TamerOnline. All Rights Reserved.

#include "Appearance/PTBodySelectWidget.h"
#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTCharacterCreation.h"
#include "Appearance/PTAppearanceSettings.h"
#include "Appearance/PTBodySelectClickHandler.h"
#include "Framework/PTPlayerController.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UPTBodySelectClickHandler::HandleClicked()
{
	if (UPTBodySelectWidget* Owner = Screen.Get())
	{
		Owner->SelectBody(BodyId);
	}
}

void UPTBodySelectWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!ButtonBox)
	{
		BuildPlaceholderLayout();
	}
	if (Title)
	{
		Title->SetText(FText::FromStringTable(PTUIStringTables::UI, TEXT("BodySelect.Title")));
	}
	AddBodyButtons();
}

void UPTBodySelectWidget::NativeConstruct()
{
	Super::NativeConstruct();
	// Gamepad: give the first button focus so the stick and the accept button can use the screen.
	if (!Buttons.IsEmpty() && Buttons[0])
	{
		Buttons[0]->SetUserFocus(GetOwningPlayer());
	}
}

void UPTBodySelectWidget::NativeDestruct()
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RetryTimer);
	}
	Super::NativeDestruct();
}

void UPTBodySelectWidget::BuildPlaceholderLayout()
{
	// A native widget gets an empty tree in Initialize(); fill it before it is first built into Slate.
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UBorder* Root = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Root"));
	Root->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	Root->SetPadding(FMargin(24.f));
	Root->SetHorizontalAlignment(HAlign_Center);
	Root->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Root;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	Root->SetContent(Column);

	Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Title"));
	Title->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* TitleSlot = Column->AddChildToVerticalBox(Title))
	{
		TitleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 16.f));
		TitleSlot->SetHorizontalAlignment(HAlign_Center);
	}

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ButtonBox"));
	if (UVerticalBoxSlot* RowSlot = Column->AddChildToVerticalBox(Row))
	{
		RowSlot->SetHorizontalAlignment(HAlign_Center);
	}
	ButtonBox = Row;
}

void UPTBodySelectWidget::AddBodyButtons()
{
	const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog();
	if (!Catalog || !ButtonBox || !WidgetTree)
	{
		UE_LOG(LogPTUI, Warning, TEXT("%s: no appearance catalog or button box; the pick screen is empty"), *GetName());
		return;
	}
	// The same bodies the creation screen offers (PTCharacterCreation::Bodies).
	for (const uint8 BodyId : PTCharacterCreation::Bodies(*Catalog))
	{
		const FPTBodyEntry& Body = *Catalog->FindBody(BodyId);
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(Body.DisplayName);
		Button->SetContent(Label);

		UPTBodySelectClickHandler* Handler = NewObject<UPTBodySelectClickHandler>(this);
		Handler->Screen = this;
		Handler->BodyId = Body.BodyId;
		Button->OnClicked.AddDynamic(Handler, &UPTBodySelectClickHandler::HandleClicked);

		UPanelSlot* ButtonSlot = ButtonBox->AddChild(Button);
		if (UHorizontalBoxSlot* RowSlot = Cast<UHorizontalBoxSlot>(ButtonSlot))
		{
			RowSlot->SetPadding(FMargin(8.f));
		}
		Buttons.Add(Button);
		ClickHandlers.Add(Handler);
	}
}

void UPTBodySelectWidget::SelectBody(uint8 BodyId)
{
	APTPlayerController* PC = GetOwningPlayer<APTPlayerController>();
	if (!PC)
	{
		return;
	}
	SetButtonsEnabled(false);
	PC->RequestSelectBody(BodyId);

	// The controller removes this screen when the choice replicates; if the server refused, allow another try.
	PC->GetWorldTimerManager().SetTimer(RetryTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		SetButtonsEnabled(true);
	}), RetryDelay, false);
}

void UPTBodySelectWidget::SetButtonsEnabled(bool bEnabled)
{
	for (UButton* Button : Buttons)
	{
		if (Button)
		{
			Button->SetIsEnabled(bEnabled);
		}
	}
}
