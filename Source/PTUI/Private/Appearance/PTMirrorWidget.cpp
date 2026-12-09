// Copyright TamerOnline. All Rights Reserved.

#include "Appearance/PTMirrorWidget.h"
#include "Appearance/PTAppearanceStudioWidget.h"
#include "Appearance/PTAppearanceComponent.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScaleBox.h"
#include "Components/ScrollBox.h"
#include "Components/Image.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/PointLightComponent.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTAppearanceRules.h"
#include "Appearance/PTAppearanceSettings.h"
#include "Appearance/PTBodyParts.h"
#include "Appearance/PTCharacterCreation.h"
#include "Appearance/PTOutfitDefinition.h"
#include "Common/PTIndexedButton.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Interaction/PTInteractionSettings.h"
#include "Interaction/PTMirrorActor.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

namespace PTMirrorPrivate
{
	const FLinearColor White = PTUIStyle::Hex(0xf1, 0xf3, 0xf8);
	const FLinearColor Soft = PTUIStyle::Hex(0xc7, 0xd2, 0xec);

	FText UiText(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}

	const TCHAR* RowKey(int32 Kind)
	{
		switch (Kind)
		{
		case static_cast<int32>(EPTOutfitSlot::Hat): return TEXT("Mirror.Row.Hat");
		case static_cast<int32>(EPTOutfitSlot::Accessory): return TEXT("Mirror.Row.Glasses");
		case static_cast<int32>(EPTOutfitSlot::Top): return TEXT("Mirror.Row.Top");
		case static_cast<int32>(EPTOutfitSlot::Bottom): return TEXT("Mirror.Row.Bottom");
		case static_cast<int32>(EPTOutfitSlot::Shoes): return TEXT("Mirror.Row.Shoes");
		default: return TEXT("Mirror.Row.Hair");
		}
	}

	/** The dye region a line's colours change (the head's for what is worn on the head). */
	EPTAppearanceRegion RegionOf(int32 Kind)
	{
		return Kind == static_cast<int32>(EPTOutfitSlot::Hat) || Kind == static_cast<int32>(EPTOutfitSlot::Accessory)
			? EPTAppearanceRegion::Head : PTCharacterCreation::RegionForSlot(static_cast<EPTOutfitSlot>(Kind));
	}

	const UPTOutfitDefinition* WornIn(const FPTAppearance& Look, EPTOutfitSlot Slot, const UPTAppearanceCatalog& Catalog)
	{
		for (const uint16 Id : Look.Worn)
		{
			const UPTOutfitDefinition* Outfit = Id != 0 ? Catalog.FindOutfit(Id) : nullptr;
			if (Outfit && Outfit->OccupiesSlot(Slot))
			{
				return Outfit;
			}
		}
		return nullptr;
	}

	FButtonStyle ClearButton()
	{
		FSlateBrush None;
		None.DrawAs = ESlateBrushDrawType::NoDrawType;
		FButtonStyle Style;
		Style.SetNormal(None);
		Style.SetHovered(None);
		Style.SetPressed(None);
		Style.SetNormalPadding(FMargin(0.f));
		Style.SetPressedPadding(FMargin(0.f, 1.f, 0.f, -1.f));
		return Style;
	}
}

