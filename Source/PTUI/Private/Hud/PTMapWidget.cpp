// Copyright TamerOnline. All Rights Reserved.

#include "Hud/PTMapWidget.h"
#include "Characters/PTCreatureCharacter.h"
#include "GameFramework/PlayerState.h"
#include "Common/PTIndexedButton.h"
#include "Framework/PTPlayerController.h"
#include "Hud/PTHudFrameWidget.h"
#include "Interaction/PTNpcActor.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

namespace PTMapPrivate
{
	// The kinds of marks and their colours (Map.dc.html's legend).
	enum class EMark : uint8 { You, Partner, Healer, Shop, Dungeon, Person, Other };
	FLinearColor MarkColour(EMark Mark)
	{
		switch (Mark)
		{
		case EMark::You: return PTUIStyle::Cyan();
		case EMark::Partner: return PTUIStyle::Hex(0x9f, 0xf4, 0xff);
		case EMark::Healer: return PTUIStyle::Hex(0xff, 0x5c, 0x7a);
		case EMark::Shop: return PTUIStyle::Hex(0xf1, 0xf3, 0xf8);
		case EMark::Dungeon: return PTUIStyle::Hex(0xb5, 0x8c, 0xff);
		case EMark::Person: return PTUIStyle::Gold();
		default: return PTUIStyle::Hex(0xff, 0x9a, 0xc9);
		}
	}
	const TCHAR* LegendKey(EMark Mark)
	{
		switch (Mark)
		{
		case EMark::You: return TEXT("Map.Legend.You");
		case EMark::Partner: return TEXT("Map.Legend.Partner");
		case EMark::Healer: return TEXT("Map.Legend.Healer");
		case EMark::Shop: return TEXT("Map.Legend.Shop");
		case EMark::Dungeon: return TEXT("Map.Legend.Dungeon");
		case EMark::Person: return TEXT("Map.Legend.Person");
		default: return TEXT("Map.Legend.Player");
		}
	}
	FString ShortMapName(const UWorld& World)
	{
		return FPackageName::GetShortName(UWorld::RemovePIEPrefix(World.GetOutermost()->GetName()));
	}
}

const FPTMapPicture* UPTMapSettings::Find(FName Map) const
{
	return Maps.FindByPredicate([Map](const FPTMapPicture& Entry) { return Entry.Map == Map; });
}

FVector2D UPTMapSettings::WorldToPicture(const FPTMapPicture& Picture, const FVector2D& World)
{
	const double SizeX = FMath::Max(Picture.Size.X, 1.0);
	const double SizeY = FMath::Max(Picture.Size.Y, 1.0);
	return FVector2D(0.5 + (World.Y - Picture.Center.Y) / SizeY, 0.5 - (World.X - Picture.Center.X) / SizeX);
}

void UPTMapWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTMapWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		OpenHandle = Owner->OnMapRequested.AddUObject(this, &ThisClass::Toggle);
		CloseHandle = Owner->OnPanelShouldClose.AddUObject(this, &ThisClass::HandlePanelShouldClose);
	}
	// A whole screen: over the rest of the HUD (put back once, a moment later, as the index does).
	if (!bLayered && GetWorld())
	{
		bLayered = true;
		GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (IsInViewport())
			{
				RemoveFromParent();
				AddToViewport(ScreenZOrder);
			}
		}));
		return;
	}
	// -PTMapPreview=<seconds>: the map opens by itself then (with -PTWorldShot, for a picture).
	float PreviewSeconds = 0.f;
	if (FParse::Value(FCommandLine::Get(), TEXT("PTMapPreview="), PreviewSeconds) && PreviewSeconds > 0.f)
	{
		FTimerHandle PreviewTimer;
		GetWorld()->GetTimerManager().SetTimer(PreviewTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (!bOpen)
			{
				Toggle();
			}
		}), PreviewSeconds, false);
	}
}

void UPTMapWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnMapRequested.Remove(OpenHandle);
		Owner->OnPanelShouldClose.Remove(CloseHandle);
		if (bOpen)
		{
			Owner->SetFullScreenUi(this, false);
			Owner->NotifyPanelClosed(this);
		}
	}
	bOpen = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	Super::NativeDestruct();
}

void UPTMapWidget::BuildLayout()
{
	using namespace PTMapPrivate;
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	UBorder* Back = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Back->SetBrushColor(PTUIStyle::Hex(0x0b, 0x0f, 0x1a, 0.97f));
	if (UOverlaySlot* BackSlot = Root->AddChildToOverlay(Back))
	{
		BackSlot->SetHorizontalAlignment(HAlign_Fill);
		BackSlot->SetVerticalAlignment(VAlign_Fill);
	}
	UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UOverlaySlot* PageSlot = Root->AddChildToOverlay(Page))
	{
		PageSlot->SetHorizontalAlignment(HAlign_Fill);
		PageSlot->SetVerticalAlignment(VAlign_Fill);
		PageSlot->SetPadding(FMargin(60.f, 34.f, 60.f, 30.f));
	}

	// The title line: the place, a note, the close X.
	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Page->AddChildToVerticalBox(TitleRow);
	Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Title->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xf1, 0xf3, 0xf8)));
	PTUIStyle::SetFont(Title, EPTFont::Display, 36, TEXT("Bold"));
	if (UHorizontalBoxSlot* TitleSlot = TitleRow->AddChildToHorizontalBox(Title))
	{
		TitleSlot->SetVerticalAlignment(VAlign_Bottom);
	}
	Note = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Note->SetColorAndOpacity(FSlateColor(PTUIStyle::Label()));
	PTUIStyle::SetFont(Note, EPTFont::Mono, 8, TEXT("Bold"));
	if (UHorizontalBoxSlot* NoteSlot = TitleRow->AddChildToHorizontalBox(Note))
	{
		NoteSlot->SetVerticalAlignment(VAlign_Bottom);
		NoteSlot->SetPadding(FMargin(18.f, 0.f, 0.f, 10.f));
		NoteSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	if (UHorizontalBoxSlot* CloseSlot = TitleRow->AddChildToHorizontalBox(PTUIStyle::MakeCloseButton(WidgetTree, CloseButtonIndex,
		FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked))))
	{
		CloseSlot->SetVerticalAlignment(VAlign_Center);
	}

	// The picture, framed, with the marks over it.
	UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Frame->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x12, 0x2a, 0x22), 18.f, PTUIStyle::Cyan(0.35f), 1.f));
	Frame->SetPadding(FMargin(6.f));
	Frame->SetHorizontalAlignment(HAlign_Center);
	Frame->SetVerticalAlignment(VAlign_Center);
	if (UVerticalBoxSlot* FrameSlot = Page->AddChildToVerticalBox(Frame))
	{
		FrameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		FrameSlot->SetPadding(FMargin(0.f, 14.f, 0.f, 12.f));
		FrameSlot->SetHorizontalAlignment(HAlign_Center);
	}
	PictureBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Frame->SetContent(PictureBox);
	UOverlay* Layers = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	PictureBox->AddChild(Layers);
	Picture = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	if (UOverlaySlot* PictureSlot = Layers->AddChildToOverlay(Picture))
	{
		PictureSlot->SetHorizontalAlignment(HAlign_Fill);
		PictureSlot->SetVerticalAlignment(VAlign_Fill);
	}
	Marks = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	if (UOverlaySlot* MarksSlot = Layers->AddChildToOverlay(Marks))
	{
		MarksSlot->SetHorizontalAlignment(HAlign_Fill);
		MarksSlot->SetVerticalAlignment(VAlign_Fill);
	}
	for (int32 Index = 0; Index < MaxMarks; ++Index)
	{
		UBorder* Dot = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Dot->SetVisibility(ESlateVisibility::Collapsed);
		if (UCanvasPanelSlot* DotSlot = Marks->AddChildToCanvas(Dot))
		{
			DotSlot->SetAlignment(FVector2D(0.5, 0.5));
			DotSlot->SetSize(FVector2D(12.0, 12.0));
		}
		MarkDots.Add(Dot);
	}

	// The legend.
	UHorizontalBox* Legend = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* LegendSlot = Page->AddChildToVerticalBox(Legend))
	{
		LegendSlot->SetHorizontalAlignment(HAlign_Center);
	}
	for (EMark Mark : { EMark::You, EMark::Partner, EMark::Healer, EMark::Shop, EMark::Dungeon, EMark::Person, EMark::Other })
	{
		UBorder* Chip = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Chip->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.04f), 16.f, FLinearColor(1.f, 1.f, 1.f, 0.12f), 1.f));
		Chip->SetPadding(FMargin(10.f, 6.f, 14.f, 6.f));
		UHorizontalBox* Inside = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UBorder* Dot = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Dot->SetBrush(PTUIStyle::Round(MarkColour(Mark), 5.f, PTUIStyle::Ink(0.8f), 1.f));
		USizeBox* DotBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		DotBox->SetWidthOverride(10.f);
		DotBox->SetHeightOverride(10.f);
		DotBox->AddChild(Dot);
		if (UHorizontalBoxSlot* DotSlot = Inside->AddChildToHorizontalBox(DotBox))
		{
			DotSlot->SetVerticalAlignment(VAlign_Center);
			DotSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
		}
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(FText::FromStringTable(PTUIStringTables::UI, LegendKey(Mark)));
		Label->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xc7, 0xd2, 0xec)));
		PTUIStyle::SetFont(Label, EPTFont::Text, 10, TEXT("SemiBold"));
		Inside->AddChildToHorizontalBox(Label);
		Chip->SetContent(Inside);
		if (UHorizontalBoxSlot* ChipSlot = Legend->AddChildToHorizontalBox(Chip))
		{
			ChipSlot->SetPadding(FMargin(4.f, 0.f));
		}
	}
}

