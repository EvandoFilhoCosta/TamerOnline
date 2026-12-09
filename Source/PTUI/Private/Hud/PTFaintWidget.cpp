// Copyright TamerOnline. All Rights Reserved.

#include "Hud/PTFaintWidget.h"
#include "Hud/PTHudFrameWidget.h"
#include "Framework/PTPlayerController.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "PTGameplay.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace PTFaintPrivate
{
	// The colours of Faint.dc.html.
	const FLinearColor Rose = PTUIStyle::Hex(0xff, 0x9a, 0xa9);

	FText Text(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}
}

FString UPTFaintWidget::XpLineKey(int64 XpLost)
{
	return XpLost > 0 ? TEXT("Faint.Xp") : TEXT("Faint.XpNone");
}

int32 UPTFaintWidget::SecondsShown(float Remaining)
{
	return FMath::Max(FMath::CeilToInt32(Remaining), 1);
}

void UPTFaintWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTFaintWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		FaintedHandle = Owner->OnTrainerFainted.AddUObject(this, &ThisClass::HandleFainted);
	}
	// -PTFaintPreview: the card by itself, to look at it (a local picture, then the game closes).
	if (FParse::Param(FCommandLine::Get(), TEXT("PTFaintPreview")))
	{
		HandleFainted(120, 8.f);
		FTimerHandle ShotTimer;
		GetWorld()->GetTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateWeakLambda(this, []()
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/TamerOnline_Local/Faint/0.png"), true, false);
		}), 4.f, false);
		FTimerHandle ExitTimer;
		GetWorld()->GetTimerManager().SetTimer(ExitTimer, FTimerDelegate::CreateWeakLambda(this, []() { FPlatformMisc::RequestExit(false); }), 7.f, false);
	}
}

void UPTFaintWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnTrainerFainted.Remove(FaintedHandle);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::NativeDestruct();
}

void UPTFaintWidget::BuildLayout()
{
	using namespace PTFaintPrivate;
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	// The canvas darkens the scene and reddens its edges; one red veil here (the game has no screen-space vignette).
	UBorder* Veil = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Veil"));
	Veil->SetBrushColor(FLinearColor(0.10f, 0.01f, 0.02f, 0.45f));
	Veil->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (UOverlaySlot* VeilSlot = Root->AddChildToOverlay(Veil))
	{
		VeilSlot->SetHorizontalAlignment(HAlign_Fill);
		VeilSlot->SetVerticalAlignment(VAlign_Fill);
	}

	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(620.f);
	if (UOverlaySlot* SizeSlot = Root->AddChildToOverlay(Size))
	{
		SizeSlot->SetHorizontalAlignment(HAlign_Center);
		SizeSlot->SetVerticalAlignment(VAlign_Center);
	}
	UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Card"));
	Card->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x0c, 0x0a, 0x10, 0.88f), 26.f, PTUIStyle::Hex(0xff, 0x5c, 0x7a, 0.45f), 1.f));
	Card->SetPadding(FMargin(34.f, 30.f));
	Size->AddChild(Card);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Card->SetContent(Column);

	const auto MakeText = [this](const FText& Content, EPTFont Font, int32 Points, const FLinearColor& Color, FName Weight = TEXT("SemiBold"))
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Content);
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetAutoWrapText(true);
		PTUIStyle::SetFont(Block, Font, Points, Weight);
		return Block;
	};
	const auto Add = [Column](UWidget* Widget, float Top)
	{
		if (UVerticalBoxSlot* WidgetSlot = Column->AddChildToVerticalBox(Widget))
		{
			WidgetSlot->SetPadding(FMargin(0.f, Top, 0.f, 0.f));
		}
	};
	// A line of the card: a coloured mark (the canvas draws an icon), a thin rule above, the text.
	const auto AddRow = [this, &MakeText, &Add](const FLinearColor& Mark, const FText& Content)
	{
		UBorder* Rule = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Rule->SetBrushColor(FLinearColor(1.f, 1.f, 1.f, 0.08f));
		USizeBox* RuleSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		RuleSize->SetHeightOverride(1.f);
		RuleSize->AddChild(Rule);
		Add(RuleSize, 0.f);
		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UBorder* Dot = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Dot->SetBrush(PTUIStyle::Round(Mark, 5.f));
		USizeBox* DotSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		DotSize->SetWidthOverride(10.f);
		DotSize->SetHeightOverride(10.f);
		DotSize->AddChild(Dot);
		if (UHorizontalBoxSlot* DotSlot = Line->AddChildToHorizontalBox(DotSize))
		{
			DotSlot->SetVerticalAlignment(VAlign_Center);
			DotSlot->SetPadding(FMargin(4.f, 0.f, 14.f, 0.f));
		}
		UTextBlock* Block = MakeText(Content, EPTFont::Text, 12, PTUIStyle::Hex(0xf1, 0xf3, 0xf8));
		if (UHorizontalBoxSlot* TextSlot = Line->AddChildToHorizontalBox(Block))
		{
			TextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			TextSlot->SetVerticalAlignment(VAlign_Center);
		}
		Add(Line, 12.f);
		Add(WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass()), 12.f);
		return Block;
	};

	Add(MakeText(Text(TEXT("Faint.Tag")).ToUpper(), EPTFont::Mono, 8, Rose, TEXT("Bold")), 0.f);
	// One line, as on the canvas (92 px there; the game's Teko runs wider, so a size that fits the card).
	UTextBlock* Title = MakeText(Text(TEXT("Faint.Title")).ToUpper(), EPTFont::Display, 52, PTUIStyle::Hex(0xff, 0xe0, 0xe5), TEXT("Bold"));
	Title->SetAutoWrapText(false);
	Add(Title, 6.f);
	Add(MakeText(Text(TEXT("Faint.Body")), EPTFont::Text, 12, PTUIStyle::Hex(0xd6, 0xd0, 0xda), TEXT("Regular")), 4.f);
	Add(WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass()), 14.f);
	PlaceText = AddRow(Rose, FText::GetEmpty());
	XpText = AddRow(Rose, FText::GetEmpty());
	AddRow(PTUIStyle::HealthGreen(), Text(TEXT("Faint.Items")));

	UHorizontalBox* Count = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UBorder* Ring = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Ring->SetBrush(PTUIStyle::Round(FLinearColor::Transparent, 32.f, Rose, 5.f));
	Ring->SetHorizontalAlignment(HAlign_Center);
	Ring->SetVerticalAlignment(VAlign_Center);
	CountNumber = MakeText(FText::GetEmpty(), EPTFont::Display, 21, FLinearColor::White, TEXT("Bold"));
	Ring->SetContent(CountNumber);
	USizeBox* RingSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	RingSize->SetWidthOverride(64.f);
	RingSize->SetHeightOverride(64.f);
	RingSize->AddChild(Ring);
	Count->AddChildToHorizontalBox(RingSize);
	CountText = MakeText(FText::GetEmpty(), EPTFont::Text, 14, FLinearColor::White);
	CountText->SetAutoWrapText(false);
	if (UHorizontalBoxSlot* CountSlot = Count->AddChildToHorizontalBox(CountText))
	{
		CountSlot->SetVerticalAlignment(VAlign_Center);
		CountSlot->SetPadding(FMargin(16.f, 0.f, 0.f, 0.f));
	}
	Add(Count, 8.f);
}