TArray<FPTMirrorRow> UPTMirrorWidget::BuildRows(const UPTAppearanceCatalog& Catalog, const UPTBodyPartCatalog* Parts, uint8 BodyId)
{
	TArray<FPTMirrorRow> Result;
	for (const EPTOutfitSlot Slot : { EPTOutfitSlot::Hat, EPTOutfitSlot::Accessory, EPTOutfitSlot::Top, EPTOutfitSlot::Bottom, EPTOutfitSlot::Shoes })
	{
		FPTMirrorRow Row;
		Row.Kind = static_cast<int32>(Slot);
		if (Slot == EPTOutfitSlot::Hat || Slot == EPTOutfitSlot::Accessory)
		{
			Row.Choices.Add(0); // nothing on the head is a choice too
		}
		for (const UPTOutfitDefinition* Outfit : Catalog.Outfits)
		{
			// What the character owns (PTAppearance::OwnsOutfit: the starter pieces until entitlements) and fits this body.
			if (Outfit && Outfit->OccupiesSlot(Slot) && Outfit->SupportsBody(BodyId) && PTAppearance::OwnsOutfit(nullptr, *Outfit))
			{
				Row.Choices.Add(Outfit->OutfitId);
			}
		}
		if (Row.Choices.Num() > (Row.Choices.Contains(0) ? 1 : 0))
		{
			Result.Add(MoveTemp(Row));
		}
	}
	FPTMirrorRow Hair;
	Hair.Kind = HairRow;
	for (const uint8 Part : PTCharacterCreation::HairParts(Parts, BodyId))
	{
		Hair.Choices.Add(Part);
	}
	if (!Hair.Choices.IsEmpty())
	{
		Result.Add(MoveTemp(Hair));
	}
	return Result;
}

int32 UPTMirrorWidget::CurrentChoice(const FPTAppearance& Look, const FPTMirrorRow& Row, const UPTAppearanceCatalog& Catalog)
{
	if (Row.Kind == HairRow)
	{
		return Row.Choices.IndexOfByKey(static_cast<int32>(Look.Parts[static_cast<int32>(EPTBodyPart::Hair)]));
	}
	const UPTOutfitDefinition* Worn = PTMirrorPrivate::WornIn(Look, static_cast<EPTOutfitSlot>(Row.Kind), Catalog);
	return Row.Choices.IndexOfByKey(Worn ? static_cast<int32>(Worn->OutfitId) : 0);
}

FPTAppearance UPTMirrorWidget::Turn(const FPTAppearance& Look, const FPTMirrorRow& Row, int32 Delta, const UPTAppearanceCatalog& Catalog)
{
	FPTAppearance Result = Look;
	if (Row.Choices.IsEmpty())
	{
		return Result;
	}
	const int32 Current = CurrentChoice(Look, Row, Catalog);
	const int32 Next = ((Current == INDEX_NONE ? (Delta > 0 ? -1 : 0) : Current) + Delta + Row.Choices.Num() * 4) % Row.Choices.Num();
	const int32 Wanted = Row.Choices[Next];
	if (Row.Kind == HairRow)
	{
		Result.Parts[static_cast<int32>(EPTBodyPart::Hair)] = static_cast<uint8>(Wanted);
		return Result;
	}
	const EPTOutfitSlot Slot = static_cast<EPTOutfitSlot>(Row.Kind);
	if (Wanted == 0)
	{
		if (const UPTOutfitDefinition* Worn = PTMirrorPrivate::WornIn(Result, Slot, Catalog))
		{
			PTAppearance::Unwear(Result, Worn->OutfitId);
		}
	}
	else if (const UPTOutfitDefinition* Outfit = Catalog.FindOutfit(static_cast<uint16>(Wanted)))
	{
		PTAppearance::Wear(Result, *Outfit, Catalog);
	}
	// A piece that covered two places (overalls) may have left the other bare: it gets the first piece that fits there.
	for (const EPTOutfitSlot Needed : { EPTOutfitSlot::Top, EPTOutfitSlot::Bottom, EPTOutfitSlot::Shoes })
	{
		if (PTMirrorPrivate::WornIn(Result, Needed, Catalog))
		{
			continue;
		}
		for (const UPTOutfitDefinition* Outfit : Catalog.Outfits)
		{
			bool bFree = Outfit && Outfit->Slots == (1 << static_cast<int32>(Needed)) && Outfit->SupportsBody(Result.BodyId) && PTAppearance::OwnsOutfit(nullptr, *Outfit);
			if (bFree)
			{
				PTAppearance::Wear(Result, *Outfit, Catalog);
				break;
			}
		}
	}
	return Result;
}

void UPTMirrorWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTMirrorWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		OpenHandle = Owner->OnMirrorOpened.AddUObject(this, &ThisClass::Open);
		CloseHandle = Owner->OnPanelShouldClose.AddUObject(this, &ThisClass::HandlePanelShouldClose);
	}
	// -PTMirrorPreview=<seconds>: the mirror opens by itself then, on the first mirror of the map, and turns the hat and
	// the glasses once (a picture with nobody at the keyboard; the changes are real requests, as at a mirror).
	float PreviewSeconds = 0.f;
	if (GetWorld() && FParse::Value(FCommandLine::Get(), TEXT("PTMirrorPreview="), PreviewSeconds) && PreviewSeconds > 0.f)
	{
		bPreview = true; // a picture: far from the mirror, it stays open (the server refuses the changes; the panel shows them)
		FTimerHandle PreviewTimer;
		GetWorld()->GetTimerManager().SetTimer(PreviewTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			for (TActorIterator<APTMirrorActor> It(GetWorld()); It; ++It)
			{
				Open(*It);
				TurnRow(0, 1);
				TurnRow(1, 1);
				break;
			}
		}), PreviewSeconds, false);
	}
}

void UPTMirrorWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnMirrorOpened.Remove(OpenHandle);
		Owner->OnPanelShouldClose.Remove(CloseHandle);
		if (bOpen)
		{
			Owner->PopUiList(this);
			Owner->SetFullScreenUi(this, false);
			Owner->NotifyPanelClosed(this);
		}
	}
	bOpen = false;
	DestroyPreview();
	Super::NativeDestruct();
}

