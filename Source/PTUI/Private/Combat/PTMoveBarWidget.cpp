// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTMoveBarWidget.h"
#include "Input/PTInputConfig.h"
#include "Abilities/PTGA_Move.h"
#include "Attributes/PTManaSet.h"
#include "Attributes/PTVitalSet.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTCombatLibrary.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureTypes.h"
#include "Creatures/PTMoveData.h"
#include "Creatures/PTMoveUpgrades.h"
#include "Creatures/PTSpeciesData.h"
#include "Framework/PTHudSettings.h"
#include "Framework/PTPlayerController.h"
#include "PTGameplayTags.h"
#include "PTUI.h"
#include "Targeting/PTTargetSelectionComponent.h"
#include "AbilitySystemComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Common/PTIndexedButton.h"
#include "Creatures/PTCreatureArt.h"
#include "Creatures/PTMoveUpgrades.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTItemDragOperation.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Combat/PTCombatSettings.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "EngineUtils.h"
#include "TimerManager.h"

namespace PTMoveBarPrivate
{
	// The numbers of screen 2.1 (docs/UI/telas/Main.dc.html).
	constexpr float SlotSize = 60.f;
	constexpr float SlotGap = 10.f;
	constexpr float SlotRadius = 16.f;
	constexpr float BarHeight = 92.f;
	constexpr float BarRadius = 28.f;
	constexpr float OrbSize = 150.f;
	constexpr float OrbSpace = 196.f;
	constexpr float BlockWidth = 640.f;
	constexpr float BlockHeight = 268.f;
	constexpr float QuickSize = 38.f;

	FLinearColor TypeColor(const FGameplayTag& Type)
	{
		const FColor* Color = GetDefault<UPTCombatSettings>()->TypeColors.Find(Type);
		return Color ? FLinearColor::FromSRGBColor(*Color) : PTUIStyle::Cyan();
	}
}

FText UPTMoveBarWidget::FormatDetail(float ManaCost, float CooldownLeft)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Cost"), FText::AsNumber(FMath::RoundToInt(ManaCost)));
	if (CooldownLeft > 0.f)
	{
		FNumberFormattingOptions OneDecimal;
		OneDecimal.MinimumFractionalDigits = 1;
		OneDecimal.MaximumFractionalDigits = 1;
		Args.Add(TEXT("Seconds"), FText::AsNumber(CooldownLeft, &OneDecimal));
		return FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("MoveBar.DetailCooldown")), Args);
	}
	return FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("MoveBar.Detail")), Args);
}

FText UPTMoveBarWidget::FormatCooldown(float SecondsLeft)
{
	if (SecondsLeft >= 10.f)
	{
		return FText::AsNumber(FMath::CeilToInt(SecondsLeft));
	}
	FNumberFormattingOptions OneDecimal;
	OneDecimal.MinimumFractionalDigits = 1;
	OneDecimal.MaximumFractionalDigits = 1;
	return FText::AsNumber(FMath::Max(SecondsLeft, 0.f), &OneDecimal);
}

int32 UPTMoveBarWidget::LitSegments(float Fraction, int32 Num)
{
	return Fraction <= 0.f ? 0 : FMath::Clamp(FMath::CeilToInt32(FMath::Min(Fraction, 1.f) * Num), 1, Num);
}

FString UPTMoveBarWidget::KeyLabel(int32 SlotIndex, bool bGamepad, const TArray<FString>& PadLabels)
{
	return bGamepad && PadLabels.IsValidIndex(SlotIndex) ? PadLabels[SlotIndex] : FString::FromInt(SlotIndex + 1);
}

FText UPTMoveBarWidget::FormatVital(float Current, float Max)
{
	const int32 Top = FMath::Max(FMath::RoundToInt(Max), 0);
	FFormatNamedArguments Args;
	Args.Add(TEXT("Current"), FText::AsNumber(FMath::Clamp(FMath::RoundToInt(Current), 0, Top)));
	Args.Add(TEXT("Max"), FText::AsNumber(Top));
	return FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("MoveBar.Vital")), Args);
}

float UPTMoveBarWidget::ArcAngle(int32 Index, int32 Num, bool bLeftHalf)
{
	const float Step = 180.f / FMath::Max(Num, 1);
	const float FromBottom = (Index + 0.5f) * Step;
	return bLeftHalf ? 180.f + FromBottom : 180.f - FromBottom;
}

float UPTMoveBarWidget::SlotDrop(int32 SlotIndex, int32 NumSlots)
{
	// Screen 2.1: 14, 6 and 0 px from the outside in, on both sides.
	static const float Drops[] = { 14.f, 6.f, 0.f };
	const int32 PerSide = SlotsPerSide(NumSlots);
	const int32 FromOutside = SlotIndex < PerSide ? SlotIndex : NumSlots - 1 - SlotIndex;
	return FromOutside >= 0 && FromOutside < UE_ARRAY_COUNT(Drops) ? Drops[FromOutside] : 0.f;
}

void UPTMoveBarWidget::HandleSwap(int32 /*Index*/)
{
	bOrbShowsTrainer = !bOrbShowsTrainer;
	Refresh();
}

void UPTMoveBarWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

