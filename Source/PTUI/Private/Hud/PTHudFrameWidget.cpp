// Copyright TamerOnline. All Rights Reserved.

#include "Hud/PTHudFrameWidget.h"
#include "Input/PTInputConfig.h"
#include "Characters/PTCharacterBase.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTCombatTextActor.h"
#include "Combat/PTMoveVfxActor.h"
#include "Creatures/PTCreatureVisualComponent.h"
#include "Common/PTIndexedButton.h"
#include "Framework/PTHudSettings.h"
#include "Framework/PTPlayerController.h"
#include "Misc/PackageName.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StreamableManager.h"
#include "Engine/AssetManager.h"
#include "Hud/PTMapWidget.h"
#include "Interaction/PTChestActor.h"
#include "Interaction/PTNpcActor.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTInventoryComponent.h"
#include "Framework/PTPlayerState.h"
#include "Emote/PTEmoteSet.h"
#include "Hud/PTNumberTexts.h"
#include "Status/PTStatusChips.h"
#include "World/PTCapabilities.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "PTUI.h"
#include "AbilitySystemComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/SpringArmComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
	bool IsOnTouch()
	{
#if PLATFORM_ANDROID || PLATFORM_IOS
		return true;
#else
		return FSlateApplication::IsInitialized() && FSlateApplication::Get().IsFakingTouchEvents();
#endif
	}
}

FVector2D UPTHudFrameWidget::MinimapPoint(const FVector2D& Delta, float CameraYawDegrees, float Range, float Radius, bool& bInside)
{
	bInside = Range > 0.f && Delta.SizeSquared() <= FMath::Square(Range);
	if (Range <= 0.f)
	{
		return FVector2D::ZeroVector;
	}
	const float Yaw = FMath::DegreesToRadians(CameraYawDegrees);
	const FVector2D Forward(FMath::Cos(Yaw), FMath::Sin(Yaw));
	const FVector2D Right(-FMath::Sin(Yaw), FMath::Cos(Yaw));
	const float Scale = Radius / Range;
	return FVector2D(FVector2D::DotProduct(Delta, Right) * Scale, -FVector2D::DotProduct(Delta, Forward) * Scale);
}

void UPTHudFrameWidget::UpdateGround(const FVector& Here, float CameraYaw)
{
	UWorld* World = GetWorld();
	if (!World || !GroundMaterial || !GroundPicture)
	{
		return;
	}
	const FName Map(*FPackageName::GetShortName(UWorld::RemovePIEPrefix(World->GetOutermost()->GetName())));
	const FPTMapPicture* Entry = GetDefault<UPTMapSettings>()->Find(Map);
	if (Map != GroundMap)
	{
		// Another map: its picture loads on demand (rule 6); the plain disc shows until it is there.
		GroundMap = Map;
		GroundTexture = nullptr;
		GroundPicture->SetVisibility(ESlateVisibility::Collapsed);
		if (Entry && !Entry->Picture.IsNull())
		{
			const TSoftObjectPtr<UTexture2D> Soft = Entry->Picture;
			UAssetManager::GetStreamableManager().RequestAsyncLoad(Soft.ToSoftObjectPath(), FStreamableDelegate::CreateWeakLambda(this, [this, Soft, Map]()
			{
				if (Map == GroundMap && Soft.Get())
				{
					GroundTexture = Soft.Get();
					GroundMaterial->SetTextureParameterValue(TEXT("Picture"), GroundTexture);
					GroundPicture->SetVisibility(ESlateVisibility::HitTestInvisible);
				}
			}));
		}
	}
	if (!Entry || !GroundTexture)
	{
		return;
	}
	const FVector2D At = UPTMapSettings::WorldToPicture(*Entry, FVector2D(Here));
	const float Range = GetDefault<UPTHudSettings>()->MinimapRange;
	GroundMaterial->SetVectorParameterValue(TEXT("Center"), FLinearColor(At.X, At.Y, 0.f, 0.f));
	GroundMaterial->SetScalarParameterValue(TEXT("Yaw"), FMath::DegreesToRadians(CameraYaw));
	GroundMaterial->SetScalarParameterValue(TEXT("RangeU"), 2.f * Range / FMath::Max(Entry->Size.Y, 1.0));
	GroundMaterial->SetScalarParameterValue(TEXT("RangeV"), 2.f * Range / FMath::Max(Entry->Size.X, 1.0));
}

FString UPTHudFrameWidget::ZoneKey(const FString& MapName, bool bSanctuary)
{
	return FString::Printf(TEXT("Zone.%s%s"), *MapName, bSanctuary ? TEXT(".Town") : TEXT(""));
}

FText UPTHudFrameWidget::ZoneName(const UWorld& World, const FVector& Location, FString* OutKey)
{
	const UPTZoneSubsystem* Zones = World.GetSubsystem<UPTZoneSubsystem>();
	const FString MapName = UWorld::RemovePIEPrefix(World.GetMapName());
	FString Key = ZoneKey(MapName, Zones && Zones->GetRulesAt(Location).bSanctuary);
	const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(PTGameplayStringTables::World);
	if (Table.IsValid() && !Table->FindEntry(FTextKey(Key)).IsValid())
	{
		Key = ZoneKey(MapName, false);
	}
	const bool bNamed = Table.IsValid() && Table->FindEntry(FTextKey(Key)).IsValid();
	if (OutKey)
	{
		*OutKey = bNamed ? Key : MapName;
	}
	// The map's own name when the table has none.
	return bNamed ? FText::FromStringTable(PTGameplayStringTables::World, Key) : FText::AsCultureInvariant(MapName);
}