void UPTMirrorWidget::BuildLayout()
{
	using namespace PTMirrorPrivate;
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>();
	WidgetTree->RootWidget = Root;
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(PTUIStyle::Hex(0x0b, 0x0f, 0x1a, 0.96f));
	Root->AddChildToOverlay(Background);
	UScaleBox* Scale = WidgetTree->ConstructWidget<UScaleBox>();
	Scale->SetStretch(EStretch::ScaleToFit);
	Root->AddChildToOverlay(Scale);
	USizeBox* Design = WidgetTree->ConstructWidget<USizeBox>();
	Design->SetWidthOverride(1600.f);
	Design->SetHeightOverride(900.f);
	Scale->SetContent(Design);
	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	Design->SetContent(Canvas);
	const auto Place = [Canvas](UWidget* Widget, FVector2D Position, FVector2D Size)
	{
		UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Widget);
		Slot->SetPosition(Position);
		Slot->SetSize(Size);
	};
	UBorder* MirrorFrame = WidgetTree->ConstructWidget<UBorder>();
	FSlateBrush MirrorBrush = PTUIStyle::Round(PTUIStyle::Hex(200, 220, 255, 0.08f), 30.f, PTUIStyle::Hex(201, 138, 58), 6.f);
	MirrorBrush.OutlineSettings.CornerRadii = FVector4(280.f, 280.f, 30.f, 30.f);
	MirrorFrame->SetBrush(MirrorBrush);
	Place(MirrorFrame, FVector2D(520.f, 60.f), FVector2D(560.f, 760.f));
	UImage* Picture = WidgetTree->ConstructWidget<UImage>();
	PreviewTarget = NewObject<UTextureRenderTarget2D>(this);
	PreviewTarget->RenderTargetFormat = RTF_RGBA16f;
	PreviewTarget->ClearColor = FLinearColor(0.f, 0.f, 0.f, 1.f);
	PreviewTarget->InitAutoFormat(760, 1064);
	if (UMaterialInstanceDynamic* Material = PTUIStyle::MakeMaterial(this, EPTUIMaterial::Capture))
	{
		Material->SetTextureParameterValue(TEXT("Picture"), PreviewTarget);
		Picture->SetBrush(PTUIStyle::MaterialBrush(Material, 380.f));
	}
	Picture->SetDesiredSizeOverride(FVector2D(380.f, 532.f));
	Picture->SetVisibility(ESlateVisibility::HitTestInvisible);
	Place(Picture, FVector2D(610.f, 210.f), FVector2D(380.f, 532.f));
	UScrollBox* PiecesScroll = WidgetTree->ConstructWidget<UScrollBox>();
	Place(PiecesScroll, FVector2D(60.f, 150.f), FVector2D(380.f, 620.f));
	UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>();
	PiecesScroll->AddChild(Page);
	UBorder* ColourFrame = WidgetTree->ConstructWidget<UBorder>();
	ColourFrame->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(9, 14, 30, 0.8f), 22.f, FLinearColor(1.f, 1.f, 1.f, 0.1f), 1.f));
	ColourFrame->SetPadding(FMargin(20.f));
	// Auto-height keeps the card fitted to the catalog's palette.
	UCanvasPanelSlot* PaletteCanvasSlot = Canvas->AddChildToCanvas(ColourFrame);
	PaletteCanvasSlot->SetPosition(FVector2D(1160.f, 150.f));
	PaletteCanvasSlot->SetAutoSize(true);
	USizeBox* ColourWidth = WidgetTree->ConstructWidget<USizeBox>();
	ColourWidth->SetWidthOverride(340.f);
	ColourFrame->SetContent(ColourWidth);
	UVerticalBox* ColourPage = WidgetTree->ConstructWidget<UVerticalBox>();
	ColourWidth->SetContent(ColourPage);
	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Place(TitleRow, FVector2D(520.f, 22.f), FVector2D(560.f, 40.f));
	UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Title->SetText(UiText(TEXT("Mirror.Title")).ToUpper());
	Title->SetJustification(ETextJustify::Center);
	Title->SetColorAndOpacity(FSlateColor(White));
	PTUIStyle::SetFont(Title, EPTFont::Display, 30, TEXT("Bold"));
	if (UHorizontalBoxSlot* TitleSlot = TitleRow->AddChildToHorizontalBox(Title))
	{
		TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TitleSlot->SetVerticalAlignment(VAlign_Center);
	}
	if (UHorizontalBoxSlot* CloseSlot = TitleRow->AddChildToHorizontalBox(PTUIStyle::MakeCloseButton(WidgetTree, CloseIndex,
		FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked))))
	{
		CloseSlot->SetVerticalAlignment(VAlign_Center);
	}
	UTextBlock* Hint = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Hint->SetText(UiText(TEXT("Mirror.Hint")).ToUpper());
	Hint->SetAutoWrapText(true);
	Hint->SetColorAndOpacity(FSlateColor(PTUIStyle::Label()));
	PTUIStyle::SetFont(Hint, EPTFont::Mono, 8, TEXT("Bold"));
	if (UVerticalBoxSlot* HintSlot = Page->AddChildToVerticalBox(Hint))
	{
		HintSlot->SetPadding(FMargin(0.f, 2.f, 0.f, 12.f));
	}
	Lines = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Page->AddChildToVerticalBox(Lines);

	ColourTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	ColourTitle->SetColorAndOpacity(FSlateColor(PTUIStyle::Label()));
	PTUIStyle::SetFont(ColourTitle, EPTFont::Mono, 8, TEXT("Bold"));
	if (UVerticalBoxSlot* ColourSlot = ColourPage->AddChildToVerticalBox(ColourTitle))
	{
		ColourSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 6.f));
	}
	UWrapBox* Palette = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass());
	Palette->SetInnerSlotPadding(FVector2D(27.5, 12.0));
	Palette->SetExplicitWrapSize(true);
	Palette->SetWrapSize(340.f);
	ColourPage->AddChildToVerticalBox(Palette);
	for (int32 Index = 0; Index < MaxColours; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(ColourBase + Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(ClearButton());
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(46.f);
		Box->SetHeightOverride(46.f);
		UBorder* Swatch = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Box->AddChild(Swatch);
		Button->SetContent(Box);
		Palette->AddChildToWrapBox(Button);
		Swatches.Add(Swatch);
	}

	// Save / leave without saving (A / B on the canvas).
	UHorizontalBox* Buttons = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Place(Buttons, FVector2D(1000.f, 808.f), FVector2D(540.f, 56.f));
	for (const int32 Index : { LeaveIndex, SaveIndex })
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(ClearButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		const bool bSave = Index == SaveIndex;
		Frame->SetBrush(PTUIStyle::Round(bSave ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.04f), 12.f, bSave ? FLinearColor::Transparent : FLinearColor(1.f, 1.f, 1.f, 0.2f), 1.f));
		Frame->SetPadding(FMargin(20.f, 14.f));
		Frame->SetHorizontalAlignment(HAlign_Center);
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(UiText(bSave ? TEXT("Mirror.Save") : TEXT("Mirror.Leave")));
		Label->SetColorAndOpacity(FSlateColor(bSave ? PTUIStyle::Ink() : White));
		PTUIStyle::SetFont(Label, EPTFont::Text, 12, TEXT("SemiBold"));
		Frame->SetContent(Label);
		if (UButtonSlot* Content = Cast<UButtonSlot>(Button->SetContent(Frame)))
		{
			Content->SetHorizontalAlignment(HAlign_Fill);
		}
		if (UHorizontalBoxSlot* ButtonSlot = Buttons->AddChildToHorizontalBox(Button))
		{
			ButtonSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			ButtonSlot->SetPadding(FMargin(bSave ? 5.f : 0.f, 0.f, bSave ? 0.f : 5.f, 0.f));
		}
	}
}