void UPTMapWidget::Toggle()
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return;
	}
	bOpen = !bOpen;
	SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	Owner->SetFullScreenUi(this, bOpen);
	if (bOpen)
	{
		Owner->NotifyPanelOpened(this, TEXT("Full"));
		LoadPicture();
		World->GetTimerManager().SetTimer(RefreshTimer, this, &ThisClass::Refresh, 0.25f, true, 0.f);
	}
	else
	{
		Owner->NotifyPanelClosed(this);
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
}

void UPTMapWidget::HandlePanelShouldClose(const UObject* Panel)
{
	if (Panel == this && bOpen)
	{
		Toggle();
	}
}

void UPTMapWidget::HandleClicked(int32 Index)
{
	if (Index == CloseButtonIndex && bOpen)
	{
		Toggle();
	}
}

void UPTMapWidget::LoadPicture()
{
	const UWorld* World = GetWorld();
	const FName Map = World ? FName(*PTMapPrivate::ShortMapName(*World)) : NAME_None;
	const FPTMapPicture* Entry = GetDefault<UPTMapSettings>()->Find(Map);
	if (!Entry || Map == LoadedMap)
	{
		return;
	}
	LoadedMap = Map;
	const TSoftObjectPtr<UTexture2D> Soft = Entry->Picture;
	UAssetManager::GetStreamableManager().RequestAsyncLoad(Soft.ToSoftObjectPath(), FStreamableDelegate::CreateWeakLambda(this, [this, Soft]()
	{
		Loaded = Soft.Get();
		if (Loaded && Picture)
		{
			Picture->SetBrushFromTexture(Loaded, false);
		}
		Refresh();
	}));
}

