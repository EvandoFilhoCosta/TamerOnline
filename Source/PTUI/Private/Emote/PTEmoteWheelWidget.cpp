// Copyright TamerOnline. All Rights Reserved.

#include "Emote/PTEmoteWheelWidget.h"
#include "Characters/PTCreatureCharacter.h"
#include "Characters/PTTrainerCharacter.h"
#include "Emote/PTEmoteComponent.h"
#include "Emote/PTEmoteSet.h"
#include "Framework/PTPlayerController.h"
#include "PTUI.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "CommonInputSubsystem.h"
#include "Components/Overlay.h"
#include "Components/TextBlock.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

namespace PTEmoteWheelPrivate
{
	/** The faces' colours of Wheels.dc.html, in turn (cosmetic: an emote has no colour of its own). */
	FLinearColor FaceColour(int32 Index)
	{
		static const FLinearColor Colours[] = { PTUIStyle::Hex(0x2f, 0x7f, 0xd6), PTUIStyle::Hex(0xd7, 0x84, 0x1a), PTUIStyle::Hex(0x6f, 0x86, 0xd6),
			PTUIStyle::Hex(0x2f, 0x9a, 0x47), PTUIStyle::Hex(0xe9, 0x53, 0x1a), PTUIStyle::Hex(0xd6, 0x48, 0x9c), PTUIStyle::Hex(0x7c, 0x4c, 0xe0),
			PTUIStyle::Hex(0x5f, 0x9a, 0x2f) };
		return Colours[Index % UE_ARRAY_COUNT(Colours)];
	}
}

int32 PTEmoteWheel::IndexFromDirection(const FVector2D& Direction, int32 Count, float DeadZone)
{
	if (Count <= 0 || Direction.SizeSquared() < FMath::Square(DeadZone) || Direction.IsNearlyZero())
	{
		return INDEX_NONE;
	}
	// 0 at the top, clockwise.
	const float Angle = FMath::Atan2(Direction.X, Direction.Y);
	const float Step = UE_TWO_PI / Count;
	return ((FMath::RoundToInt(Angle / Step) % Count) + Count) % Count;
}

void UPTEmoteWheelWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTEmoteWheelWidget::BuildLayout()
{
	// A native widget gets an empty tree in Initialize(); fill it before it is first built into Slate.
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;
	Look.Radius = Radius;
	Look.Build(*WidgetTree, *this, *Root, MaxEntries, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
}

void UPTEmoteWheelWidget::HandleClicked(int32 Index)
{
	if (Index == FPTWheelLook::CenterIndex)
	{
		OnPageClicked();
		return;
	}
	Pick(Index);
}

void UPTEmoteWheelWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		WheelHandle = Owner->OnEmoteWheel.AddUObject(this, &ThisClass::HandleWheelEvent);
	}
	// -PTEmoteWheelPreview=<seconds>: the wheel shows by itself then, pointing at its second emote (a picture; it plays nothing).
	float PreviewSeconds = 0.f;
	if (GetWorld() && FParse::Value(FCommandLine::Get(), TEXT("PTEmoteWheelPreview="), PreviewSeconds) && PreviewSeconds > 0.f)
	{
		FTimerHandle PreviewTimer;
		GetWorld()->GetTimerManager().SetTimer(PreviewTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			Refresh();
			SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			SetPointed(FMath::Min(1, EntryCount - 1));
		}), PreviewSeconds, false);
	}
}

void UPTEmoteWheelWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnEmoteWheel.Remove(WheelHandle);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::NativeDestruct();
}

void UPTEmoteWheelWidget::HandleWheelEvent(EPTEmoteWheelEvent Event)
{
	UWorld* World = GetWorld();
	switch (Event)
	{
	case EPTEmoteWheelEvent::Opened:
		bCreaturePage = false;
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
			Pick(Pointed);
		}
		break;
	case EPTEmoteWheelEvent::NextPage:
		OnPageClicked();
		break;
	case EPTEmoteWheelEvent::Closed:
		SetVisibility(ESlateVisibility::Collapsed);
		if (World)
		{
			World->GetTimerManager().ClearTimer(Timer);
		}
		break;
	}
}

const UPTEmoteSet* UPTEmoteWheelWidget::FindEmoteSet(EPTEmoteBody Body) const
{
	const APlayerController* Owner = GetOwningPlayer();
	if (!Owner)
	{
		return nullptr;
	}
	if (Body == EPTEmoteBody::Trainer)
	{
		const APTTrainerCharacter* Trainer = Owner->GetPawn<APTTrainerCharacter>();
		return Trainer && Trainer->GetEmote() ? Trainer->GetEmote()->GetEmoteSet() : nullptr;
	}
	// The active creature: the partner this player owns (the owner replicates to its own client).
	for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It; ++It)
	{
		if (It->IsPartner() && It->GetOwner() == Owner)
		{
			return It->GetEmote() ? It->GetEmote()->GetEmoteSet() : nullptr;
		}
	}
	return nullptr;
}