void UPTMirrorWidget::Open(APTMirrorActor* InMirror)
{
	using namespace PTMirrorPrivate;
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	const UPTAppearanceSettings* Settings = GetDefault<UPTAppearanceSettings>();
	const UPTAppearanceCatalog* Catalog = Settings->GetCatalog();
	if (!PS || !Catalog || !InMirror)
	{
		return;
	}
	BuildPreview();
	Mirror = InMirror;
	Original = PS->GetAppearance();
	Draft = Original;
	Rows = BuildRows(*Catalog, Settings->GetBodyParts(), Draft.BodyId);
	Selected = 0;

	// The lines: label, ‹ name ›; a click on the name chooses the line for the colours.
	Lines->ClearChildren();
	LineFrames.Reset();
	LineNames.Reset();
	LineLabels.Reset();
	for (int32 RowIndex = 0; RowIndex < Rows.Num(); ++RowIndex)
	{
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetPadding(FMargin(10.f));
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Frame->SetContent(Row);
		const auto Arrow = [this, Row, RowIndex](const TCHAR* Key, int32 Offset)
		{
			UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
			Button->Setup(RowIndex * 10 + Offset, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
			Button->SetStyle(ClearButton());
			UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Text->SetText(UiText(Key));
			Text->SetColorAndOpacity(FSlateColor(White));
			PTUIStyle::SetFont(Text, EPTFont::Display, 18, TEXT("Bold"));

			Text->SetJustification(ETextJustify::Center);
			USizeBox* ArrowSize = WidgetTree->ConstructWidget<USizeBox>();
			ArrowSize->SetWidthOverride(40.f);
			ArrowSize->SetHeightOverride(40.f);
			UBorder* ArrowFrame = WidgetTree->ConstructWidget<UBorder>();
			ArrowFrame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.07f), 12.f));
			ArrowFrame->SetVerticalAlignment(VAlign_Center);
			ArrowFrame->SetContent(Text);
			ArrowSize->SetContent(ArrowFrame);
			Button->SetContent(ArrowSize);
			if (UHorizontalBoxSlot* ArrowSlot = Row->AddChildToHorizontalBox(Button))
			{
				ArrowSlot->SetVerticalAlignment(VAlign_Center);
				ArrowSlot->SetPadding(FMargin(4.f, 0.f));
			}
		};
		Arrow(TEXT("Mirror.Previous"), 0);
		UPTIndexedButton* Middle = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Middle->Setup(RowIndex * 10 + 2, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Middle->SetStyle(ClearButton());
		UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(UiText(RowKey(Rows[RowIndex].Kind)).ToUpper());
		Label->SetJustification(ETextJustify::Center);
		Label->SetColorAndOpacity(FSlateColor(PTUIStyle::Label()));
		PTUIStyle::SetFont(Label, EPTFont::Mono, 8, TEXT("Bold"));
		Texts->AddChildToVerticalBox(Label);
		UTextBlock* Name = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Name->SetColorAndOpacity(FSlateColor(White));
		Name->SetAutoWrapText(true);
		Name->SetJustification(ETextJustify::Center);
		PTUIStyle::SetFont(Name, EPTFont::Text, 12, TEXT("Bold"));
		Texts->AddChildToVerticalBox(Name);
		if (UButtonSlot* Content = Cast<UButtonSlot>(Middle->SetContent(Texts)))
		{
			Content->SetHorizontalAlignment(HAlign_Center);
		}
		if (UHorizontalBoxSlot* MiddleSlot = Row->AddChildToHorizontalBox(Middle))
		{
			MiddleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
		Arrow(TEXT("Mirror.Next"), 1);
		if (UVerticalBoxSlot* LineSlot = Lines->AddChildToVerticalBox(Frame))
		{
			LineSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
		}
		LineFrames.Add(Frame);
		LineNames.Add(Name);
		LineLabels.Add(Label);
	}

	if (!bOpen)
	{
		bOpen = true;
		SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		Owner->SetFullScreenUi(this, true);
		Owner->NotifyPanelOpened(this, TEXT("Full"));
		FPTUiListHandler Handler;
		Handler.Move = [this](int32 Delta) { Selected = Rows.Num() > 0 ? FMath::Clamp(Selected + Delta, 0, Rows.Num() - 1) : 0; Refresh(); };
		Handler.Side = [this](int32 Delta) { TurnRow(Selected, Delta); };
		Handler.Page = [this](int32 Delta) { StepColour(Delta); };
		Handler.Activate = [this]() { Close(true); };
		Owner->PushUiList(this, MoveTemp(Handler));
		// Walking away from the mirror closes it, keeping what was chosen (the server saw every change already).
		FTimerHandle AwayTimer;
		GetWorld()->GetTimerManager().SetTimer(AwayTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			const APawn* Body = GetOwningPlayerPawn();
			const float Reach = GetDefault<UPTInteractionSettings>()->DialogueActionDistance;
			if (bOpen && !bPreview && (!Mirror.IsValid() || !Body || FVector::Dist2D(Body->GetActorLocation(), Mirror->GetActorLocation()) > Reach))
			{
				Close(true);
			}
		}), 0.5f, true);
	}
	Refresh();
}

