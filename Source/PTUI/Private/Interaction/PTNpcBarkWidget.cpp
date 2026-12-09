// Copyright TamerOnline. All Rights Reserved.

#include "Interaction/PTNpcBarkWidget.h"
#include "Framework/PTPlayerController.h"
#include "Interaction/PTNpcActor.h"
#include "PTGameplay.h"
#include "PTUI.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "EngineUtils.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "TimerManager.h"

bool UPTNpcBarkWidget::ShouldSpeak(float Distance, float Radius, double Now, double LastSpoke, float Cooldown)
{
	return Distance <= Radius && (LastSpoke <= 0.0 || Now - LastSpoke >= Cooldown);
}

void UPTNpcBarkWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTNpcBarkWidget::BuildLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	// The canvas's dialogue box, small: dark glass, a thin light edge, the words in white.
	Bubble = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Bubble"));
	Bubble->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x0c, 0x12, 0x24, 0.92f), 14.f, FLinearColor(1.f, 1.f, 1.f, 0.18f), 1.f));
	Bubble->SetPadding(FMargin(14.f, 8.f));
	Line = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Line"));
	Line->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xf1, 0xf3, 0xf8)));
	Line->SetAutoWrapText(true);
	Line->SetWrapTextAt(260.f);
	PTUIStyle::SetFont(Line, EPTFont::Text, 11, TEXT("SemiBold"));
	Bubble->SetContent(Line);
	if (UCanvasPanelSlot* BubbleSlot = Root->AddChildToCanvas(Bubble))
	{
		BubbleSlot->SetAutoSize(true);
		BubbleSlot->SetAlignment(FVector2D(0.5f, 1.f)); // its bottom middle on the point over the head
	}
	Bubble->SetVisibility(ESlateVisibility::Collapsed);
}

void UPTNpcBarkWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(LookTimer, this, &ThisClass::Look, 0.25f, true, 1.f);
	}
}

void UPTNpcBarkWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(LookTimer);
		World->GetTimerManager().ClearTimer(PlaceTimer);
	}
	Super::NativeDestruct();
}

void UPTNpcBarkWidget::Look()
{
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const APawn* Body = Owner ? Owner->GetPawn() : nullptr;
	UWorld* World = GetWorld();
	if (!Owner || !Body || !World)
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	if (Owner->GetDialogue() || (Speaker.IsValid() && Now >= SpeakerUntil))
	{
		Hide(); // a conversation takes over, or the line is over
	}
	if (Speaker.IsValid())
	{
		return;
	}
	const UPTNpcBarkSettings* Settings = GetDefault<UPTNpcBarkSettings>();
	const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(FName(TEXT("PTDialogue")));
	for (TActorIterator<APTNpcActor> It(World); It; ++It)
	{
		APTNpcActor* Npc = *It;
		const FString Key = FString::Printf(TEXT("Bark.%s"), *Npc->GetDialogueId().ToString());
		FString Source;
		const double* Spoke = LastSpoke.Find(Npc);
		if (Npc->GetDialogueId().IsNone() || !Table.IsValid() || !Table->GetSourceString(Key, Source)
			|| !ShouldSpeak(FVector::Dist2D(Npc->GetActorLocation(), Body->GetActorLocation()), Settings->Radius, Now, Spoke ? *Spoke : 0.0, Settings->Cooldown))
		{
			continue;
		}
		Speaker = Npc;
		SpeakerUntil = Now + Settings->Seconds;
		LastSpoke.Add(Npc, Now);
		Line->SetText(FText::FromStringTable(FName(TEXT("PTDialogue")), Key));
		Bubble->SetVisibility(ESlateVisibility::HitTestInvisible);
		Place();
		World->GetTimerManager().SetTimer(PlaceTimer, this, &ThisClass::Place, 1.f / 30.f, true);
		break;
	}
}

void UPTNpcBarkWidget::Place()
{
	const APTNpcActor* Npc = Speaker.Get();
	APlayerController* Owner = GetOwningPlayer();
	FVector2D OnScreen;
	if (!Npc || !Owner || !UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(Owner,
		Npc->GetActorLocation() + FVector(0.f, 0.f, GetDefault<UPTNpcBarkSettings>()->Height), OnScreen, false))
	{
		Hide();
		return;
	}
	if (UCanvasPanelSlot* BubbleSlot = Cast<UCanvasPanelSlot>(Bubble->Slot))
	{
		BubbleSlot->SetPosition(OnScreen);
	}
}

void UPTNpcBarkWidget::Hide()
{
	Speaker.Reset();
	if (Bubble)
	{
		Bubble->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PlaceTimer);
	}
}