void UPTEmoteWheelWidget::Refresh()
{
	const UPTEmoteSet* Set = FindEmoteSet(bCreaturePage ? EPTEmoteBody::Creature : EPTEmoteBody::Trainer);
	EntryCount = Set ? FMath::Min(Set->Emotes.Num(), static_cast<int32>(MaxEntries)) : 0;
	// Entry 0 at the top, clockwise (PTEmoteWheel::IndexFromDirection).
	Look.Layout(EntryCount);
	for (int32 Index = 0; Index < EntryCount; ++Index)
	{
		Look.SetEntry(Index, FText::FromStringTable(PTUIStringTables::UI, FString::Printf(TEXT("Emote.%s"), *Set->Emotes[Index].Id.ToString())),
			nullptr, PTEmoteWheelPrivate::FaceColour(Index), false);
	}
	Pointed = INDEX_NONE - 1; // the middle is written again (the page changed)
	SetPointed(INDEX_NONE);
	UpdatePointed();
}

void UPTEmoteWheelWidget::UpdatePointed()
{
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const UCommonInputSubsystem* CommonInput = UCommonInputSubsystem::Get(GetOwningLocalPlayer());
	if (!Owner || !CommonInput)
	{
		return;
	}
	int32 Index = INDEX_NONE;
	switch (CommonInput->GetCurrentInputType())
	{
	case ECommonInputType::Gamepad:
		Index = PTEmoteWheel::IndexFromDirection(Owner->GetEmoteWheelStick(), EntryCount, StickDeadZone);
		break;
	case ECommonInputType::MouseAndKeyboard:
	{
		// The wheel is at the center of the viewport; screen Y grows down.
		float MouseX = 0.f;
		float MouseY = 0.f;
		int32 SizeX = 0;
		int32 SizeY = 0;
		Owner->GetViewportSize(SizeX, SizeY);
		if (Owner->GetMousePosition(MouseX, MouseY))
		{
			const FVector2D FromCenter(MouseX - SizeX * 0.5f, SizeY * 0.5f - MouseY);
			Index = PTEmoteWheel::IndexFromDirection(FromCenter, EntryCount, MouseDeadZone * UWidgetLayoutLibrary::GetViewportScale(this));
		}
		break;
	}
	default:
		break; // touch: the entries are tapped
	}
	SetPointed(Index);
}

void UPTEmoteWheelWidget::SetPointed(int32 Index)
{
	const bool bChanged = Index != Pointed || !Look.CenterName || Look.CenterName->GetText().IsEmpty();
	Pointed = Index;
	if (!bChanged)
	{
		return;
	}
	Look.Point(Index);
	// The middle: the page, the emote pointed at, and how to change the page.
	const UPTEmoteSet* Set = FindEmoteSet(bCreaturePage ? EPTEmoteBody::Creature : EPTEmoteBody::Trainer);
	const TCHAR* PageKey = !bCreaturePage ? TEXT("EmoteWheel.Trainer") : (Set ? TEXT("EmoteWheel.Creature") : TEXT("EmoteWheel.NoCreature"));
	const FText Name = Set && Set->Emotes.IsValidIndex(Index)
		? FText::FromStringTable(PTUIStringTables::UI, FString::Printf(TEXT("Emote.%s"), *Set->Emotes[Index].Id.ToString())) : FText::FromString(TEXT("-"));
	// The hint says where the other page leads, with the device's way (the owner, 18/10: the creature's emotes were not found).
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const bool bPad = Owner && Owner->IsUsingGamepad();
	const TCHAR* HintKey = bPad ? (bCreaturePage ? TEXT("EmoteWheel.PageHint.Pad.Trainer") : TEXT("EmoteWheel.PageHint.Pad.Creature"))
		: (bCreaturePage ? TEXT("EmoteWheel.PageHint.Trainer") : TEXT("EmoteWheel.PageHint.Creature"));
	Look.SetCenter(FText::FromStringTable(PTUIStringTables::UI, PageKey), Name, FText::FromStringTable(PTUIStringTables::UI, HintKey));
}

void UPTEmoteWheelWidget::Pick(int32 Index)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner || Index < 0 || Index >= EntryCount)
	{
		return;
	}
	Owner->RequestEmote(bCreaturePage ? EPTEmoteBody::Creature : EPTEmoteBody::Trainer, Index);
	Owner->CloseEmoteWheel();
}

void UPTEmoteWheelWidget::OnPageClicked()
{
	bCreaturePage = !bCreaturePage;
	Refresh();
}