void UPTMirrorWidget::Close(bool bKeep)
{
	if (!bOpen)
	{
		return;
	}
	if (!bKeep && Draft != Original)
	{
		Draft = Original;
		Send(); // leaving without saving: the look it opened with
	}
	bOpen = false;
	DestroyPreview();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->PopUiList(this);
		Owner->SetFullScreenUi(this, false);
		Owner->NotifyPanelClosed(this);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}
}

void UPTMirrorWidget::HandlePanelShouldClose(const UObject* Panel)
{
	if (Panel == this)
	{
		Close(true);
	}
}

void UPTMirrorWidget::HandleClicked(int32 Index)
{
	if (Index == SaveIndex || Index == CloseIndex)
	{
		Close(true);
		return;
	}
	if (Index == LeaveIndex)
	{
		Close(false);
		return;
	}
	if (Index >= ColourBase)
	{
		int32 Current = INDEX_NONE;
		RowColours(Current);
		StepColour(Index - ColourBase - Current);
		return;
	}
	const int32 RowIndex = Index / 10;
	Selected = Rows.IsValidIndex(RowIndex) ? RowIndex : Selected;
	if (Index % 10 < 2)
	{
		TurnRow(RowIndex, Index % 10 == 0 ? -1 : 1);
		return;
	}
	Refresh();
}