bool UPTHudFrameWidget::ButtonWorks(FName Id)
{
	return Id == TEXT("Bag") || Id == TEXT("Moves") || Id == TEXT("Dex") || Id == TEXT("Map") || Id == TEXT("Menu");
}

TArray<FName> UPTHudFrameWidget::MenuTiles()
{
	return { FName(TEXT("Bag")), FName(TEXT("Moves")), FName(TEXT("Dex")) };
}

void UPTHudFrameWidget::OpenSoon(FName Id)
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		// A screen that does not exist yet says so, in the game's own box (the user, 2026-10-21).
		FPTDialogue Soon;
		Soon.Body = FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Hud.Soon.Body")),
			FText::FromStringTable(PTUIStringTables::UI, FString::Printf(TEXT("Hud.Button.%s"), *Id.ToString())));
		Soon.Options.Add(FText::FromStringTable(PTUIStringTables::UI, TEXT("Hud.Soon.Ok")));
		Owner->OpenDialogue(Soon, [](int32) {});
	}
}

void UPTHudFrameWidget::OpenMenu()
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner)
	{
		return;
	}
	if (Owner->OnMenuRequested.IsBound())
	{
		Owner->OnMenuRequested.Broadcast(); // the Start menu (UPTStartMenuWidget), as the key does
		return;
	}
	if (Owner->GetDialogue())
	{
		Owner->CloseDialogue(); // the key again closes it
		return;
	}
	FPTDialogue Menu;
	Menu.Speaker = FText::FromStringTable(PTUIStringTables::UI, TEXT("Hud.Button.Menu"));
	Menu.Body = FText::FromStringTable(PTUIStringTables::UI, TEXT("Hud.Menu.Body"));
	const TArray<FName> Tiles = MenuTiles();
	for (const FName Tile : Tiles)
	{
		Menu.Options.Add(FText::FromStringTable(PTUIStringTables::UI, FString::Printf(TEXT("Hud.Button.%s"), *Tile.ToString())));
	}
	Menu.Options.Add(FText::FromStringTable(PTUIStringTables::UI, TEXT("Hud.Menu.Close")));
	TWeakObjectPtr<APTPlayerController> WeakOwner(Owner);
	Owner->OpenDialogue(Menu, [WeakOwner, Tiles](int32 Pick)
	{
		APTPlayerController* Player = WeakOwner.Get();
		if (!Player || !Tiles.IsValidIndex(Pick))
		{
			return;
		}
		// The same delegates the keys fire.
		if (Tiles[Pick] == TEXT("Bag"))
		{
			Player->OnBagToggle.Broadcast();
		}
		else if (Tiles[Pick] == TEXT("Moves"))
		{
			Player->OnMovesToggle.Broadcast();
		}
		else if (Tiles[Pick] == TEXT("Dex"))
		{
			Player->OnDexToggle.Broadcast();
		}
	});
}

float UPTHudFrameWidget::CornerBottom(const FVector2D& ScreenSize)
{
	// The move bar is about 740 wide in the middle: under 1.5 : 1 the corner would run into it.
	return ScreenSize.Y > 0.0 && ScreenSize.X / ScreenSize.Y < 1.5 ? 300.f : 20.f;
}

FString UPTHudFrameWidget::ButtonKey(const FPTHudButton& Button, bool bGamepad, bool bTouch)
{
	return bTouch ? FString() : bGamepad ? Button.Gamepad : Button.Keyboard;
}

void UPTHudFrameWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

UBorder* UPTHudFrameWidget::MakeKey(UTextBlock*& OutText)
{
	// The ".key" chip of the canvas.
	UBorder* Chip = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Chip->SetBrush(PTUIStyle::Round(PTUIStyle::Ink(), 5.f, PTUIStyle::Hex(0x3c, 0x4b, 0x74), 1.f));
	Chip->SetPadding(FMargin(5.f, 1.f));
	Chip->SetVerticalAlignment(VAlign_Center);
	OutText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	OutText->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xe8, 0xee, 0xfc)));
	PTUIStyle::SetFont(OutText, EPTFont::Mono, PTUIStyle::Small, TEXT("Bold"));
	Chip->SetContent(OutText);
	return Chip;
}

