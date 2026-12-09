// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTItemWheelWidget.h"
#include "Creatures/PTCreatureArt.h"
#include "Emote/PTEmoteWheelWidget.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTItemCatalog.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Overlay.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

void UPTItemWheelWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;
	Look.Build(*WidgetTree, *this, *Root, MaxEntries, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
}

void UPTItemWheelWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		WheelHandle = Owner->OnItemWheel.AddUObject(this, &ThisClass::HandleWheelEvent);
	}
	// -PTItemWheelPreview=<seconds>: the wheel shows by itself then, pointing at its second item (a picture with nobody
	// at the pad; it uses nothing).
	float PreviewSeconds = 0.f;
	if (GetWorld() && FParse::Value(FCommandLine::Get(), TEXT("PTItemWheelPreview="), PreviewSeconds) && PreviewSeconds > 0.f)
	{
		FTimerHandle PreviewTimer;
		GetWorld()->GetTimerManager().SetTimer(PreviewTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			Refresh();
			SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			SetPointed(FMath::Min(1, ItemIds.Num() - 1));
		}), PreviewSeconds, false);
	}
}

void UPTItemWheelWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnItemWheel.Remove(WheelHandle);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::NativeDestruct();
}

void UPTItemWheelWidget::HandleWheelEvent(EPTEmoteWheelEvent Event)
{
	UWorld* World = GetWorld();
	switch (Event)
	{
	case EPTEmoteWheelEvent::Opened:
		Refresh();
		SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		if (World)
		{
			World->GetTimerManager().SetTimer(Timer, this, &ThisClass::UpdatePointed, UpdateInterval, true);
		}
		break;
	case EPTEmoteWheelEvent::Released:
	case EPTEmoteWheelEvent::Confirm:
		UpdatePointed();
		if (Pointed != INDEX_NONE)
		{
			Use(Pointed);
		}
		break;
	case EPTEmoteWheelEvent::Closed:
		SetVisibility(ESlateVisibility::Collapsed);
		if (World)
		{
			World->GetTimerManager().ClearTimer(Timer);
		}
		break;
	default:
		break;
	}
}

void UPTItemWheelWidget::HandleClicked(int32 Index)
{
	if (Index != FPTWheelLook::CenterIndex)
	{
		Use(Index);
		if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
		{
			Owner->CloseItemWheel();
		}
	}
}

void UPTItemWheelWidget::Refresh()
{
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	ItemIds = Owner ? Owner->GetCarriedUsableItemIds() : TArray<int32>();
	if (ItemIds.Num() > MaxEntries)
	{
		ItemIds.SetNum(MaxEntries);
	}
	Look.Layout(ItemIds.Num());
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	bool bMissing = false;
	for (int32 Index = 0; Index < ItemIds.Num(); ++Index)
	{
		const FPTItemDefinition* Item = Catalog ? Catalog->FindItem(ItemIds[Index]) : nullptr;
		UTexture2D* Picture = PTCreatureArt::GetItemIcon(ItemIds[Index]);
		bMissing |= Picture == nullptr;
		Look.SetEntry(Index, Item ? Item->GetDisplayName() : FText::AsNumber(ItemIds[Index]), Picture, PTUIStyle::Hex(0x1b, 0x26, 0x44), false);
	}
	// A picture still loading comes back null the first time: ask again a moment later (once).
	if (bMissing && !bRetried && GetWorld())
	{
		bRetried = true;
		FTimerHandle Again;
		GetWorld()->GetTimerManager().SetTimer(Again, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			const UPTItemSubsystem* Items = UPTItemSubsystem::Get(this);
			for (int32 Index = 0; Index < ItemIds.Num(); ++Index)
			{
				const FPTItemDefinition* Item = Items ? Items->FindItem(ItemIds[Index]) : nullptr;
				Look.SetEntry(Index, Item ? Item->GetDisplayName() : FText::AsNumber(ItemIds[Index]), PTCreatureArt::GetItemIcon(ItemIds[Index]),
					PTUIStyle::Hex(0x1b, 0x26, 0x44), false);
			}
			Look.Point(Pointed);
			bRetried = false;
		}), 0.3f, false);
	}
	Pointed = INDEX_NONE - 1; // the middle is written again
	SetPointed(INDEX_NONE);
}

void UPTItemWheelWidget::UpdatePointed()
{
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (Owner && Owner->IsItemWheelOpen())
	{
		SetPointed(PTEmoteWheel::IndexFromDirection(Owner->GetItemWheelStick(), ItemIds.Num(), StickDeadZone));
	}
}

void UPTItemWheelWidget::SetPointed(int32 Index)
{
	if (Index == Pointed)
	{
		return;
	}
	Pointed = Index;
	Look.Point(Index);
	// The middle: the item pointed at and how many there are.
	const APlayerController* Owner = GetOwningPlayer();
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	const FPTItemDefinition* Item = Catalog && ItemIds.IsValidIndex(Index) ? Catalog->FindItem(ItemIds[Index]) : nullptr;
	const int32 Count = PS && PS->GetInventory() && ItemIds.IsValidIndex(Index) ? PS->GetInventory()->CountOf(ItemIds[Index]) : 0;
	Look.SetCenter(FText::FromStringTable(PTUIStringTables::UI, Item ? TEXT("ItemWheel.Use") : TEXT("ItemWheel.Title")),
		Item ? Item->GetDisplayName() : FText::FromStringTable(PTUIStringTables::UI, TEXT("ItemWheel.Point")),
		Item ? FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("ItemWheel.Count")), FText::AsNumber(Count)) : FText::GetEmpty());
}

void UPTItemWheelWidget::Use(int32 Index)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (Owner && ItemIds.IsValidIndex(Index))
	{
		// The bag's own request: the server decides what it does and to whom (Net.Action.UseItem).
		Owner->RequestUseItem(Owner->FindCarriedItem(ItemIds[Index]));
	}
}