void UPTMirrorWidget::Send()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()); Owner && Mirror.IsValid())
	{
		Owner->ServerMirrorLook(Mirror.Get(), Draft);
	}
}

void UPTMirrorWidget::TurnRow(int32 RowIndex, int32 Delta)
{
	const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog();
	if (!Catalog || !Rows.IsValidIndex(RowIndex))
	{
		return;
	}
	Selected = RowIndex;
	Draft = Turn(Draft, Rows[RowIndex], Delta, *Catalog);
	Send();
	Refresh();
}

TArray<FLinearColor> UPTMirrorWidget::RowColours(int32& OutCurrent) const
{
	OutCurrent = INDEX_NONE;
	TArray<FLinearColor> Colours;
	const UPTAppearanceSettings* Settings = GetDefault<UPTAppearanceSettings>();
	const UPTAppearanceCatalog* Catalog = Settings->GetCatalog();
	if (!Catalog || !Rows.IsValidIndex(Selected))
	{
		return Colours;
	}
	if (Rows[Selected].Kind == HairRow)
	{
		const UPTBodyPartCatalog* Parts = Settings->GetBodyParts();
		if (Parts)
		{
			Colours = Parts->HairPalette;
			OutCurrent = Draft.HairColor;
		}
	}
	else
	{
		// The creation screen's choice of colours: spread over the whole palette, the region's own first.
		const EPTAppearanceRegion Region = PTMirrorPrivate::RegionOf(Rows[Selected].Kind);
		const TArray<uint8> Shown = PTCharacterCreation::ShownColours(*Catalog, Region, MaxColours);
		for (const uint8 Index : Shown)
		{
			Colours.Add(Catalog->DyePalette.IsValidIndex(Index) ? Catalog->DyePalette[Index] : FLinearColor::Black);
		}
		OutCurrent = Shown.IndexOfByKey(Draft.Dye[static_cast<int32>(Region)]);
	}
	if (Colours.Num() > MaxColours)
	{
		Colours.SetNum(MaxColours);
	}
	return Colours;
}

void UPTMirrorWidget::StepColour(int32 Delta)
{
	int32 Current = INDEX_NONE;
	const TArray<FLinearColor> Colours = RowColours(Current);
	if (Colours.IsEmpty() || Delta == 0)
	{
		return;
	}
	const int32 Next = ((FMath::Max(Current, 0) + Delta) % Colours.Num() + Colours.Num()) % Colours.Num();
	if (Rows[Selected].Kind == HairRow)
	{
		Draft.HairColor = static_cast<uint8>(Next);
	}
	else if (const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog())
	{
		const EPTAppearanceRegion Region = PTMirrorPrivate::RegionOf(Rows[Selected].Kind);
		const TArray<uint8> Shown = PTCharacterCreation::ShownColours(*Catalog, Region, MaxColours);
		Draft.Dye[static_cast<int32>(Region)] = Shown.IsValidIndex(Next) ? Shown[Next] : Draft.Dye[static_cast<int32>(Region)];
	}
	Send();
	Refresh();
}