void UPTHudFrameWidget::BuildLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;

	// --- Top right: the disc and, under it, the place's name. ---
	UVerticalBox* MapColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	MapColumn->SetVisibility(ESlateVisibility::HitTestInvisible);
	USizeBox* DiscBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	DiscBox->SetWidthOverride(DiscSize);
	DiscBox->SetHeightOverride(DiscSize);
	UOverlay* Disc = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	UBorder* Ground = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Ground->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x12, 0x2a, 0x22, 0.86f), DiscSize * 0.5f, PTUIStyle::Cyan(0.5f), 2.f));
	if (UOverlaySlot* GroundSlot = Disc->AddChildToOverlay(Ground))
	{
		GroundSlot->SetHorizontalAlignment(HAlign_Fill);
		GroundSlot->SetVerticalAlignment(VAlign_Fill);
	}
	// The ground itself, once the map's picture is loaded (UpdateGround); the plain disc until then.
	GroundPicture = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	GroundPicture->SetVisibility(ESlateVisibility::Collapsed);
	GroundMaterial = PTUIStyle::MakeMaterial(this, EPTUIMaterial::MapDisc);
	if (GroundMaterial)
	{
		GroundPicture->SetBrush(PTUIStyle::MaterialBrush(GroundMaterial, DiscSize - 4.f));
	}
	if (UOverlaySlot* PictureSlot = Disc->AddChildToOverlay(GroundPicture))
	{
		PictureSlot->SetHorizontalAlignment(HAlign_Fill);
		PictureSlot->SetVerticalAlignment(VAlign_Fill);
		PictureSlot->SetPadding(FMargin(2.f));
	}
	DotCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	if (UOverlaySlot* CanvasSlot = Disc->AddChildToOverlay(DotCanvas))
	{
		CanvasSlot->SetHorizontalAlignment(HAlign_Fill);
		CanvasSlot->SetVerticalAlignment(VAlign_Fill);
	}
	for (int32 Index = 0; Index < NumDots; ++Index)
	{
		UBorder* Dot = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Dot->SetVisibility(ESlateVisibility::Collapsed);
		if (UCanvasPanelSlot* DotSlot = DotCanvas->AddChildToCanvas(Dot))
		{
			DotSlot->SetAlignment(FVector2D(0.5, 0.5));
			DotSlot->SetSize(FVector2D(8.0, 8.0));
		}
		Dots.Add(Dot);
	}
	// The trainer: a cyan needle that points where the body faces.
	Needle = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Needle->SetBrush(PTUIStyle::Round(PTUIStyle::Cyan(), 3.f));
	if (UCanvasPanelSlot* NeedleSlot = DotCanvas->AddChildToCanvas(Needle))
	{
		NeedleSlot->SetAlignment(FVector2D(0.5, 0.5));
		NeedleSlot->SetSize(FVector2D(6.0, 16.0));
		NeedleSlot->SetPosition(FVector2D(DiscSize * 0.5, DiscSize * 0.5));
	}
	UTextBlock* North = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	North->SetText(FText::FromStringTable(PTUIStringTables::UI, TEXT("Hud.North")));
	PTUIStyle::SetFont(North, EPTFont::Mono, PTUIStyle::Small, TEXT("Bold"));
	if (UOverlaySlot* NorthSlot = Disc->AddChildToOverlay(North))
	{
		NorthSlot->SetHorizontalAlignment(HAlign_Center);
		NorthSlot->SetVerticalAlignment(VAlign_Top);
		NorthSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));
	}
	DiscBox->SetContent(Disc);
	if (UVerticalBoxSlot* DiscSlot = MapColumn->AddChildToVerticalBox(DiscBox))
	{
		DiscSlot->SetHorizontalAlignment(HAlign_Center);
	}
	UBorder* ZonePill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ZonePill->SetBrush(PTUIStyle::GlassPanel(11.f));
	ZonePill->SetPadding(FMargin(12.f, 3.f));
	ZoneText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	PTUIStyle::SetFont(ZoneText, EPTFont::Text, PTUIStyle::Body, TEXT("SemiBold"));
	ZonePill->SetContent(ZoneText);
	if (UVerticalBoxSlot* PillSlot = MapColumn->AddChildToVerticalBox(ZonePill))
	{
		PillSlot->SetHorizontalAlignment(HAlign_Center);
		PillSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
	}
	if (UOverlaySlot* MapSlot = Root->AddChildToOverlay(MapColumn))
	{
		MapSlot->SetHorizontalAlignment(HAlign_Right);
		MapSlot->SetVerticalAlignment(VAlign_Top);
		MapSlot->SetPadding(FMargin(0.f, 20.f, 24.f, 0.f));
	}

	// --- Bottom right: the ball that would be thrown, then the system buttons. ---
	UHorizontalBox* Corner = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	BallSlot = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	BallSlot->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.8f), 11.f, FLinearColor(1.f, 1.f, 1.f, 0.14f), 1.f));
	BallSlot->SetPadding(FMargin(8.f, 6.f));
	BallSlot->SetVisibility(ESlateVisibility::Collapsed);
	UHorizontalBox* BallRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	BallSlot->SetContent(BallRow);
	USizeBox* BallDiscSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	BallDiscSize->SetWidthOverride(14.f);
	BallDiscSize->SetHeightOverride(14.f);
	UBorder* BallDisc = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	BallDisc->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0xd4, 0x2c, 0x36), 7.f, FLinearColor::White, 1.f));
	BallDiscSize->SetContent(BallDisc);
	if (UHorizontalBoxSlot* DiscSlot = BallRow->AddChildToHorizontalBox(BallDiscSize))
	{
		DiscSlot->SetVerticalAlignment(VAlign_Center);
	}
	BallText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	PTUIStyle::SetFont(BallText, EPTFont::Text, PTUIStyle::Body, TEXT("SemiBold"));
	if (UHorizontalBoxSlot* TextSlot = BallRow->AddChildToHorizontalBox(BallText))
	{
		TextSlot->SetVerticalAlignment(VAlign_Center);
		TextSlot->SetPadding(FMargin(6.f, 0.f));
	}
	UTextBlock* BallKeyText = nullptr;
	BallKeyChip = MakeKey(BallKeyText);
	BallKey = BallKeyText;
	if (UHorizontalBoxSlot* KeySlot = BallRow->AddChildToHorizontalBox(BallKeyChip))
	{
		KeySlot->SetVerticalAlignment(VAlign_Center);
	}
	if (UHorizontalBoxSlot* BallCornerSlot = Corner->AddChildToHorizontalBox(BallSlot))
	{
		BallCornerSlot->SetVerticalAlignment(VAlign_Center);
		BallCornerSlot->SetPadding(FMargin(0.f, 0.f, 14.f, 0.f));
	}
	BallSlot->SetVisibility(ESlateVisibility::Collapsed);

	const TArray<FPTHudButton>& Buttons = GetDefault<UPTHudSettings>()->SystemButtons;
	for (int32 Index = 0; Index < Buttons.Num(); ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleButton));
		FButtonStyle Style;
		Style.SetNormal(PTUIStyle::GlassPanel(12.f));
		Style.SetHovered(PTUIStyle::GlassPanel(12.f, PTUIStyle::Cyan(0.6f)));
		Style.SetPressed(PTUIStyle::GlassPanel(12.f, PTUIStyle::Gold(0.8f)));
		Style.SetNormalPadding(FMargin(10.f, 7.f));
		Style.SetPressedPadding(FMargin(10.f, 8.f, 10.f, 6.f));
		Button->SetStyle(Style);
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		// The canvas draws an icon; a button with no drawing keeps its word.
		const FName ButtonId = Buttons[Index].Id;
		UTexture2D* ButtonIcon = ButtonId == TEXT("Bag") ? PTUIStyle::LineIcon(EPTUIIcon::Bag) : ButtonId == TEXT("Map") ? PTUIStyle::LineIcon(EPTUIIcon::Map)
			: ButtonId == TEXT("Menu") ? PTUIStyle::LineIcon(EPTUIIcon::Menu) : nullptr;
		if (ButtonIcon)
		{
			UImage* Picture = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			Picture->SetBrushFromTexture(ButtonIcon, /*bMatchSize*/ false);
			Picture->SetDesiredSizeOverride(FVector2D(20.f, 20.f));
			if (UHorizontalBoxSlot* PictureSlot = Row->AddChildToHorizontalBox(Picture))
			{
				PictureSlot->SetVerticalAlignment(VAlign_Center);
			}
		}
		else
		{
			UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Label->SetText(FText::FromStringTable(PTUIStringTables::UI, FString::Printf(TEXT("Hud.Button.%s"), *ButtonId.ToString())));
			PTUIStyle::SetFont(Label, EPTFont::Text, PTUIStyle::Body, TEXT("SemiBold"));
			if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(Label))
			{
				LabelSlot->SetVerticalAlignment(VAlign_Center);
			}
		}
		UTextBlock* KeyText = nullptr;
		UBorder* Chip = MakeKey(KeyText);
		if (UHorizontalBoxSlot* ChipSlot = Row->AddChildToHorizontalBox(Chip))
		{
			ChipSlot->SetVerticalAlignment(VAlign_Center);
			ChipSlot->SetPadding(FMargin(7.f, 0.f, 0.f, 0.f));
		}
		ButtonKeys.Add(KeyText);
		ButtonKeyChips.Add(Chip);
		Button->SetContent(Row);
		if (UHorizontalBoxSlot* ButtonSlot = Corner->AddChildToHorizontalBox(Button))
		{
			ButtonSlot->SetPadding(FMargin(Index > 0 ? 8.f : 0.f, 0.f, 0.f, 0.f));
			ButtonSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
	CornerRow = Corner;
	if (UOverlaySlot* CornerSlot = Root->AddChildToOverlay(Corner))
	{
		CornerSlot->SetHorizontalAlignment(HAlign_Right);
		CornerSlot->SetVerticalAlignment(VAlign_Bottom);
		CornerSlot->SetPadding(FMargin(0.f, 0.f, 24.f, 20.f));
	}

	// --- Over the move bar: one pill per state of the creature that is out. ---
	StateRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	StateRow->SetVisibility(ESlateVisibility::Collapsed);
	for (const FPTStatusChip& Chip : PTStatusChips::Definitions())
	{
		UBorder* Pill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Pill->SetBrush(PTUIStyle::Round(Chip.Color.CopyWithNewOpacity(0.92f), 9.f, PTUIStyle::Ink(0.9f), 1.f));
		Pill->SetPadding(FMargin(7.f, 3.f));
		Pill->SetVisibility(ESlateVisibility::Collapsed);
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetColorAndOpacity(FSlateColor(PTUIStyle::Ink()));
		PTUIStyle::SetFont(Label, EPTFont::Mono, PTUIStyle::Small, TEXT("Bold"));
		Pill->SetContent(Label);
		if (UHorizontalBoxSlot* PillPanelSlot = StateRow->AddChildToHorizontalBox(Pill))
		{
			PillPanelSlot->SetPadding(FMargin(4.f, 0.f));
		}
		StatePills.Add(Pill);
		StateTexts.Add(Label);
	}
	if (UOverlaySlot* StatesPanelSlot = Root->AddChildToOverlay(StateRow))
	{
		StatesPanelSlot->SetHorizontalAlignment(HAlign_Center);
		StatesPanelSlot->SetVerticalAlignment(VAlign_Bottom);
		StatesPanelSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 262.f));
	}
}

void UPTHudFrameWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (UWorld* World = GetWorld())
	{
		// -PTWorldShot=<seconds>: one local picture of the game as it is then, and the game closes (to look at a change
		// without a person at the keyboard; Saved/Screenshots/TamerOnline_Local/World, never committed).
		float ShotSeconds = 0.f;
		if (FParse::Value(FCommandLine::Get(), TEXT("PTWorldShot="), ShotSeconds) && ShotSeconds > 0.f)
		{
			// -PTWorldBurst=<n>: n pictures 0.25 s apart (World/0.png ... n-1), to see a motion.
			int32 Burst = 1;
			FParse::Value(FCommandLine::Get(), TEXT("PTWorldBurst="), Burst);
			Burst = FMath::Clamp(Burst, 1, 12);
			for (int32 ShotIndex = 0; ShotIndex < Burst; ++ShotIndex)
			{
				FTimerHandle ShotTimer;
				World->GetTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateWeakLambda(this, [ShotIndex]()
				{
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Screenshots/TamerOnline_Local/World/%d.png"), ShotIndex), true, false);
				}), ShotSeconds + ShotIndex * 0.25f, false);
			}
			// -PTWorldCloseUp=<cm>: the camera arm that long from 40 % of the time (pictures of a creature's motion only).
			float CloseUp = 0.f;
			if (FParse::Value(FCommandLine::Get(), TEXT("PTWorldCloseUp="), CloseUp) && CloseUp > 0.f)
			{
				FTimerHandle CloseUpTimer;
				World->GetTimerManager().SetTimer(CloseUpTimer, FTimerDelegate::CreateWeakLambda(this, [this, CloseUp]()
				{
					if (const APawn* Viewer = GetOwningPlayerPawn())
					{
						if (USpringArmComponent* Arm = Viewer->FindComponentByClass<USpringArmComponent>())
						{
							Arm->TargetArmLength = CloseUp;
						}
					}
				}), 0.2f, true, ShotSeconds * 0.4f);
			}
			// -PTAnimPreview=<move family>: every creature in the world plays that move clip, again every 1.5 s (local).
			FString PreviewFamily;
			if (FParse::Value(FCommandLine::Get(), TEXT("PTAnimPreview="), PreviewFamily))
			{
				FTimerHandle PreviewTimer;
				World->GetTimerManager().SetTimer(PreviewTimer, FTimerDelegate::CreateWeakLambda(this, [this, Family = FName(*PreviewFamily)]()
				{
					for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It; ++It)
					{
						if (UPTCreatureVisualComponent* Look = It->GetVisual())
						{
							Look->PlayMoveClip(Family, true);
						}
					}
				}), 1.5f, true, ShotSeconds * 0.5f);
			}
			// With -PTWorldBody=<id> the pick screen's choice is made first, and with -PTWorldWalk the trainer walks
			// (its own movement input) from then on, so the picture shows that body moving.
			int32 BodyId = 0;
			if (FParse::Value(FCommandLine::Get(), TEXT("PTWorldBody="), BodyId) && BodyId > 0)
			{
				FTimerHandle BodyTimer;
				World->GetTimerManager().SetTimer(BodyTimer, FTimerDelegate::CreateWeakLambda(this, [this, BodyId]()
				{
					if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
					{
						Owner->RequestSelectBody(static_cast<uint8>(BodyId));
					}
				}), ShotSeconds * 0.4f, false);
			}
			// -PTWorldWalkTo=X,Y walks (movement input, never a placement) to that point of the map from the start and
			// stops close to it: the picture then shows what stands there. "X,Y;X,Y;..." walks through the points in turn
			// (around a lake), stopping at the last.
			FString WalkTo;
			TArray<FVector2D> Goals;
			if (FParse::Value(FCommandLine::Get(), TEXT("PTWorldWalkTo="), WalkTo, /*bShouldStopOnSeparator*/ false))
			{
				TArray<FString> Points;
				WalkTo.ParseIntoArray(Points, TEXT(";"));
				for (const FString& Point : Points)
				{
					FVector2D Goal = FVector2D::ZeroVector;
					if (Point.Contains(TEXT(",")) && Goal.InitFromString(FString::Printf(TEXT("X=%s"), *Point.Replace(TEXT(","), TEXT(" Y=")))))
					{
						Goals.Add(Goal);
					}
				}
			}
			const bool bGoal = !Goals.IsEmpty();
			if (bGoal || FParse::Param(FCommandLine::Get(), TEXT("PTWorldWalk")))
			{
				FTimerHandle WalkTimer;
				World->GetTimerManager().SetTimer(WalkTimer, FTimerDelegate::CreateWeakLambda(this, [this, bGoal, Goals, Next = 0]() mutable
				{
					// Through the Move action itself (X right, Y forward; the camera looks along +X), so the walk is the
					// player's own: the trainer's, or the steered creature's in direct control.
					APTPlayerController* Walker = Cast<APTPlayerController>(GetOwningPlayer());
					if (const APawn* Body = Walker ? Walker->GetPawn() : nullptr)
					{
						FVector2D Away = bGoal ? Goals[Next] - FVector2D(Body->GetActorLocation()) : FVector2D::ZeroVector;
						if (bGoal && Next < Goals.Num() - 1 && Away.SizeSquared() <= FMath::Square(260.0))
						{
							Away = Goals[++Next] - FVector2D(Body->GetActorLocation());
						}
						if (!bGoal)
						{
							Walker->InjectMoveInput(FVector2D(0.8, 0.6));
						}
						else if (Away.SizeSquared() > FMath::Square(260.0))
						{
							const FVector2D Direction = Away.GetSafeNormal();
							Walker->InjectMoveInput(FVector2D(Direction.Y, Direction.X));
						}
						else
						{
							Walker->InjectMoveInput(FVector2D::ZeroVector);
						}
					}
				}), 0.02f, true, bGoal ? 1.f : ShotSeconds * 0.6f);
			}
			// -PTWorldCaptureTest=<seconds>: then the nearest wild creature is selected and knocked down (staff damage), and
			// two seconds later the ball key is pressed (the normal request). Give balls first with -PTWorldExec.
			float CaptureAt = 0.f;
			if (FParse::Value(FCommandLine::Get(), TEXT("PTWorldCaptureTest="), CaptureAt) && CaptureAt > 0.f)
			{
				FTimerHandle KnockTimer;
				World->GetTimerManager().SetTimer(KnockTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
				{
					APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
					const APawn* Body = Owner ? Owner->GetPawn() : nullptr;
					APTCreatureCharacter* Nearest = nullptr;
					for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It && Body; ++It)
					{
						if (!It->IsPartner() && !It->IsBody() && (!Nearest || FVector::DistSquared(It->GetActorLocation(), Body->GetActorLocation())
							< FVector::DistSquared(Nearest->GetActorLocation(), Body->GetActorLocation())))
						{
							Nearest = *It;
						}
					}
					if (Nearest)
					{
						Owner->SendSelectTarget(Nearest);
						for (int32 Hit = 0; Hit < 4; ++Hit)
						{
							Owner->ConsoleCommand(TEXT("PTDamageTarget 500 Normal"));
						}
					}
				}), CaptureAt, false);
				FTimerHandle ThrowTimer;
				World->GetTimerManager().SetTimer(ThrowTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
				{
					if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
					{
						Owner->RequestCapture();
					}
				}), CaptureAt + 2.f, false);
			}
			// -PTWorldChestOffer: 2 s before the picture, the box a choice chest shows (the first of the map), as the server
			// would send it (to look at the box with nobody walking there).
			if (FParse::Param(FCommandLine::Get(), TEXT("PTWorldChestOffer")))
			{
				FTimerHandle OfferTimer;
				World->GetTimerManager().SetTimer(OfferTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
				{
					APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
					for (TActorIterator<APTChestActor> It(GetWorld()); It && Owner; ++It)
					{
						if (!It->GetChoiceGroup().IsNone())
						{
							Owner->ClientOfferChestChoice(*It);
							break;
						}
					}
				}), FMath::Max(ShotSeconds - 2.f, 0.1f), false);
			}
			// -PTWorldInteract=<seconds before the picture>: the Interact key, as if pressed then (a chest, an NPC in focus).
			float InteractBefore = 0.f;
			if (FParse::Value(FCommandLine::Get(), TEXT("PTWorldInteract="), InteractBefore) && InteractBefore > 0.f)
			{
				FTimerHandle InteractTimer;
				World->GetTimerManager().SetTimer(InteractTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
				{
					if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
					{
						Owner->InjectInteract();
					}
				}), FMath::Max(ShotSeconds - InteractBefore, 0.1f), false);
			}
			// -PTWorldEmote=<index>: 1 s before the picture, the trainer's emote of that index (the normal request).
			int32 EmoteIndex = INDEX_NONE;
			if (FParse::Value(FCommandLine::Get(), TEXT("PTWorldEmote="), EmoteIndex) && EmoteIndex >= 0)
			{
				FTimerHandle EmoteTimer;
				World->GetTimerManager().SetTimer(EmoteTimer, FTimerDelegate::CreateWeakLambda(this, [this, EmoteIndex]()
				{
					if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
					{
						Owner->RequestEmote(EPTEmoteBody::Trainer, EmoteIndex);
					}
				}), FMath::Max(ShotSeconds - 1.f, 0.1f), false);
			}
			// -PTWorldEvolve: 1.2 s before the picture (so it shows the glow), the normal request to evolve the creature that is out (with the first stone of the bag).
			if (FParse::Param(FCommandLine::Get(), TEXT("PTWorldEvolve")))
			{
				FTimerHandle EvolveTimer;
				World->GetTimerManager().SetTimer(EvolveTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
				{
					APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
					const APTPlayerState* State = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
					const UPTItemSubsystem* Items = UPTItemSubsystem::Get(this);
					FGuid Stone;
					for (const FPTItemInstance& Item : State && State->GetInventory() ? State->GetInventory()->GetItems() : TArray<FPTItemInstance>())
					{
						const FPTItemDefinition* Def = Items ? Items->FindItem(Item.ItemId) : nullptr;
						if (Def && Def->Category == EPTItemCategory::EvolutionStone)
						{
							Stone = Item.InstanceId;
							break;
						}
					}
					if (Owner)
					{
						Owner->RequestEvolve(Stone);
					}
				}), FMath::Max(ShotSeconds - 1.2f, ShotSeconds * 0.5f), false);
			}
			// -PTWorldPartner=<slot 1-6>: the creature of that team slot comes out at 30 % of the time (the normal request).
			int32 PartnerSlot = 0;
			if (FParse::Value(FCommandLine::Get(), TEXT("PTWorldPartner="), PartnerSlot) && PartnerSlot > 0)
			{
				FTimerHandle PartnerTimer;
				World->GetTimerManager().SetTimer(PartnerTimer, FTimerDelegate::CreateWeakLambda(this, [this, PartnerSlot]()
				{
					if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
					{
						Owner->RequestSwapPartner(PartnerSlot - 1);
					}
				}), ShotSeconds * 0.3f, false);
			}
			// -PTWorldExec="A;B;C": console commands of the own controller, the first at 40 % of the time and one every
			// -PTWorldExecEvery seconds (3 by default) after it (staff commands: to see a fight with nobody at the keyboard).
			FString ExecList;
			if (FParse::Value(FCommandLine::Get(), TEXT("PTWorldExec="), ExecList, /*bShouldStopOnSeparator*/ false))
			{
				float Every = 3.f;
				FParse::Value(FCommandLine::Get(), TEXT("PTWorldExecEvery="), Every);
				TArray<FString> Commands;
				ExecList.ParseIntoArray(Commands, TEXT(";"));
				for (int32 Index = 0; Index < Commands.Num(); ++Index)
				{
					FTimerHandle ExecTimer;
					World->GetTimerManager().SetTimer(ExecTimer, FTimerDelegate::CreateWeakLambda(this, [this, Command = Commands[Index]]()
					{
						if (APlayerController* Owner = GetOwningPlayer())
						{
							Owner->ConsoleCommand(Command);
						}
					}), ShotSeconds * 0.4f + Index * FMath::Max(Every, 0.1f), false);
				}
			}
			// -PTVfxGallery=<type tag>: every move effect kind side by side, so the picture shows them all mid-flight.
			// -PTVfxLooks: every move look of UPTMoveVfxSettings::Looks instead (efeitos-golpes.md), in rows of six.
			FString GalleryType;
			if (FParse::Value(FCommandLine::Get(), TEXT("PTVfxGallery="), GalleryType))
			{
				const FGameplayTag Type = FGameplayTag::RequestGameplayTag(FName(*GalleryType), false);
				const bool bLooks = FParse::Param(FCommandLine::Get(), TEXT("PTVfxLooks"));
				// Again every second up to the picture: the first ones also wait for their shaders.
				for (float At = ShotSeconds - 0.3f; At > ShotSeconds * 0.4f; At -= 1.f)
				{
					FTimerHandle GalleryTimer;
					World->GetTimerManager().SetTimer(GalleryTimer, FTimerDelegate::CreateWeakLambda(this, [this, Type, bLooks]()
					{
						if (AActor* Viewer = GetOwningPlayerPawn())
						{
							APTMoveVfxActor::SpawnGallery(*Viewer, Type, bLooks);
						}
					}), At, false);
				}
			}
			FTimerHandle ExitTimer;
			World->GetTimerManager().SetTimer(ExitTimer, FTimerDelegate::CreateWeakLambda(this, []() { FPlatformMisc::RequestExit(false); }), ShotSeconds + Burst * 0.25f + 3.f, false);
		}
		World->GetTimerManager().SetTimer(Timer, this, &ThisClass::Refresh, 0.2f, true, 0.f);
	}
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		// The keys: Esc / Start open the menu; M (and View held) open the map (UPTMapWidget listens).
		LootHandle = Owner->OnLootReceived.AddUObject(this, &ThisClass::HandleLootReceived);
	}
}

void UPTHudFrameWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnMenuRequested.Remove(MenuHandle);
		Owner->OnLootReceived.Remove(LootHandle);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::NativeDestruct();
}

void UPTHudFrameWidget::HandleLootReceived(const TArray<FPTItemGrant>& Items, int64 /*Money*/, int32 /*MailedUnits*/)
{
	APTCharacterBase* Trainer = Cast<APTCharacterBase>(GetOwningPlayerPawn());
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	if (!Trainer || !Catalog)
	{
		return;
	}
	constexpr int32 MaxItemLines = 3;
	int32 LinesShown = 0;
	for (const FPTItemGrant& Grant : Items)
	{
		const FPTItemDefinition* Item = Catalog->FindItem(Grant.ItemId);
		if (!Item || Grant.Count <= 0)
		{
			continue;
		}
		if (LinesShown >= MaxItemLines)
		{
			break;
		}
		Trainer->SpawnFloatingText(PTNumberTexts::Item(Grant.Count, Item->GetDisplayName()), PTCombat::EHitKind::Item, LinesShown * 24.f);
		++LinesShown;
	}
	const int32 More = FMath::Max(Items.Num() - LinesShown, 0);
	if (More > 0)
	{
		Trainer->SpawnFloatingText(PTNumberTexts::More(More), PTCombat::EHitKind::Item, LinesShown * 24.f);
	}
}