USizeBox* UPTMoveBarWidget::BuildSlot(int32 SlotIndex, bool bFixed)
{
	using namespace PTMoveBarPrivate;
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(SlotSize);
	Size->SetHeightOverride(SlotSize);
	UOverlay* Layers = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	Size->SetContent(Layers);

	// The body of the slot; slot 1 (the fixed basic attack) has the gold edge.
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Panel->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x13, 0x1b, 0x34, 0.96f), SlotRadius, bFixed ? PTUIStyle::Gold(0.7f) : FLinearColor(1.f, 1.f, 1.f, 0.1f), 1.f));
	if (UOverlaySlot* PanelSlot = Layers->AddChildToOverlay(Panel))
	{
		PanelSlot->SetHorizontalAlignment(HAlign_Fill);
		PanelSlot->SetVerticalAlignment(VAlign_Fill);
	}
	// The move's type: its icon in the middle and its colour as the stripe at the foot.
	UImage* Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	Icon->SetDesiredSizeOverride(FVector2D(30.f, 30.f));
	Icon->SetVisibility(ESlateVisibility::Collapsed);
	if (UOverlaySlot* IconSlot = Layers->AddChildToOverlay(Icon))
	{
		IconSlot->SetHorizontalAlignment(HAlign_Center);
		IconSlot->SetVerticalAlignment(VAlign_Center);
	}
	USizeBox* StripeSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	StripeSize->SetHeightOverride(3.f);
	UBorder* Stripe = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Stripe->SetBrush(PTUIStyle::Round(PTUIStyle::Cyan(), 2.f));
	StripeSize->SetContent(Stripe);
	if (UOverlaySlot* StripeSlot = Layers->AddChildToOverlay(StripeSize))
	{
		StripeSlot->SetHorizontalAlignment(HAlign_Fill);
		StripeSlot->SetVerticalAlignment(VAlign_Bottom);
		StripeSlot->SetPadding(FMargin(12.f, 0.f, 12.f, 2.f));
	}
	// The cost, at the foot on the right.
	UTextBlock* Cost = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Cost->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0x9c, 0xc8, 0xff)));
	PTUIStyle::SetFont(Cost, EPTFont::Mono, PTUIStyle::Small, TEXT("Bold"));
	if (UOverlaySlot* CostSlot = Layers->AddChildToOverlay(Cost))
	{
		CostSlot->SetHorizontalAlignment(HAlign_Right);
		CostSlot->SetVerticalAlignment(VAlign_Bottom);
		CostSlot->SetPadding(FMargin(0.f, 0.f, 6.f, 6.f));
	}
	// The cover while it cools down, with the seconds.
	UBorder* Cover = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Cover->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x05, 0x08, 0x12, 0.78f), SlotRadius));
	UMaterialInstanceDynamic* Wedge = PTUIStyle::MakeMaterial(this, EPTUIMaterial::Radial);
	if (Wedge)
	{
		// The canvas's "pizza": dark over the part of the cooldown that is left, clockwise from the top.
		Wedge->SetScalarParameterValue(TEXT("Inner"), 0.f);
		Wedge->SetScalarParameterValue(TEXT("Outer"), 1.f);
		Wedge->SetScalarParameterValue(TEXT("Corner"), SlotRadius / SlotSize);
		Wedge->SetVectorParameterValue(TEXT("Tint"), PTUIStyle::Hex(0x05, 0x08, 0x12, 0.75f));
		Cover->SetBrush(PTUIStyle::MaterialBrush(Wedge, SlotSize));
	}
	CooldownMaterials.Add(Wedge);
	Cover->SetHorizontalAlignment(HAlign_Center);
	Cover->SetVerticalAlignment(VAlign_Center);
	UTextBlock* Seconds = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Seconds->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	PTUIStyle::SetFont(Seconds, EPTFont::Display, 18, TEXT("SemiBold"));
	Cover->SetContent(Seconds);
	Cover->SetVisibility(ESlateVisibility::Collapsed);
	if (UOverlaySlot* CoverSlot = Layers->AddChildToOverlay(Cover))
	{
		CoverSlot->SetHorizontalAlignment(HAlign_Fill);
		CoverSlot->SetVerticalAlignment(VAlign_Fill);
	}
	// The key, on the top left corner (the keyboard's number; the gamepad's letters come with the button icons).
	UBorder* KeyBadge = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	KeyBadge->SetBrush(PTUIStyle::Round(PTUIStyle::Ink(), 6.f, bFixed ? PTUIStyle::Gold() : PTUIStyle::Hex(0x3c, 0x4b, 0x74), 1.f));
	KeyBadge->SetPadding(FMargin(5.f, 0.f));
	UTextBlock* Key = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Key->SetText(FText::AsNumber(SlotIndex + 1));
	Key->SetColorAndOpacity(FSlateColor(bFixed ? PTUIStyle::Gold() : PTUIStyle::Hex(0xe8, 0xee, 0xfc)));
	PTUIStyle::SetFont(Key, EPTFont::Mono, PTUIStyle::Small, TEXT("Bold"));
	KeyBadge->SetContent(Key);
	if (UOverlaySlot* KeySlot = Layers->AddChildToOverlay(KeyBadge))
	{
		KeySlot->SetHorizontalAlignment(HAlign_Left);
		KeySlot->SetVerticalAlignment(VAlign_Top);
		KeySlot->SetPadding(FMargin(-5.f, -6.f, 0.f, 0.f));
	}
	// The basic attack can't be changed: a small gold lock mark on the top right corner.
	if (bFixed)
	{
		USizeBox* LockSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		LockSize->SetWidthOverride(16.f);
		LockSize->SetHeightOverride(16.f);
		UBorder* Lock = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Lock->SetBrush(PTUIStyle::Round(PTUIStyle::Ink(), 8.f, PTUIStyle::Hex(0x3c, 0x4b, 0x74), 1.f));
		Lock->SetPadding(FMargin(4.f, 5.f, 4.f, 3.f));
		if (UTexture2D* LockIcon = PTUIStyle::LineIcon(EPTUIIcon::Lock))
		{
			// The padlock of the canvas.
			Lock->SetPadding(FMargin(3.f));
			UImage* LockImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			LockImage->SetBrushFromTexture(LockIcon, /*bMatchSize*/ false);
			LockImage->SetDesiredSizeOverride(FVector2D(10.f, 10.f));
			LockImage->SetColorAndOpacity(PTUIStyle::Gold());
			Lock->SetContent(LockImage);
		}
		else
		{
			UBorder* LockBody = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			LockBody->SetBrush(PTUIStyle::Round(PTUIStyle::Gold(), 2.f));
			Lock->SetContent(LockBody);
		}
		LockSize->SetContent(Lock);
		if (UOverlaySlot* LockSlot = Layers->AddChildToOverlay(LockSize))
		{
			LockSlot->SetHorizontalAlignment(HAlign_Right);
			LockSlot->SetVerticalAlignment(VAlign_Top);
			LockSlot->SetPadding(FMargin(0.f, -5.f, -5.f, 0.f));
		}
	}
	UTextBlock* Plus = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Plus->SetText(FText::FromStringTable(PTUIStringTables::UI, TEXT("MoveBar.Plus")));
	Plus->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0x56, 0x64, 0x8a)));
	PTUIStyle::SetFont(Plus, EPTFont::Display, 24, TEXT("SemiBold"));
	Plus->SetVisibility(ESlateVisibility::Collapsed);
	if (UOverlaySlot* PlusSlot = Layers->AddChildToOverlay(Plus))
	{
		PlusSlot->SetHorizontalAlignment(HAlign_Center);
		PlusSlot->SetVerticalAlignment(VAlign_Center);
	}
	SlotPlus.Add(Plus);
	SlotKeys.Add(Key);
	SlotPanels.Add(Panel);
	SlotIcons.Add(Icon);
	SlotStripes.Add(Stripe);
	SlotCosts.Add(Cost);
	SlotCovers.Add(Cover);
	SlotSeconds.Add(Seconds);
	SlotRoots.Add(Size);
	return Size;
}