void UPTMirrorWidget::Refresh()
{
	using namespace PTMirrorPrivate;
	const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog();
	if (!Catalog)
	{
		return;
	}
	if (PreviewModel)
	{
		PreviewModel->Appearance->SetLocalAppearance(Draft);
	}
	for (int32 RowIndex = 0; RowIndex < Rows.Num() && RowIndex < LineNames.Num(); ++RowIndex)
	{
		const FPTMirrorRow& Row = Rows[RowIndex];
		const int32 Choice = CurrentChoice(Draft, Row, *Catalog);
		FText Name = UiText(TEXT("Mirror.Nothing"));
		if (Row.Kind == HairRow)
		{
			Name = FText::Format(UiText(TEXT("Mirror.HairStyle")), FText::AsNumber(FMath::Max(Choice, 0) + 1));
		}
		else if (const UPTOutfitDefinition* Outfit = Row.Choices.IsValidIndex(Choice) && Row.Choices[Choice] != 0 ? Catalog->FindOutfit(static_cast<uint16>(Row.Choices[Choice])) : nullptr)
		{
			Name = Outfit->DisplayName.IsEmpty() ? FText::AsNumber(Outfit->OutfitId) : Outfit->DisplayName;
		}
		LineNames[RowIndex]->SetText(Name);
		const bool bChosen = RowIndex == Selected;
		LineFrames[RowIndex]->SetBrush(PTUIStyle::Round(bChosen ? PTUIStyle::Gold(0.1f) : PTUIStyle::Hex(9, 14, 30, 0.7f), 16.f,
			bChosen ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.07f), 1.f));
	}
	int32 Current = INDEX_NONE;
	const TArray<FLinearColor> Colours = RowColours(Current);
	ColourTitle->SetText(FText::Format(UiText(TEXT("Mirror.Colour")), Rows.IsValidIndex(Selected) ? UiText(RowKey(Rows[Selected].Kind)) : FText::GetEmpty()).ToUpper());
	for (int32 Index = 0; Index < Swatches.Num(); ++Index)
	{
		const bool bShown = Colours.IsValidIndex(Index);
		Swatches[Index]->GetParent()->GetParent()->SetVisibility(bShown ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bShown)
		{
			Swatches[Index]->SetBrush(PTUIStyle::Round(Colours[Index], 23.f, Index == Current ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.15f), Index == Current ? 3.f : 1.f));
		}
	}
}

void UPTMirrorWidget::BuildPreview()
{
	UWorld* World = GetWorld();
	if (!World || PreviewModel || !PreviewTarget)
	{
		return;
	}
	// Presentation only, using the same trainer and transparent capture as character creation.
	const FVector Origin(0.f, 0.f, 32000.f);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	PreviewModel = World->SpawnActor<APTAppearancePreviewActor>(Origin, FRotator::ZeroRotator, Params);
	PreviewCapture = World->SpawnActor<ASceneCapture2D>(Origin + FVector(430.f, 0.f, 0.f), FRotator(0.f, 180.f, 0.f), Params);
	if (!PreviewModel || !PreviewCapture)
	{
		DestroyPreview();
		return;
	}
	PreviewModel->GetCharacterMovement()->DisableMovement();
	USceneCaptureComponent2D* Camera = PreviewCapture->GetCaptureComponent2D();
	Camera->TextureTarget = PreviewTarget;
	Camera->CaptureSource = ESceneCaptureSource::SCS_SceneColorHDR;
	Camera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Camera->ShowOnlyActors = { PreviewModel };
	Camera->FOVAngle = 20.f;
	Camera->bCaptureEveryFrame = true;
	Camera->ShowFlags.SetAtmosphere(false);
	Camera->ShowFlags.SetFog(false);
	for (const FVector& Offset : { FVector(300.f, -220.f, 160.f), FVector(260.f, 260.f, 20.f) })
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(PreviewCapture);
		Light->SetupAttachment(PreviewCapture->GetRootComponent());
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensityUnits(ELightUnits::Unitless);
		Light->SetIntensity(6000.f);
		Light->SetAttenuationRadius(1500.f);
		Light->SetCastShadows(false);
		Light->RegisterComponent();
		Light->SetWorldLocation(Origin + Offset);
	}
}

void UPTMirrorWidget::DestroyPreview()
{
	if (PreviewCapture)
	{
		PreviewCapture->Destroy();
		PreviewCapture = nullptr;
	}
	if (PreviewModel)
	{
		PreviewModel->Destroy();
		PreviewModel = nullptr;
	}
}
