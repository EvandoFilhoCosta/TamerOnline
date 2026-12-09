// Copyright TamerOnline. All Rights Reserved.

#include "Online/PTLoadingWidget.h"
#include "Appearance/PTAppearanceComponent.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"
#include "Styling/SlateTypes.h"
#include "UObject/UObjectIterator.h"

namespace PTLoadingPrivate
{
	bool bTravelPending = false;

	FText Text(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}
}

void UPTLoadingWidget::BeginTravel(UObject* WorldContext)
{
	PTLoadingPrivate::bTravelPending = true;
	const UWorld* WantedWorld = WorldContext ? WorldContext->GetWorld() : nullptr;
	for (TObjectIterator<UPTLoadingWidget> It; It; ++It)
	{
		if (!It->HasAnyFlags(RF_ClassDefaultObject) && It->GetWorld() == WantedWorld)
		{
			It->ShowLoading();
		}
	}
}

void UPTLoadingWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTLoadingWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	PreLoadHandle = FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &ThisClass::HandlePreLoadMap);
	if (FParse::Value(FCommandLine::Get(), TEXT("PTLoadingPreview="), PreviewSeconds))
	{
		PreviewSeconds = FMath::Max(PreviewSeconds, 1.f);
		ShowLoading();
	}
	else if (PTLoadingPrivate::bTravelPending)
	{
		ShowLoading();
	}
}

void UPTLoadingWidget::NativeDestruct()
{
	FCoreUObjectDelegates::PreLoadMap.Remove(PreLoadHandle);
	Super::NativeDestruct();
}

void UPTLoadingWidget::HandlePreLoadMap(const FString& MapName)
{
	PTLoadingPrivate::bTravelPending = true;
	ShowLoading();
}

void UPTLoadingWidget::ShowLoading()
{
	Elapsed = 0.f;
	ShownPercent = 0.f;
	Fade = 1.f;
	bFading = false;
	bVisibleLoading = true;
	SetRenderOpacity(1.f);
	SetVisibility(ESlateVisibility::Visible);
	const int32 Tip = static_cast<int32>(GetTypeHash(FDateTime::Now().GetTicks()) % 6u) + 1;
	TipText->SetText(PTLoadingPrivate::Text(*FString::Printf(TEXT("Loading.Tip.%d"), Tip)));
}

bool UPTLoadingWidget::IsPlayerReady() const
{
	const APlayerController* Controller = GetOwningPlayer();
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	if (!Pawn)
	{
		return false;
	}
	const UPTAppearanceComponent* Appearance = Pawn->FindComponentByClass<UPTAppearanceComponent>();
	return !Appearance || Appearance->HasAppliedLook();
}

void UPTLoadingWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bVisibleLoading)
	{
		return;
	}
	Elapsed += InDeltaTime;
	const bool bPreviewDone = PreviewSeconds > 0.f && Elapsed >= PreviewSeconds;
	const bool bReady = PreviewSeconds <= 0.f && IsPlayerReady();
	const float Target = (bReady || bPreviewDone) ? 1.f : FMath::Min(0.92f, 0.08f + Elapsed * 0.11f);
	ShownPercent = FMath::Max(ShownPercent, Target);
	Progress->SetPercent(ShownPercent);
	FFormatNamedArguments Args;
	Args.Add(TEXT("Percent"), FText::AsNumber(FMath::RoundToInt(ShownPercent * 100.f)));
	ProgressText->SetText(FText::Format(PTLoadingPrivate::Text(TEXT("Loading.Progress")), Args));
	if ((bReady || bPreviewDone) && !bFading)
	{
		bFading = true;
		PTLoadingPrivate::bTravelPending = false;
	}
	if (bFading)
	{
		Fade = FMath::Max(0.f, Fade - InDeltaTime / 0.45f);
		SetRenderOpacity(Fade);
		if (Fade <= 0.f)
		{
			bVisibleLoading = false;
			SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UPTLoadingWidget::BuildLayout()
{
	using namespace PTLoadingPrivate;
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	UBorder* Sky = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Sky"));
	Sky->SetBrushColor(PTUIStyle::Hex(0x19, 0x47, 0x63));
	if (UOverlaySlot* SkySlot = Root->AddChildToOverlay(Sky))
	{
		SkySlot->SetHorizontalAlignment(HAlign_Fill);
		SkySlot->SetVerticalAlignment(VAlign_Fill);
	}
	UScaleBox* Scale = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass());
	Scale->SetStretch(EStretch::ScaleToFit);
	if (UOverlaySlot* ScaleSlot = Root->AddChildToOverlay(Scale))
	{
		ScaleSlot->SetHorizontalAlignment(HAlign_Fill);
		ScaleSlot->SetVerticalAlignment(VAlign_Fill);
	}
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(1600.f);
	Size->SetHeightOverride(900.f);
	Scale->AddChild(Size);
	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	Size->AddChild(Canvas);
	const auto Place = [Canvas](UWidget* Widget, FVector2D At, FVector2D WidgetSize)
	{
		UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Widget);
		CanvasSlot->SetPosition(At);
		CanvasSlot->SetSize(WidgetSize);
	};
	const auto MakeText = [this](const FText& Content, EPTFont Font, int32 Points, const FLinearColor& Color, FName Weight = TEXT("SemiBold"))
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Content);
		Block->SetColorAndOpacity(FSlateColor(Color));
		PTUIStyle::SetFont(Block, Font, Points, Weight);
		return Block;
	};

	// Layered rounded silhouettes echo the approved landscape while the eventual region image bank is empty.
	UBorder* Far = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Far->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x42, 0x82, 0x70), 180.f));
	Place(Far, FVector2D(-80.f, 390.f), FVector2D(1760.f, 420.f));
	UBorder* Near = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Near->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x24, 0x4f, 0x30), 120.f));
	Place(Near, FVector2D(-100.f, 610.f), FVector2D(1800.f, 360.f));
	UBorder* Shade = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Shade->SetBrushColor(PTUIStyle::Hex(0x06, 0x09, 0x12, 0.48f));
	Place(Shade, FVector2D(0.f, 590.f), FVector2D(1600.f, 310.f));

	UVerticalBox* Brand = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Place(Brand, FVector2D(70.f, 58.f), FVector2D(420.f, 90.f));
	Brand->AddChildToVerticalBox(MakeText(Text(TEXT("Login.Brand")).ToUpper(), EPTFont::Display, 30, FLinearColor::White, TEXT("Bold")));
	Brand->AddChildToVerticalBox(MakeText(Text(TEXT("Loading.Server")), EPTFont::Mono, 8, PTUIStyle::Hex(0xc7, 0xd2, 0xec), TEXT("Bold")));

	UVerticalBox* PlaceText = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Place(PlaceText, FVector2D(70.f, 615.f), FVector2D(620.f, 150.f));
	PlaceText->AddChildToVerticalBox(MakeText(Text(TEXT("Loading.Kind")).ToUpper(), EPTFont::Mono, 8, PTUIStyle::Gold(), TEXT("Bold")));
	PlaceText->AddChildToVerticalBox(MakeText(Text(TEXT("Loading.Place")).ToUpper(), EPTFont::Display, 56, FLinearColor::White, TEXT("Bold")));
	PlaceText->AddChildToVerticalBox(MakeText(Text(TEXT("Loading.Sub")), EPTFont::Text, 12, PTUIStyle::Hex(0xdb, 0xe1, 0xee), TEXT("Regular")));

	UBorder* TipCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	TipCard->SetBrush(PTUIStyle::GlassPanel(18.f, PTUIStyle::Cyan(0.3f)));
	TipCard->SetPadding(FMargin(20.f, 16.f));
	Place(TipCard, FVector2D(1010.f, 610.f), FVector2D(520.f, 122.f));
	UVerticalBox* TipLines = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	TipCard->SetContent(TipLines);
	TipLines->AddChildToVerticalBox(MakeText(Text(TEXT("Loading.Tip.Label")).ToUpper(), EPTFont::Mono, 8, PTUIStyle::Cyan(), TEXT("Bold")));
	TipText = MakeText(FText::GetEmpty(), EPTFont::Text, 12, PTUIStyle::Hex(0xdb, 0xe1, 0xee), TEXT("Regular"));
	TipText->SetAutoWrapText(true);
	if (UVerticalBoxSlot* TipSlot = TipLines->AddChildToVerticalBox(TipText)) TipSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));

	Progress = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
	FProgressBarStyle BarStyle;
	BarStyle.SetBackgroundImage(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.12f), 5.f));
	BarStyle.SetFillImage(PTUIStyle::Round(FLinearColor::White, 5.f));
	Progress->SetWidgetStyle(BarStyle);
	Progress->SetFillColorAndOpacity(PTUIStyle::Cyan());
	Place(Progress, FVector2D(70.f, 798.f), FVector2D(1460.f, 10.f));
	ProgressText = MakeText(FText::GetEmpty(), EPTFont::Mono, 8, FLinearColor::White, TEXT("Bold"));
	Place(ProgressText, FVector2D(70.f, 822.f), FVector2D(500.f, 28.f));
}