void UPTMoveBarWidget::BuildLayout()
{
	using namespace PTMoveBarPrivate;
	// A native widget gets an empty tree in Initialize(); fill it before it is first built into Slate.
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;

	// The block of screen 2.1 (640 x 268, 18 px above the foot): the glass strip, three moves on each side of the orb
	// coming down in an arc, the orb in the middle, the quick items under it.
	const int32 NumSlots = UPTMoveUpgradeSettings::NumEquippedSlots();
	const int32 PerSide = SlotsPerSide(NumSlots);
	USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Bar"));
	BarSize->SetWidthOverride(BlockWidth);
	BarSize->SetHeightOverride(BlockHeight);
	BarSize->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (UOverlaySlot* BarSlot = Root->AddChildToOverlay(BarSize))
	{
		BarSlot->SetHorizontalAlignment(HAlign_Center);
		BarSlot->SetVerticalAlignment(VAlign_Bottom);
		BarSlot->SetPadding(FMargin(0.f, 0.f, 0.f, BottomOffset));
	}
	UOverlay* Bar = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	Bar->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	BarSize->SetContent(Bar);

	USizeBox* GlassSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	GlassSize->SetHeightOverride(BarHeight);
	GlassSize->SetVisibility(ESlateVisibility::HitTestInvisible);
	UBorder* Glass = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Glass->SetBrush(PTUIStyle::GlassPanel(BarRadius, PTUIStyle::Cyan(0.22f)));
	GlassSize->SetContent(Glass);
	if (UOverlaySlot* GlassSlot = Bar->AddChildToOverlay(GlassSize))
	{
		GlassSlot->SetHorizontalAlignment(HAlign_Fill);
		GlassSlot->SetVerticalAlignment(VAlign_Bottom);
		GlassSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 56.f));
	}
	// The cyan line along the top of the glass.
	USizeBox* LineSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	LineSize->SetHeightOverride(2.f);
	LineSize->SetVisibility(ESlateVisibility::HitTestInvisible);
	UBorder* Line = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Line->SetBrush(PTUIStyle::Round(PTUIStyle::Cyan(0.7f), 1.f));
	LineSize->SetContent(Line);
	if (UOverlaySlot* LineSlot = Bar->AddChildToOverlay(LineSize))
	{
		LineSlot->SetHorizontalAlignment(HAlign_Fill);
		LineSlot->SetVerticalAlignment(VAlign_Bottom);
		LineSlot->SetPadding(FMargin(40.f, 0.f, 40.f, 56.f + BarHeight - 1.f));
	}

	UHorizontalBox* Slots = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Slots"));
	// The slots answer the mouse (NativeOnMouseButtonDown); the gaps between them let a click through to the game.
	Slots->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (UOverlaySlot* SlotsSlot = Bar->AddChildToOverlay(Slots))
	{
		SlotsSlot->SetHorizontalAlignment(HAlign_Center);
		SlotsSlot->SetVerticalAlignment(VAlign_Bottom);
		SlotsSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 72.f));
	}
	const bool bFirstSlotFixed = GetDefault<UPTMoveUpgradeSettings>()->bFirstSlotFixed;
	for (int32 SlotIndex = 0; SlotIndex < NumSlots; ++SlotIndex)
	{
		if (SlotIndex == PerSide)
		{
			USpacer* OrbGap = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
			OrbGap->SetSize(FVector2D(OrbSpace, 1.f));
			Slots->AddChildToHorizontalBox(OrbGap);
		}
		if (UHorizontalBoxSlot* SlotSlot = Slots->AddChildToHorizontalBox(BuildSlot(SlotIndex, bFirstSlotFixed && SlotIndex == 0)))
		{
			const bool bEdge = SlotIndex == PerSide - 1 || SlotIndex == NumSlots - 1;
			const float Drop = SlotDrop(SlotIndex, NumSlots);
			SlotSlot->SetVerticalAlignment(VAlign_Top);
			SlotSlot->SetPadding(FMargin(0.f, Drop, bEdge ? 0.f : SlotGap, 14.f - Drop));
		}
	}

	// The orb: a dark disc, a ring in two halves (health on the left, MP on the right, each emptying over its dim
	// track), the creature's portrait in the middle; under it the name and the two numbers.
	UVerticalBox* Orb = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Orb"));
	Orb->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (UOverlaySlot* OrbSlot = Bar->AddChildToOverlay(Orb))
	{
		OrbSlot->SetHorizontalAlignment(HAlign_Center);
		OrbSlot->SetVerticalAlignment(VAlign_Bottom);
		OrbSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 58.f));
	}
	USizeBox* RingSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	RingSize->SetWidthOverride(OrbSize);
	RingSize->SetHeightOverride(OrbSize);
	RingSize->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	UOverlay* OrbLayers = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	OrbLayers->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	OrbRing = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	OrbRing->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x08, 0x0c, 0x1a, 0.92f), OrbSize / 2.f));
	OrbRing->SetPadding(FMargin(25.f));
	OrbRing->SetVisibility(ESlateVisibility::HitTestInvisible);
	// The glossy sphere of the canvas, as a plain disc; the face (a portrait, or the type's colour and icon) on it.
	UBorder* Sphere = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Sphere->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x1f, 0x8a, 0x4c), 50.f, PTUIStyle::Hex(0x5f, 0xe0, 0x8a, 0.55f), 2.f));
	if (UMaterialInstanceDynamic* Ball = PTUIStyle::MakeMaterial(this, EPTUIMaterial::Sphere))
	{
		Ball->SetVectorParameterValue(TEXT("Tint"), PTUIStyle::Hex(0x3f, 0xc4, 0x72)); // light on top, shadow under
		Sphere->SetBrush(PTUIStyle::MaterialBrush(Ball, 100.f));
	}
	PortraitMaterial = PTUIStyle::MakeMaterial(this, EPTUIMaterial::Circle);
	Sphere->SetHorizontalAlignment(HAlign_Center);
	Sphere->SetVerticalAlignment(VAlign_Center);
	OrbFaceSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	OrbFaceSize->SetWidthOverride(70.f);
	OrbFaceSize->SetHeightOverride(70.f);
	OrbFace = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	OrbFace->SetBrush(PTUIStyle::Round(PTUIStyle::Cyan(), 35.f));
	OrbFace->SetHorizontalAlignment(HAlign_Center);
	OrbFace->SetVerticalAlignment(VAlign_Center);
	OrbIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	OrbIcon->SetDesiredSizeOverride(FVector2D(38.f, 38.f));
	OrbIcon->SetVisibility(ESlateVisibility::Collapsed);
	OrbFace->SetContent(OrbIcon);
	OrbFaceSize->SetContent(OrbFace);
	Sphere->SetContent(OrbFaceSize);
	OrbRing->SetContent(Sphere);
	if (UOverlaySlot* RingLayer = OrbLayers->AddChildToOverlay(OrbRing))
	{
		RingLayer->SetHorizontalAlignment(HAlign_Fill);
		RingLayer->SetVerticalAlignment(VAlign_Fill);
	}
	HealthArcMaterial = PTUIStyle::MakeMaterial(this, EPTUIMaterial::Radial);
	ManaArcMaterial = PTUIStyle::MakeMaterial(this, EPTUIMaterial::Radial);
	for (int32 Half = 0; Half < 2 && HealthArcMaterial && ManaArcMaterial; ++Half)
	{
		// A smooth arc per half, each from the bottom up over its own dim track (the canvas's two strokes).
		UMaterialInstanceDynamic* Arc = Half == 0 ? HealthArcMaterial : ManaArcMaterial;
		Arc->SetScalarParameterValue(TEXT("Start"), 0.5f);
		Arc->SetScalarParameterValue(TEXT("Direction"), Half == 0 ? 1.f : -1.f);
		Arc->SetScalarParameterValue(TEXT("Sweep"), 0.5f);
		Arc->SetScalarParameterValue(TEXT("Inner"), 0.4075f);
		Arc->SetScalarParameterValue(TEXT("Outer"), 0.4525f);
		Arc->SetScalarParameterValue(TEXT("TrackAlpha"), 0.16f);
		Arc->SetVectorParameterValue(TEXT("Tint"), Half == 0 ? PTUIStyle::HealthGreen() : PTUIStyle::ManaBlue());
		UImage* ArcImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		ArcImage->SetBrush(PTUIStyle::MaterialBrush(Arc, OrbSize));
		ArcImage->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (UOverlaySlot* ArcSlot = OrbLayers->AddChildToOverlay(ArcImage))
		{
			ArcSlot->SetHorizontalAlignment(HAlign_Fill);
			ArcSlot->SetVerticalAlignment(VAlign_Fill);
		}
	}
	const float ArcRadius = OrbSize / 2.f - 10.f;
	for (int32 Half = 0; Half < 2 && !(HealthArcMaterial && ManaArcMaterial); ++Half)
	{
		for (int32 Index = 0; Index < NumArcSegments; ++Index)
		{
			const float Angle = ArcAngle(Index, NumArcSegments, Half == 0);
			USizeBox* PieceSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			PieceSize->SetWidthOverride(9.5f);
			PieceSize->SetHeightOverride(7.f);
			PieceSize->SetVisibility(ESlateVisibility::HitTestInvisible);
			UBorder* Piece = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			Piece->SetBrush(PTUIStyle::Round(Half == 0 ? PTUIStyle::HealthGreen() : PTUIStyle::ManaBlue(), 1.f));
			PieceSize->SetContent(Piece);
			PieceSize->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			PieceSize->SetRenderTranslation(FVector2D(ArcRadius * FMath::Sin(FMath::DegreesToRadians(Angle)), -ArcRadius * FMath::Cos(FMath::DegreesToRadians(Angle))));
			PieceSize->SetRenderTransformAngle(Angle);
			if (UOverlaySlot* PieceSlot = OrbLayers->AddChildToOverlay(PieceSize))
			{
				PieceSlot->SetHorizontalAlignment(HAlign_Center);
				PieceSlot->SetVerticalAlignment(VAlign_Center);
			}
			(Half == 0 ? ArcSegments : ManaSegments).Add(Piece);
		}
	}
	// The small button on the orb's corner: the creature or the trainer in the orb.
	USizeBox* SwapSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SwapSize->SetWidthOverride(40.f);
	SwapSize->SetHeightOverride(40.f);
	UPTIndexedButton* Swap = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
	Swap->Setup(0, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleSwap));
	FButtonStyle SwapStyle;
	SwapStyle.SetNormal(PTUIStyle::Round(PTUIStyle::Hex(0x14, 0x1b, 0x2e), 20.f, PTUIStyle::Hex(0xff, 0x9a, 0x5a), 3.f));
	SwapStyle.SetHovered(PTUIStyle::Round(PTUIStyle::Hex(0x1c, 0x26, 0x40), 20.f, PTUIStyle::Gold(), 3.f));
	SwapStyle.SetPressed(PTUIStyle::Round(PTUIStyle::Hex(0x1c, 0x26, 0x40), 20.f, PTUIStyle::Gold(), 3.f));
	SwapStyle.SetNormalPadding(FMargin(0.f));
	SwapStyle.SetPressedPadding(FMargin(0.f));
	Swap->SetStyle(SwapStyle);
	SwapLetter = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	SwapLetter->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xff, 0xd2, 0xb3)));
	SwapLetter->SetJustification(ETextJustify::Center);
	PTUIStyle::SetFont(SwapLetter, EPTFont::Display, 16, TEXT("Bold"));
	UOverlay* SwapLayers = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	SwapIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	SwapIcon->SetDesiredSizeOverride(FVector2D(22.f, 22.f));
	SwapIcon->SetVisibility(ESlateVisibility::Collapsed);
	for (UWidget* Layer : { static_cast<UWidget*>(SwapLetter), static_cast<UWidget*>(SwapIcon) })
	{
		if (UOverlaySlot* LayerSlot = SwapLayers->AddChildToOverlay(Layer))
		{
			LayerSlot->SetHorizontalAlignment(HAlign_Center);
			LayerSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
	Swap->SetContent(SwapLayers);
	SwapSize->SetContent(Swap);
	if (UOverlaySlot* SwapSlot = OrbLayers->AddChildToOverlay(SwapSize))
	{
		SwapSlot->SetHorizontalAlignment(HAlign_Left);
		SwapSlot->SetVerticalAlignment(VAlign_Bottom);
		SwapSlot->SetPadding(FMargin(-4.f, 0.f, 0.f, 2.f));
	}
	RingSize->SetContent(OrbLayers);
	if (UVerticalBoxSlot* RingSlot = Orb->AddChildToVerticalBox(RingSize))
	{
		RingSlot->SetHorizontalAlignment(HAlign_Center);
	}
	OrbName = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	OrbName->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	OrbName->SetJustification(ETextJustify::Center);
	OrbName->SetVisibility(ESlateVisibility::HitTestInvisible);
	PTUIStyle::SetFont(OrbName, EPTFont::Display, 14, TEXT("SemiBold")); // 19 px of the canvas
	if (UVerticalBoxSlot* NameSlot = Orb->AddChildToVerticalBox(OrbName))
	{
		NameSlot->SetHorizontalAlignment(HAlign_Center);
		NameSlot->SetPadding(FMargin(0.f, -6.f, 0.f, 0.f));
	}
	UHorizontalBox* Vitals = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Vitals->SetVisibility(ESlateVisibility::HitTestInvisible);
	OrbHealth = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	OrbHealth->SetColorAndOpacity(FSlateColor(PTUIStyle::HealthGreen()));
	PTUIStyle::SetFont(OrbHealth, EPTFont::Mono, 7, TEXT("Bold")); // 9 px of the canvas
	OrbMana = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	OrbMana->SetColorAndOpacity(FSlateColor(PTUIStyle::ManaBlue()));
	PTUIStyle::SetFont(OrbMana, EPTFont::Mono, 7, TEXT("Bold"));
	Vitals->AddChildToHorizontalBox(OrbHealth);
	if (UHorizontalBoxSlot* ManaSlot = Vitals->AddChildToHorizontalBox(OrbMana))
	{
		ManaSlot->SetPadding(FMargin(8.f, 0.f, 0.f, 0.f));
	}
	if (UVerticalBoxSlot* VitalsSlot = Orb->AddChildToVerticalBox(Vitals))
	{
		VitalsSlot->SetHorizontalAlignment(HAlign_Center);
	}

	// The quick items, at the foot of the block: four squares of 38 px.
	UHorizontalBox* Quick = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Quick"));
	Quick->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (UOverlaySlot* QuickSlot = Bar->AddChildToOverlay(Quick))
	{
		QuickSlot->SetHorizontalAlignment(HAlign_Center);
		QuickSlot->SetVerticalAlignment(VAlign_Bottom);
	}
	static const FLinearColor QuickColors[NumQuickSlots] = { PTUIStyle::Hex(0xd4, 0x2c, 0x36), PTUIStyle::Hex(0x7c, 0x4c, 0xe0), PTUIStyle::Hex(0x2f, 0x9a, 0x47), PTUIStyle::Hex(0x2f, 0x7f, 0xd6) };
	for (int32 Index = 0; Index < NumQuickSlots; ++Index)
	{
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Size->SetWidthOverride(QuickSize);
		Size->SetHeightOverride(QuickSize);
		UOverlay* Layers = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		Size->SetContent(Layers);
		UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Panel->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.8f), 11.f, FLinearColor(1.f, 1.f, 1.f, 0.14f), 1.f));
		if (UOverlaySlot* PanelSlot = Layers->AddChildToOverlay(Panel))
		{
			PanelSlot->SetHorizontalAlignment(HAlign_Fill);
			PanelSlot->SetVerticalAlignment(VAlign_Fill);
		}
		USizeBox* DiscSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		DiscSize->SetWidthOverride(22.f);
		DiscSize->SetHeightOverride(22.f);
		UBorder* Disc = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Disc->SetBrush(PTUIStyle::Round(QuickColors[Index], 11.f, FLinearColor(1.f, 1.f, 1.f, 0.5f), 1.f));
		DiscSize->SetContent(Disc);
		if (UOverlaySlot* DiscSlot = Layers->AddChildToOverlay(DiscSize))
		{
			DiscSlot->SetHorizontalAlignment(HAlign_Center);
			DiscSlot->SetVerticalAlignment(VAlign_Center);
		}
		UImage* QuickIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		QuickIcon->SetDesiredSizeOverride(FVector2D(28.f, 28.f));
		QuickIcon->SetVisibility(ESlateVisibility::Collapsed);
		if (UOverlaySlot* IconSlot = Layers->AddChildToOverlay(QuickIcon))
		{
			IconSlot->SetHorizontalAlignment(HAlign_Center);
			IconSlot->SetVerticalAlignment(VAlign_Center);
		}
		QuickIcons.Add(QuickIcon);
		UTextBlock* Plus = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Plus->SetText(FText::FromStringTable(PTUIStringTables::UI, TEXT("MoveBar.Plus")));
		Plus->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0x6b, 0x7a, 0x9e)));
		PTUIStyle::SetFont(Plus, EPTFont::Display, 18, TEXT("SemiBold"));
		if (UOverlaySlot* PlusSlot = Layers->AddChildToOverlay(Plus))
		{
			PlusSlot->SetHorizontalAlignment(HAlign_Center);
			PlusSlot->SetVerticalAlignment(VAlign_Center);
		}
		// The item clock: the same dark "pizza" as a move's cooldown, over the item (the ball's slot has none).
		UBorder* QuickCover = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		QuickCover->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x05, 0x08, 0x12, 0.78f), 11.f));
		UMaterialInstanceDynamic* QuickWedge = PTUIStyle::MakeMaterial(this, EPTUIMaterial::Radial);
		if (QuickWedge)
		{
			QuickWedge->SetScalarParameterValue(TEXT("Inner"), 0.f);
			QuickWedge->SetScalarParameterValue(TEXT("Outer"), 1.f);
			QuickWedge->SetScalarParameterValue(TEXT("Corner"), 11.f / QuickSize);
			QuickWedge->SetVectorParameterValue(TEXT("Tint"), PTUIStyle::Hex(0x05, 0x08, 0x12, 0.75f));
			QuickCover->SetBrush(PTUIStyle::MaterialBrush(QuickWedge, QuickSize));
		}
		QuickCover->SetVisibility(ESlateVisibility::Collapsed);
		if (UOverlaySlot* CoverSlot = Layers->AddChildToOverlay(QuickCover))
		{
			CoverSlot->SetHorizontalAlignment(HAlign_Fill);
			CoverSlot->SetVerticalAlignment(VAlign_Fill);
		}
		QuickCovers.Add(QuickCover);
		QuickCooldownMaterials.Add(QuickWedge);
		UBorder* CountChip = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		CountChip->SetBrush(PTUIStyle::Round(PTUIStyle::Ink(), 5.f));
		CountChip->SetPadding(FMargin(4.f, 0.f));
		UTextBlock* Count = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Count->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xe8, 0xee, 0xfc)));
		PTUIStyle::SetFont(Count, EPTFont::Mono, PTUIStyle::Small, TEXT("Bold"));
		CountChip->SetContent(Count);
		if (UOverlaySlot* CountSlot = Layers->AddChildToOverlay(CountChip))
		{
			CountSlot->SetHorizontalAlignment(HAlign_Right);
			CountSlot->SetVerticalAlignment(VAlign_Bottom);
			CountSlot->SetPadding(FMargin(0.f, 0.f, -4.f, -5.f));
		}
		{
			UBorder* KeyChip = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			KeyChip->SetBrush(PTUIStyle::Round(PTUIStyle::Ink(), 6.f, PTUIStyle::Hex(0x3c, 0x4b, 0x74), 1.f));
			KeyChip->SetPadding(FMargin(4.f, 0.f));
			UTextBlock* KeyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			KeyText->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xe8, 0xee, 0xfc)));
			PTUIStyle::SetFont(KeyText, EPTFont::Mono, 7, TEXT("Bold"));
			KeyChip->SetContent(KeyText);
			if (UOverlaySlot* KeySlot = Layers->AddChildToOverlay(KeyChip))
			{
				KeySlot->SetHorizontalAlignment(HAlign_Left);
				KeySlot->SetVerticalAlignment(VAlign_Top);
				KeySlot->SetPadding(FMargin(-8.f, -8.f, 0.f, 0.f));
			}
			QuickKeys.Add(KeyText);
			QuickKeyChips.Add(KeyChip);
		}
		if (UHorizontalBoxSlot* SizeSlot = Quick->AddChildToHorizontalBox(Size))
		{
			SizeSlot->SetPadding(FMargin(Index > 0 ? 12.f : 0.f, 0.f, 0.f, 0.f));
		}
		QuickRoots.Add(Size);
		QuickDiscs.Add(Disc);
		QuickCounts.Add(Count);
		QuickPlus.Add(Plus);
	}
}

void UPTMoveBarWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	// The 18 type icons are small: asked for once, asynchronously; a slot shows its icon when it is there.
	TArray<FSoftObjectPath> Icons;
	for (const TPair<FGameplayTag, TSoftObjectPtr<UTexture2D>>& Pair : GetDefault<UPTCombatSettings>()->TypeIcons)
	{
		if (!Pair.Value.IsNull())
		{
			Icons.Add(Pair.Value.ToSoftObjectPath());
		}
	}
	if (!Icons.IsEmpty() && !IconsHandle.IsValid())
	{
		IconsHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Icons);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(Timer, this, &ThisClass::Refresh, FMath::Max(UpdateInterval, 0.05f), true);
	}
	// A conversation takes the bar's place: the bar leaves at once and comes back when the box closes.
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		DialogueHandle = Owner->OnDialogueChanged.AddUObject(this, &ThisClass::Refresh);
	}
}

int32 UPTMoveBarWidget::PickUnder(TConstArrayView<FBox2D> Rects, const FVector2D& Point)
{
	for (int32 Index = 0; Index < Rects.Num(); ++Index)
	{
		if (Rects[Index].bIsValid && Rects[Index].IsInside(Point))
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

FReply UPTMoveBarWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// The mouse on the bar (either button): a move's slot commands that move, a quick item's slot uses that item,
	// the same as their keys. The click stays here, so it is never also a walk order.
	const FKey Button = InMouseEvent.GetEffectingButton();
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (Owner && (Button == EKeys::LeftMouseButton || Button == EKeys::RightMouseButton))
	{
		const auto RectsOf = [](const TArray<TObjectPtr<USizeBox>>& Roots)
		{
			TArray<FBox2D> Rects;
			for (const USizeBox* Root : Roots)
			{
				const FGeometry& Geometry = Root->GetCachedGeometry();
				const FVector2D Min = Geometry.GetAbsolutePosition();
				Rects.Add(Root->IsVisible() ? FBox2D(Min, Min + Geometry.GetAbsoluteSize()) : FBox2D(ForceInit));
			}
			return Rects;
		};
		const FVector2D At = InMouseEvent.GetScreenSpacePosition();
		if (const int32 MoveSlot = PickUnder(RectsOf(SlotRoots), At); MoveSlot != INDEX_NONE)
		{
			Owner->UseSkillSlot(MoveSlot);
			return FReply::Handled();
		}
		if (const int32 QuickIndex = PickUnder(RectsOf(QuickRoots), At); QuickIndex != INDEX_NONE)
		{
			// Left uses the slot; right changes what is in it (the ball's kind, or the next usable item carried).
			if (Button == EKeys::LeftMouseButton)
			{
				Owner->UseQuickItem(QuickIndex);
			}
			else if (QuickIndex == 0)
			{
				Owner->CycleBall();
			}
			else
			{
				Owner->CycleQuickItem(QuickIndex);
			}
			Refresh();
			return FReply::Handled();
		}
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UPTMoveBarWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnDialogueChanged.Remove(DialogueHandle);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::NativeDestruct();
}

APTCreatureCharacter* UPTMoveBarWidget::FindOwnPartner() const
{
	const APlayerController* Owner = GetOwningPlayer();
	for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Owner && It; ++It)
	{
		if (It->IsPartner() && It->GetOwner() == Owner)
		{
			return *It;
		}
	}
	return nullptr;
}

void UPTMoveBarWidget::Refresh()
{
	// Hidden behind a full screen (the controller collapses it): nothing to draw until the screen closes.
	if (const APTPlayerController* Hider = Cast<APTPlayerController>(GetOwningPlayer()); Hider && Hider->IsFullPanelOpen())
	{
		return;
	}
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	if (!PS || !Owner->GetPawn() || Owner->GetDialogue())
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	APTCreatureCharacter* Partner = FindOwnPartner();
	if (Partner && UPTCombatLibrary::IsDead(Partner))
	{
		Partner = nullptr;
	}
	UAbilitySystemComponent* ASC = Partner ? Partner->GetAbilitySystemComponent() : nullptr;
	const UAbilitySystemComponent* TrainerASC = PS->GetAbilitySystemComponent();
	const bool bTrainer = ShowsTrainer(ASC != nullptr, bOrbShowsTrainer);
	const UPTCombatSettings* Combat = GetDefault<UPTCombatSettings>();

	const AActor* Target = Owner->GetTargetSelection() ? Owner->GetTargetSelection()->GetSelected() : nullptr;
	const bool bTargetOk = Target && !UPTCombatLibrary::IsDead(Target);
	const float Mana = ASC ? ASC->GetNumericAttribute(UPTManaSet::GetManaAttribute()) : 0.f;
	const float MaxMana = ASC ? ASC->GetNumericAttribute(UPTManaSet::GetMaxManaAttribute()) : 0.f;

	// The orb: the creature that is out, or the trainer (no creature out, or the corner button).
	const UAbilitySystemComponent* Shown = bTrainer ? TrainerASC : ASC;
	const float Health = Shown ? Shown->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) : 0.f;
	const float MaxHealth = Shown ? Shown->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()) : 0.f;
	const int32 LitHealth = LitSegments(MaxHealth > 0.f ? Health / MaxHealth : 0.f, ArcSegments.Num());
	const int32 LitMana = bTrainer ? 0 : LitSegments(MaxMana > 0.f ? Mana / MaxMana : 0.f, ManaSegments.Num());
	for (int32 Index = 0; Index < ArcSegments.Num(); ++Index)
	{
		ArcSegments[Index]->SetBrush(PTUIStyle::Round(Index < LitHealth ? PTUIStyle::HealthGreen() : PTUIStyle::Hex(0x6b, 0xe0, 0x8f, 0.16f), 1.f));
	}
	for (int32 Index = 0; Index < ManaSegments.Num(); ++Index)
	{
		ManaSegments[Index]->SetBrush(PTUIStyle::Round(Index < LitMana ? PTUIStyle::ManaBlue() : PTUIStyle::Hex(0x5a, 0xa9, 0xff, 0.16f), 1.f));
	}
	if (HealthArcMaterial && ManaArcMaterial)
	{
		HealthArcMaterial->SetScalarParameterValue(TEXT("Fraction"), MaxHealth > 0.f ? Health / MaxHealth : 0.f);
		ManaArcMaterial->SetScalarParameterValue(TEXT("Fraction"), !bTrainer && MaxMana > 0.f ? Mana / MaxMana : 0.f);
	}
	const auto Numbered = [](const TCHAR* Key, const FText& Value)
	{
		return FText::Format(FText::FromStringTable(PTUIStringTables::UI, Key), Value);
	};
	OrbHealth->SetText(Numbered(TEXT("MoveBar.Hp"), FormatVital(Health, MaxHealth)));
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	const UPTSpeciesData* Species = Partner && Catalog ? Catalog->FindLoadedSpecies(Partner->GetSpeciesId()) : nullptr;
	// The corner button shows what a press would bring: the trainer's initial, or the creature's.
	const FString PlayerName = PS->GetPlayerName();
	const FString CreatureName = Species ? Species->GetDisplayName().ToString() : FString();
	const FString& Other = bTrainer ? CreatureName : PlayerName;
	SwapLetter->SetText(FText::AsCultureInvariant(Other.IsEmpty() ? FString() : Other.Left(1).ToUpper()));
	// The drawing of what the button brings: the trainer, or the creature's icon; the letter when there is no picture.
	UTexture2D* SwapPicture = bTrainer ? (Partner ? PTCreatureArt::Get(Partner->GetSpeciesId(), Species, EPTCreatureArt::Icon) : nullptr) : PTUIStyle::LineIcon(EPTUIIcon::Trainer);
	if (SwapPicture && SwapIcon->GetBrush().GetResourceObject() != SwapPicture)
	{
		SwapIcon->SetBrushFromTexture(SwapPicture, /*bMatchSize*/ false);
		SwapIcon->SetDesiredSizeOverride(bTrainer ? FVector2D(30.f, 30.f) : FVector2D(20.f, 20.f));
		SwapIcon->SetColorAndOpacity(bTrainer ? FLinearColor::White : PTUIStyle::Hex(0xff, 0xd2, 0xb3));
	}
	SwapIcon->SetVisibility(SwapPicture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	SwapLetter->SetVisibility(SwapPicture ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	if (bTrainer)
	{
		OrbName->SetText(FText::FromStringTable(PTUIStringTables::UI, TEXT("MoveBar.Trainer")).ToUpper());
		OrbMana->SetText(Numbered(TEXT("MoveBar.Level"), FText::AsNumber(PS->GetTrainerLevel())));
		OrbFaceSize->SetWidthOverride(70.f);
		OrbFaceSize->SetHeightOverride(70.f);
		OrbFace->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x3a, 0x45, 0x66), 35.f));
		OrbIcon->SetVisibility(ESlateVisibility::Collapsed);
	}
	else
	{
		OrbMana->SetText(Numbered(TEXT("MoveBar.Mp"), FormatVital(Mana, MaxMana)));
		if (Species)
		{
			OrbName->SetText(Species->GetDisplayName().ToUpper());
		}
		const FGameplayTag FirstType = Species && !Species->Types.IsEmpty() ? Species->Types.First() : FGameplayTag();
		// The portrait when this machine has one; else the generic face that is always there: the type's colour and icon.
		UTexture2D* Portrait = PTCreatureArt::Get(Partner->GetSpeciesId(), Species, EPTCreatureArt::Portrait);
		const TSoftObjectPtr<UTexture2D>* IconPath = Combat->TypeIcons.Find(FirstType);
		UTexture2D* Picture = Portrait ? Portrait : (IconPath ? IconPath->Get() : nullptr);
		// The face is the type's colour (the canvas's inner disc); a portrait is cut to that circle.
		const bool bCircle = Portrait && PortraitMaterial;
		const float FaceSize = Portrait ? 84.f : 70.f;
		OrbFaceSize->SetWidthOverride(FaceSize);
		OrbFaceSize->SetHeightOverride(FaceSize);
		OrbFace->SetBrush(PTUIStyle::Round(PTMoveBarPrivate::TypeColor(FirstType), FaceSize / 2.f));
		if (bCircle)
		{
			UTexture* OnOrb = nullptr;
			PortraitMaterial->GetTextureParameterValue(FName(TEXT("Picture")), OnOrb);
			if (OnOrb != Portrait || OrbIcon->GetBrush().GetResourceObject() != PortraitMaterial)
			{
				PortraitMaterial->SetTextureParameterValue(TEXT("Picture"), Portrait);
				OrbIcon->SetBrush(PTUIStyle::MaterialBrush(PortraitMaterial, FaceSize));
			}
		}
		else if (Picture && OrbIcon->GetBrush().GetResourceObject() != Picture)
		{
			OrbIcon->SetBrushFromTexture(Picture, /*bMatchSize*/ false);
		}
		OrbIcon->SetDesiredSizeOverride(Portrait ? FVector2D(FaceSize, FaceSize) : FVector2D(38.f, 38.f));
		OrbIcon->SetVisibility(Picture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	// The keys read the device in use: numbers on the keyboard, the pad's letters on the gamepad.
	const bool bPadKeys = Owner->IsUsingGamepad();
	if (Owner->GetInputConfig())
	{
		bShowsPadKeys = bPadKeys;
		for (int32 Index = 0; Index < SlotKeys.Num(); ++Index)
		{
			const UPTInputConfig* Input = Owner->GetInputConfig();
			SlotKeys[Index]->SetText(!bPadKeys && Input->Skills.IsValidIndex(Index)
				? Owner->GetKeyboardKey(Input->Skills[Index]).GetDisplayName(false)
				: FText::AsCultureInvariant(KeyLabel(Index, bPadKeys, GetDefault<UPTHudSettings>()->GamepadSkillLabels)));
		}
	}

	const bool bSamePartner = LastShownPartner.Get() == Partner;
	LastShownPartner = Partner;
	for (int32 SlotIndex = 0; SlotIndex < SlotPanels.Num(); ++SlotIndex)
	{
		const UPTMoveData* Move = nullptr;
		for (const FGameplayAbilitySpec& Spec : ASC ? ASC->GetActivatableAbilities() : TArray<FGameplayAbilitySpec>())
		{
			if (Spec.InputID == SlotIndex)
			{
				Move = UPTGA_Move::GetMoveOf(Spec);
				break;
			}
		}
		// F02 (18/10, not reproduced): a move that leaves the bar while the same creature is out is written to the log.
		LastShownMoves.SetNum(SlotPanels.Num());
		const int32 ShownId = Move ? Move->MoveId : 0;
		if (bSamePartner && Partner && LastShownMoves[SlotIndex] != 0 && ShownId != LastShownMoves[SlotIndex])
		{
			UE_LOG(LogPTUI, Warning, TEXT("Move bar: slot %d of %s went from move %d to %d (%d abilities on the creature)"), SlotIndex + 1,
				*GetNameSafe(Partner), LastShownMoves[SlotIndex], ShownId, ASC ? ASC->GetActivatableAbilities().Num() : 0);
		}
		LastShownMoves[SlotIndex] = ShownId;
		UWidget* Whole = SlotPanels[SlotIndex]->GetParent() ? SlotPanels[SlotIndex]->GetParent()->GetParent() : nullptr;
		SlotPlus[SlotIndex]->SetVisibility(Move ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		if (!Move)
		{
			// An empty slot: the frame and a "+", dimmed (the canvas's empty state).
			SlotIcons[SlotIndex]->SetVisibility(ESlateVisibility::Collapsed);
			SlotStripes[SlotIndex]->SetVisibility(ESlateVisibility::Collapsed);
			SlotCovers[SlotIndex]->SetVisibility(ESlateVisibility::Collapsed);
			SlotCosts[SlotIndex]->SetText(FText::GetEmpty());
			if (Whole)
			{
				Whole->SetRenderOpacity(0.6f);
			}
			continue;
		}
		const FGameplayTag CooldownTag = PTTags::GetMoveSlotCooldownTag(SlotIndex);
		float CooldownLeft = 0.f;
		float CooldownWhole = 0.f;
		if (CooldownTag.IsValid())
		{
			const FGameplayEffectQuery Query = FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(FGameplayTagContainer(CooldownTag));
			for (const float Left : ASC->GetActiveEffectsTimeRemaining(Query))
			{
				CooldownLeft = FMath::Max(CooldownLeft, Left);
			}
			for (const float Duration : ASC->GetActiveEffectsDuration(Query))
			{
				CooldownWhole = FMath::Max(CooldownWhole, Duration);
			}
		}
		if (CooldownMaterials.IsValidIndex(SlotIndex) && CooldownMaterials[SlotIndex])
		{
			// With no whole to compare with the wedge stays full: the seconds still count down.
			CooldownMaterials[SlotIndex]->SetScalarParameterValue(TEXT("Fraction"), CooldownWhole > 0.f ? CooldownFraction(CooldownLeft, CooldownWhole) : 1.f);
		}
		const TSoftObjectPtr<UTexture2D>* IconPath = Combat->TypeIcons.Find(Move->Type);
		UTexture2D* IconTexture = IconPath ? IconPath->Get() : nullptr;
		if (IconTexture && SlotIcons[SlotIndex]->GetBrush().GetResourceObject() != IconTexture)
		{
			SlotIcons[SlotIndex]->SetBrushFromTexture(IconTexture, /*bMatchSize*/ false);
		}
		SlotIcons[SlotIndex]->SetVisibility(IconTexture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		SlotStripes[SlotIndex]->SetBrush(PTUIStyle::Round(PTMoveBarPrivate::TypeColor(Move->Type), 2.f));
		SlotStripes[SlotIndex]->SetVisibility(ESlateVisibility::HitTestInvisible);
		const float Cost = Partner->GetMoveStats(*Move).ManaCost;
		SlotCosts[SlotIndex]->SetText(Cost > 0.f ? FText::AsNumber(FMath::RoundToInt(Cost)) : FText::GetEmpty());
		SlotCovers[SlotIndex]->SetVisibility(CooldownLeft > 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (CooldownLeft > 0.f)
		{
			SlotSeconds[SlotIndex]->SetText(FormatCooldown(CooldownLeft));
		}
		// Not usable right now (no target, no mana): dimmed; cooling down has its own cover.
		const bool bReady = bTargetOk && Mana >= Cost;
		if (Whole)
		{
			Whole->SetRenderOpacity(bReady || CooldownLeft > 0.f ? 1.f : 0.5f);
		}
	}

	// The quick items: the ball that would be thrown, then the items of the settings; the rest are empty ("+").
	const UPTHudSettings* Hud = GetDefault<UPTHudSettings>();
	const UPTInventoryComponent* Bag = PS->GetInventory();
	for (int32 Index = 0; Index < QuickDiscs.Num(); ++Index)
	{
		int32 Count = 0;
		if (Index == 0)
		{
			const int32 BallKind = Owner->GetSelectedBallKind();
			Count = BallKind > 0 ? Owner->CountBallsOfKind(BallKind) : 0;
		}
		else if (Bag && Owner->GetQuickItemId(Index) != 0)
		{
			Count = Bag->CountOf(Owner->GetQuickItemId(Index));
		}
		const bool bHas = Count > 0;
		const int32 QuickItemId = Index == 0 ? Owner->GetSelectedBallKind() : Owner->GetQuickItemId(Index);
		UTexture2D* QuickPicture = bHas && QuickItemId > 0 ? PTCreatureArt::GetItemIcon(QuickItemId) : nullptr;
		if (QuickPicture && QuickIcons[Index]->GetBrush().GetResourceObject() != QuickPicture)
		{
			QuickIcons[Index]->SetBrushFromTexture(QuickPicture, /*bMatchSize*/ false);
		}
		QuickIcons[Index]->SetVisibility(QuickPicture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		QuickDiscs[Index]->SetVisibility(bHas && !QuickPicture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		QuickPlus[Index]->SetVisibility(bHas ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		const float ItemLeft = Index > 0 && bHas ? Owner->GetItemCooldownLeft() : 0.f;
		if (QuickCooldownMaterials.IsValidIndex(Index) && QuickCooldownMaterials[Index] && ItemLeft > 0.f)
		{
			QuickCooldownMaterials[Index]->SetScalarParameterValue(TEXT("Fraction"), CooldownFraction(ItemLeft, Owner->GetItemCooldownWhole()));
		}
		if (QuickCovers.IsValidIndex(Index))
		{
			QuickCovers[Index]->SetVisibility(ItemLeft > 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
		QuickCounts[Index]->SetText(bHas ? FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("MoveBar.Count")), FText::AsNumber(Count)) : FText::GetEmpty());
		if (UWidget* Chip = QuickCounts[Index]->GetParent())
		{
			Chip->SetVisibility(bHas ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
	for (int32 Index = 0; Index < QuickKeys.Num(); ++Index)
	{
		FString Label = QuickKeyLabel(Index, bPadKeys, UPTMoveUpgradeSettings::NumEquippedSlots(), *Hud);
		if (const UPTInputConfig* Input = Owner->GetInputConfig(); Input && !bPadKeys)
		{
			const int32 Skill = UPTMoveUpgradeSettings::NumEquippedSlots() + Index - 2;
			const UInputAction* Action = Index == 0 ? Input->ThrowBall.Get() : Index == 1 ? Input->QuickItem.Get()
				: Input->Skills.IsValidIndex(Skill) ? Input->Skills[Skill].Get() : nullptr;
			Label = Owner->GetKeyboardKey(Action).GetDisplayName(false).ToString();
		}
		QuickKeys[Index]->SetText(FText::AsCultureInvariant(Label));
		QuickKeyChips[Index]->SetVisibility(Label.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

FString UPTMoveBarWidget::QuickKeyLabel(int32 QuickIndex, bool bGamepad, int32 EquippedSlots, const UPTHudSettings& Hud)
{
	if (QuickIndex <= 1)
	{
		const FPTHudButton& Button = QuickIndex == 0 ? Hud.BallButton : Hud.QuickItemButton;
		return bGamepad ? Button.Gamepad : Button.Keyboard;
	}
	// The third and fourth quick items answer the keys of the move slots that are not in play.
	return KeyLabel(EquippedSlots + QuickIndex - 2, bGamepad, Hud.GamepadSkillLabels);
}

bool UPTMoveBarWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	const UPTItemDragOperation* Drag = Cast<UPTItemDragOperation>(InOperation);
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Drag || !Owner)
	{
		return Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	}
	// Slot 0 is the ball (the ball key's choice); 1 to 3 are the character's quick items. A ball dropped on any of them
	// becomes the ball key's kind (F06 of 18/10: the Great Orb could not be put on the bar).
	for (int32 QuickIndex = 0; QuickIndex < QuickRoots.Num(); ++QuickIndex)
	{
		if (QuickRoots[QuickIndex] && QuickRoots[QuickIndex]->GetCachedGeometry().IsUnderLocation(InDragDropEvent.GetScreenSpacePosition()))
		{
			const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
			const FPTItemDefinition* Def = Catalog ? Catalog->FindItem(Drag->ItemId) : nullptr;
			if (Def && Def->IsBall())
			{
				Owner->SelectBallKind(Drag->ItemId);
			}
			else if (QuickIndex == 0)
			{
				Owner->PushToast(EPTToastKind::Info, FText::GetEmpty(), FText::FromStringTable(PTUIStringTables::UI, TEXT("Bag.Quick.BallOnly")));
			}
			else if (Def && Def->IsUsable())
			{
				Owner->RequestSetQuickItem(QuickIndex, Drag->ItemId);
			}
			else
			{
				Owner->PushToast(EPTToastKind::Info, FText::GetEmpty(), FText::FromStringTable(PTUIStringTables::UI, TEXT("Bag.Quick.NotUsable")));
			}
			return true;
		}
	}
	return false;
}