void UPTFaintWidget::HandleFainted(int64 XpLost, float RespawnSeconds)
{
	UWorld* World = GetWorld();
	if (!World || !PlaceText)
	{
		return;
	}
	// Where the trainer comes back: the map's safe place when it has a name, else the map itself.
	const FString MapName = UWorld::RemovePIEPrefix(World->GetMapName());
	const FString TownKey = UPTHudFrameWidget::ZoneKey(MapName, true);
	const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(PTGameplayStringTables::World);
	const bool bTown = Table.IsValid() && Table->FindEntry(FTextKey(TownKey)).IsValid();
	const APawn* Body = GetOwningPlayerPawn();
	const FText Place = bTown ? FText::FromStringTable(PTGameplayStringTables::World, TownKey) : UPTHudFrameWidget::ZoneName(*World, Body ? Body->GetActorLocation() : FVector::ZeroVector);
	PlaceText->SetText(FText::Format(PTFaintPrivate::Text(TEXT("Faint.Place")), Place));
	XpText->SetText(FText::Format(PTFaintPrivate::Text(*XpLineKey(XpLost)), FText::AsNumber(XpLost)));
	EndTime = World->GetTimeSeconds() + FMath::Max(RespawnSeconds, 0.f);
	SetVisibility(ESlateVisibility::HitTestInvisible);
	World->GetTimerManager().SetTimer(Timer, this, &ThisClass::Refresh, 0.1f, true, 0.f);
}

void UPTFaintWidget::Refresh()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const float Remaining = static_cast<float>(EndTime - World->GetTimeSeconds());
	// The new body arrives a moment after the count ends (the server's timer plus the trip): the card leaves then.
	if (Remaining <= -0.5f)
	{
		World->GetTimerManager().ClearTimer(Timer);
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	const int32 Seconds = SecondsShown(Remaining);
	CountNumber->SetText(FText::AsNumber(Seconds));
	CountText->SetText(FText::Format(PTFaintPrivate::Text(TEXT("Faint.Count")), FText::AsNumber(Seconds)));
}
