// Copyright TamerOnline. All Rights Reserved.

#include "Social/PTChatBubblesWidget.h"
#include "Framework/PTPlayerController.h"
#include "Interaction/PTNpcBarkWidget.h"
#include "PTUI.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace PTChatBubblesPrivate
{
	constexpr int32 MaxChars = 90;
}

bool UPTChatBubblesWidget::ShowsBubble(EPTChatChannel Channel)
{
	return Channel == EPTChatChannel::Say || Channel == EPTChatChannel::Party;
}

FString UPTChatBubblesWidget::BubbleText(const FString& Text, int32 MaxChars)
{
	const FString Trimmed = Text.TrimStartAndEnd();
	return Trimmed.Len() <= MaxChars ? Trimmed : Trimmed.Left(FMath::Max(MaxChars - 3, 0)).TrimEnd() + TEXT("...");
}

void UPTChatBubblesWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
		WidgetTree->RootWidget = Root;
	}
}

void UPTChatBubblesWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		ChatHandle = Owner->OnChat.AddUObject(this, &ThisClass::HandleChat);
	}
	// -PTChatPreview: a line of this player's own, to look at the bubble.
	if (FParse::Param(FCommandLine::Get(), TEXT("PTChatPreview")))
	{
		FTimerHandle PreviewTimer;
		GetWorld()->GetTimerManager().SetTimer(PreviewTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			const APlayerState* Me = GetOwningPlayerState();
			HandleChat(EPTChatChannel::Say, Me ? Me->GetPlayerName() : FString(), FString(), TEXT("anyone going to the lake?"));
		}), 4.f, false);
	}
}

void UPTChatBubblesWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnChat.Remove(ChatHandle);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PlaceTimer);
	}
	Super::NativeDestruct();
}

void UPTChatBubblesWidget::HandleChat(EPTChatChannel Channel, const FString& From, const FString& Target, const FString& Text)
{
	UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	if (!ShowsBubble(Channel) || !Root || !GameState || From.IsEmpty())
	{
		return;
	}
	APawn* Speaker = nullptr;
	for (const APlayerState* Player : GameState->PlayerArray)
	{
		if (Player && Player->GetPlayerName() == From)
		{
			Speaker = Player->GetPawn();
			break;
		}
	}
	if (!Speaker)
	{
		return; // not near enough to have a body on this machine
	}
	FBubble* Bubble = Bubbles.FindByPredicate([Speaker](const FBubble& Each) { return Each.Speaker.Get() == Speaker; });
	if (!Bubble)
	{
		// The NPCs' bubble: dark glass, a thin light edge, the words in white (a group line has a green edge).
		FBubble Fresh;
		Fresh.Speaker = Speaker;
		Fresh.Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Fresh.Frame->SetPadding(FMargin(12.f, 7.f));
		Fresh.Line = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Fresh.Line->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xf1, 0xf3, 0xf8)));
		Fresh.Line->SetAutoWrapText(true);
		Fresh.Line->SetWrapTextAt(240.f);
		PTUIStyle::SetFont(Fresh.Line, EPTFont::Text, 10, TEXT("SemiBold"));
		Fresh.Frame->SetContent(Fresh.Line);
		if (UCanvasPanelSlot* BubbleSlot = Root->AddChildToCanvas(Fresh.Frame))
		{
			BubbleSlot->SetAutoSize(true);
			BubbleSlot->SetAlignment(FVector2D(0.5f, 1.f)); // its bottom middle on the point over the head
		}
		Frames.Add(Fresh.Frame);
		Bubbles.Add(Fresh);
		Bubble = &Bubbles.Last();
	}
	Bubble->Frame->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x0c, 0x12, 0x24, 0.92f), 12.f,
		Channel == EPTChatChannel::Party ? PTUIStyle::HealthGreen() : FLinearColor(1.f, 1.f, 1.f, 0.18f), 1.f));
	// What a player wrote is shown as written (never looked up as a key).
	Bubble->Line->SetText(FText::AsCultureInvariant(BubbleText(Text, PTChatBubblesPrivate::MaxChars)));
	Bubble->Until = World->GetTimeSeconds() + GetDefault<UPTNpcBarkSettings>()->Seconds + 1.5f;
	Bubble->Frame->SetVisibility(ESlateVisibility::HitTestInvisible);
	Place();
	if (!World->GetTimerManager().IsTimerActive(PlaceTimer))
	{
		World->GetTimerManager().SetTimer(PlaceTimer, this, &ThisClass::Place, 1.f / 30.f, true);
	}
}

void UPTChatBubblesWidget::Place()
{
	UWorld* World = GetWorld();
	APlayerController* Owner = GetOwningPlayer();
	if (!World || !Owner)
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	const float Height = GetDefault<UPTNpcBarkSettings>()->ChatHeight;
	bool bAnyShown = false;
	for (FBubble& Bubble : Bubbles)
	{
		const APawn* Speaker = Bubble.Speaker.Get();
		FVector2D OnScreen = FVector2D::ZeroVector;
		const bool bShown = Speaker && Now < Bubble.Until
			&& UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(Owner, Speaker->GetActorLocation() + FVector(0.f, 0.f, Height), OnScreen, false);
		Bubble.Frame->SetVisibility(bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bShown)
		{
			if (UCanvasPanelSlot* BubbleSlot = Cast<UCanvasPanelSlot>(Bubble.Frame->Slot))
			{
				BubbleSlot->SetPosition(OnScreen);
			}
			bAnyShown = true;
		}
	}
	if (!bAnyShown)
	{
		World->GetTimerManager().ClearTimer(PlaceTimer); // nothing to follow until the next line
	}
}