void UPTMapWidget::Refresh()
{
	using namespace PTMapPrivate;
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const APawn* Pawn = Owner ? Owner->GetPawn() : nullptr;
	UWorld* World = GetWorld();
	if (!bOpen || !World || !Pawn)
	{
		return;
	}
	const FPTMapPicture* Entry = GetDefault<UPTMapSettings>()->Find(FName(*ShortMapName(*World)));
	Title->SetText(UPTHudFrameWidget::ZoneName(*World, Pawn->GetActorLocation()).ToUpper());
	Note->SetText(FText::FromStringTable(PTUIStringTables::UI, Entry ? TEXT("Map.Note") : TEXT("Map.NoPicture")).ToUpper());

	// The picture as big as the screen lets it be, in its own proportions (a pixel is square on both).
	const FVector2D Viewport = GetCachedGeometry().GetLocalSize();
	const FVector2D Room(FMath::Max(Viewport.X - 140.0, 200.0), FMath::Max(Viewport.Y - 190.0, 200.0));
	const double Aspect = Entry ? Entry->Size.Y / FMath::Max(Entry->Size.X, 1.0) : 1.0; // across / up
	Shown = Room.X / Room.Y > Aspect ? FVector2D(Room.Y * Aspect, Room.Y) : FVector2D(Room.X, Room.X / Aspect);
	PictureBox->SetWidthOverride(Shown.X);
	PictureBox->SetHeightOverride(Shown.Y);
	if (!Entry)
	{
		for (UBorder* Dot : MarkDots)
		{
			Dot->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	int32 Used = 0;
	const auto Place = [&](const FVector& Where, EMark Mark, float Size)
	{
		const FVector2D At = UPTMapSettings::WorldToPicture(*Entry, FVector2D(Where));
		if (!MarkDots.IsValidIndex(Used) || At.X < 0.0 || At.X > 1.0 || At.Y < 0.0 || At.Y > 1.0)
		{
			return;
		}
		UBorder* Dot = MarkDots[Used++];
		Dot->SetBrush(PTUIStyle::Round(MarkColour(Mark), Size * 0.5f, PTUIStyle::Ink(0.85f), 2.f));
		Dot->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (UCanvasPanelSlot* DotSlot = Cast<UCanvasPanelSlot>(Dot->Slot))
		{
			DotSlot->SetSize(FVector2D(Size, Size));
			DotSlot->SetPosition(At * Shown);
		}
	};
	for (TActorIterator<APTNpcActor> It(World); It; ++It)
	{
		const EMark Mark = It->HealsTeam() ? EMark::Healer : !It->GetShopId().IsNone() ? EMark::Shop : !It->GetDungeonId().IsNone() ? EMark::Dungeon : EMark::Person;
		Place(It->GetActorLocation(), Mark, Mark == EMark::Person ? 10.f : 14.f);
	}
	for (TActorIterator<APawn> It(World); It; ++It)
	{
		const APTCreatureCharacter* Creature = Cast<APTCreatureCharacter>(*It);
		if (*It == Pawn)
		{
			continue;
		}
		if (Creature && Creature->IsPartner() && Creature->GetOwner() == Owner)
		{
			Place(It->GetActorLocation(), EMark::Partner, 11.f);
		}
		else if (!Creature && It->GetPlayerState())
		{
			// Only the party: no stranger on the map (the owner, 18/10).
			const FString Name = It->GetPlayerState()->GetPlayerName();
			if (Owner->GetPartyNames().ContainsByPredicate([&Name](const FString& Member) { return Member.Equals(Name, ESearchCase::IgnoreCase); }))
			{
				Place(It->GetActorLocation(), EMark::Other, 12.f);
			}
		}
	}
	Place(Pawn->GetActorLocation(), EMark::You, 18.f); // last: on top
	for (int32 Index = Used; Index < MarkDots.Num(); ++Index)
	{
		MarkDots[Index]->SetVisibility(ESlateVisibility::Collapsed);
	}
}