void UPTHudFrameWidget::HandleButton(int32 Index)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const TArray<FPTHudButton>& Buttons = GetDefault<UPTHudSettings>()->SystemButtons;
	if (!Owner || !Buttons.IsValidIndex(Index))
	{
		return;
	}
	// The same delegates the keys fire: the panels do not know who asked.
	const FName Id = Buttons[Index].Id;
	if (Id == TEXT("Bag"))
	{
		Owner->OnBagToggle.Broadcast();
	}
	else if (Id == TEXT("Moves"))
	{
		Owner->OnMovesToggle.Broadcast();
	}
	else if (Id == TEXT("Dex"))
	{
		Owner->OnDexToggle.Broadcast();
	}
	else if (Id == TEXT("Menu"))
	{
		OpenMenu();
	}
	else if (Id == TEXT("Map"))
	{
		Owner->OnMapRequested.Broadcast(); // the same map as M (F27 of 18/10)
	}
	else
	{
		OpenSoon(Id);
	}
}

bool UPTHudFrameWidget::IsPartyMember(const AActor* Body) const
{
	const APawn* Pawn = Cast<APawn>(Body);
	const APlayerState* State = Pawn ? Pawn->GetPlayerState() : nullptr;
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const FString Name = State ? State->GetPlayerName() : FString();
	return Owner && !Name.IsEmpty() && Owner->GetPartyNames().ContainsByPredicate([&Name](const FString& Member) { return Member.Equals(Name, ESearchCase::IgnoreCase); });
}

APTCreatureCharacter* UPTHudFrameWidget::FindOwnPartner() const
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

void UPTHudFrameWidget::Refresh()
{
	// Hidden behind a full screen (the controller collapses it): nothing to draw until the screen closes.
	if (const APTPlayerController* Hider = Cast<APTPlayerController>(GetOwningPlayer()); Hider && Hider->IsFullPanelOpen())
	{
		return;
	}
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const APawn* Pawn = Owner ? Owner->GetPawn() : nullptr;
	UWorld* World = GetWorld();
	if (!Pawn || !World || !Owner->PlayerCameraManager)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	const UPTHudSettings* Settings = GetDefault<UPTHudSettings>();
	const FVector Here = Pawn->GetActorLocation();
	const float CameraYaw = Owner->PlayerCameraManager->GetCameraRotation().Yaw;
	const APTCreatureCharacter* Partner = FindOwnPartner();
	UpdateGround(Here, CameraYaw);

	// The radar.
	const float Radius = DiscSize * 0.5f - 6.f;
	int32 Used = 0;
	const auto Place = [&](const AActor& Actor, const FLinearColor& Color, float Size)
	{
		bool bInside = false;
		const FVector2D Point = MinimapPoint(FVector2D(Actor.GetActorLocation() - Here), CameraYaw, Settings->MinimapRange, Radius, bInside);
		if (!bInside || !Dots.IsValidIndex(Used))
		{
			return;
		}
		UBorder* Dot = Dots[Used++];
		Dot->SetBrush(PTUIStyle::Round(Color, Size * 0.5f, PTUIStyle::Ink(0.8f), 1.f));
		Dot->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (UCanvasPanelSlot* DotSlot = Cast<UCanvasPanelSlot>(Dot->Slot))
		{
			DotSlot->SetSize(FVector2D(Size, Size));
			DotSlot->SetPosition(FVector2D(DiscSize * 0.5, DiscSize * 0.5) + Point);
		}
	};
	for (TActorIterator<APTNpcActor> It(World); It; ++It)
	{
		Place(**It, PTUIStyle::Gold(), 8.f);
	}
	for (TActorIterator<APTCharacterBase> It(World); It; ++It)
	{
		if (*It == Pawn)
		{
			continue;
		}
		// Only the player's own creature and its party: no creature of the world, no stranger (the owner, 18/10).
		if (const APTCreatureCharacter* Creature = Cast<APTCreatureCharacter>(*It))
		{
			if (Creature == Partner)
			{
				Place(*Creature, PTUIStyle::Cyan(), 7.f);
			}
		}
		else if (IsPartyMember(*It))
		{
			Place(**It, FLinearColor::White, 8.f);
		}
	}
	for (int32 Index = Used; Index < Dots.Num(); ++Index)
	{
		Dots[Index]->SetVisibility(ESlateVisibility::Collapsed);
	}
	Needle->SetRenderTransformAngle(Pawn->GetActorRotation().Yaw - CameraYaw);

	ZoneText->SetText(ZoneName(*World, Here));

	if (UOverlaySlot* CornerSlot = Cast<UOverlaySlot>(CornerRow->Slot))
	{
		CornerSlot->SetPadding(FMargin(0.f, 0.f, 24.f, CornerBottom(GetCachedGeometry().GetLocalSize())));
	}

	// The keys of this device.
	const bool bGamepad = Owner->IsUsingGamepad();
	const bool bTouch = IsOnTouch();
	for (int32 Index = 0; Index < ButtonKeys.Num() && Settings->SystemButtons.IsValidIndex(Index); ++Index)
	{
		FString KeyLabel = ButtonKey(Settings->SystemButtons[Index], bGamepad, bTouch);
		if (const UPTInputConfig* Input = Owner->GetInputConfig(); Input && !bGamepad && !bTouch)
		{
			const FName Id = Settings->SystemButtons[Index].Id;
			const UInputAction* Action = Id == TEXT("Bag") ? Input->Bag.Get() : Id == TEXT("Map") ? Input->Map.Get()
				: Id == TEXT("Menu") ? Input->Menu.Get() : nullptr;
			if (Action)
			{
				KeyLabel = Owner->GetKeyboardKey(Action).GetDisplayName(false).ToString();
			}
		}
		ButtonKeys[Index]->SetText(FText::AsCultureInvariant(KeyLabel));
		ButtonKeyChips[Index]->SetVisibility(KeyLabel.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	// The ball.
	const int32 BallKind = Owner->GetSelectedBallKind();
	const UPTItemSubsystem* Items = UPTItemSubsystem::Get(this);
	const FPTItemDefinition* Ball = Items && BallKind > 0 ? Items->FindItem(BallKind) : nullptr;
	// The ball lives in the quick items under the move bar; here only the aim speaks, while it is up.
	BallSlot->SetVisibility(Ball && Owner->IsAimingBall() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (Ball)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Name"), Ball->GetDisplayName());
		Args.Add(TEXT("Count"), FText::AsNumber(Owner->CountBallsOfKind(BallKind)));
		// While the ball is aimed (mouse) the slot says what the click does, in gold.
		const bool bAiming = Owner->IsAimingBall();
		BallText->SetText(bAiming ? FText::FromStringTable(PTUIStringTables::UI, TEXT("Hud.BallAim"))
			: FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Hud.Ball")), Args));
		BallText->SetColorAndOpacity(FSlateColor(bAiming ? PTUIStyle::Gold() : FLinearColor::White));
		if (bAiming != bShowsAim)
		{
			bShowsAim = bAiming;
			BallSlot->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.8f), 11.f, bAiming ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.14f), 1.f));
		}
		const UPTInputConfig* Input = Owner->GetInputConfig();
		const FString KeyLabel = Input && !bGamepad && !bTouch ? Owner->GetKeyboardKey(Input->ThrowBall).GetDisplayName(false).ToString()
			: ButtonKey(Settings->BallButton, bGamepad, bTouch);
		BallKey->SetText(FText::AsCultureInvariant(KeyLabel));
		BallKeyChip->SetVisibility(KeyLabel.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	// The states of the creature that is out.
	const UAbilitySystemComponent* ASC = Partner ? Partner->GetAbilitySystemComponent() : nullptr;
	const TArray<FPTStatusChip> Definitions = PTStatusChips::Definitions();
	const TArray<FPTStatusChip> Chips = ASC ? PTStatusChips::List(*ASC) : TArray<FPTStatusChip>();
	for (int32 Index = 0; Index < StatePills.Num() && StateTexts.IsValidIndex(Index) && Definitions.IsValidIndex(Index); ++Index)
	{
		const FPTStatusChip* Chip = Chips.FindByPredicate([&Definitions, Index](const FPTStatusChip& Candidate)
		{
			return Candidate.Tag == Definitions[Index].Tag;
		});
		StatePills[Index]->SetVisibility(Chip ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (Chip)
		{
			StateTexts[Index]->SetText(PTStatusChips::ChipText(*Chip));
		}
	}
	StateRow->SetVisibility(Chips.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}
