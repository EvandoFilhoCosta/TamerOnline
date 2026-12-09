// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Common/PTIndexedButton.h"
#include "Components/TextBlock.h"
#include "Engine/DeveloperSettings.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"
#include "PTUI.generated.h"

PTUI_API DECLARE_LOG_CATEGORY_EXTERN(LogPTUI, Log, All);

/** Ids of the code String Tables registered by the PTUI module (FText::FromStringTable(Id, Key)). */
namespace PTUIStringTables
{
	/** Placeholder screens built in code: the body pick screen, touch button labels. */
	PTUI_API extern const FName UI;
}

/**
 * Sizes of the placeholder HUD built in code (the move bar, the party bar, the messages), in one place. The user's
 * rule (ADR-025 §10): nothing oversized, nothing that takes screen space it doesn't need. The final look comes with
 * the UI stage and its own style assets.
 */
/** The three families of the UI canvas (docs/UI/LEIA-ME.md). */
UENUM()
enum class EPTFont : uint8
{
	/** Barlow: every running text and label. */
	Text,
	/** Teko: names and big numbers. */
	Display,
	/** JetBrains Mono: keys, costs, small tags. */
	Mono,
};

USTRUCT()
struct FPTFontFace
{
	GENERATED_BODY()

	UPROPERTY(config, EditAnywhere, Category = "Fonts")
	EPTFont Family = EPTFont::Text;

	UPROPERTY(config, EditAnywhere, Category = "Fonts")
	FName Weight;

	UPROPERTY(config, EditAnywhere, Category = "Fonts", meta = (AllowedClasses = "/Script/Engine.FontFace"))
	FSoftObjectPath Face;
};

/** The font files of the UI, by family and weight. Values live in DefaultGame.ini [/Script/PTUI.PTUIFontSettings]. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "TamerOnline UI Fonts"))
class PTUI_API UPTUIFontSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere, Category = "Fonts")
	TArray<FPTFontFace> Faces;
};

/** The User Interface materials of the HUD (Tools/unreal/ui_materials.py). */
enum class EPTUIMaterial : uint8
{
	/** A ring or a wedge filled by a fraction: the orb's half rings, a cooldown. */
	Radial,
	/** A disc shaded as a ball: the orb's body. */
	Sphere,
	/** A picture cut to a circle: a portrait. */
	Circle,
	/** A scene capture of the game's own character drawn over a screen (parameters Picture and Exposure). */
	Capture,
	/** The minimap's ground: a piece of the map's picture cut to a circle (Picture, Center, Yaw, RangeU, RangeV, Ground). */
	MapDisc,
};

/** The line icons drawn for the HUD (Tools/ui/make_line_icons.py). */
enum class EPTUIIcon : uint8
{
	Bag,
	Map,
	Menu,
	Lock,
	Trainer,
	// The tiles of the Start menu (ui.md 4.1).
	Team,
	Dex,
	Quests,
	Events,
	Social,
	Pass,
	Shop,
	Trophy,
	Settings,
	/** The panels' close X. */
	Close,
	Count,
};

class UImage;
class UTexture2D;

namespace PTUIStyle
{
	/** Where a HUD material or line icon lives (tests check that the asset is there). */
	PTUI_API FSoftObjectPath MaterialPath(EPTUIMaterial Which);
	PTUI_API FSoftObjectPath IconPath(EPTUIIcon Which);
	/** A dynamic instance of a HUD material for one widget, or null when the asset is missing (the widget keeps a plain look). */
	PTUI_API class UMaterialInstanceDynamic* MakeMaterial(UObject* Outer, EPTUIMaterial Which);
	/** A line icon (small: loaded on the spot), or null. */
	PTUI_API class UTexture2D* LineIcon(EPTUIIcon Which);
	/** A brush that draws Material at Size. */
	PTUI_API FSlateBrush MaterialBrush(class UMaterialInterface* Material, float Size);
	/** Image shows Texture as big as fits in a Box x Box square, keeping the picture's own proportions (null: unchanged). */
	PTUI_API void SetPictureFit(::UImage* Image, ::UTexture2D* Texture, float Box);
	/** The size of a Width x Height picture made as big as fits in a Box x Box square (pure). */
	PTUI_API FVector2D FitInBox(float Width, float Height, float Box);
	/** The shared 28 px rounded X used at the top right of every closable panel. */
	PTUI_API UPTIndexedButton* MakeCloseButton(class UWidgetTree* Tree, int32 Index, FPTOnIndexedButtonClicked OnClicked);

	inline constexpr int32 Title = 13;
	inline constexpr int32 Body = 11;
	inline constexpr int32 Small = 9;

	// Trade.dc.html: the bag's small cells and their gap; the decrement control keeps the existing one-unit action.
	inline constexpr float TradeBagCellSize = 60.f;
	inline constexpr float TradeBagGap = 8.f;
	inline constexpr float TradeBagRadius = 12.f;
	inline constexpr float TradeBagStepHeight = 32.f;
	inline constexpr int32 TradeBagCountFont = 9;
	inline constexpr int32 TradeBagTextFont = 12;

	// Interact.dc.html: canvas pixels become Slate points at 0.75.
	inline constexpr float PromptKeySize = 16.5f;
	inline constexpr float PromptRadius = 10.5f;
	inline constexpr float PromptBorder = 0.75f;
	inline constexpr float PromptGap = 4.5f;
	inline constexpr float PromptInset = 2.25f;
	inline constexpr float PromptEndInset = 7.5f;
	inline constexpr float PromptKeyInset = 3.75f;
	inline constexpr int32 PromptFont = 10;
	inline constexpr int32 PromptKeyFont = 8;
	inline constexpr int32 NpcLabelFont = 8;
	inline constexpr int32 NpcLabelSpacing = 60;
	inline constexpr float PromptFadeSeconds = 0.25f;
	inline constexpr float WorldHudInterval = 0.02f;
	inline constexpr int32 TargetPlateFont = 9;
	inline constexpr float TargetBarWidth = 52.5f;
	inline constexpr float TargetBarHeight = 3.75f;
	inline constexpr float TargetBarRadius = 2.25f;
	inline constexpr float TargetPlateGap = 2.25f;
	inline constexpr float WorldLabelShadow = 0.75f;

	/**
	 * A font of the canvas at Size: Weight is "Regular", "Medium", "SemiBold" or "Bold" (the first one the family has
	 * when it lacks that one). The engine's font when the assets are missing.
	 */
	PTUI_API FSlateFontInfo Font(EPTFont Which, int32 Size, FName Weight = TEXT("SemiBold"));
	PTUI_API void SetFont(UTextBlock* Text, EPTFont Which, int32 Size, FName Weight = TEXT("SemiBold"));
	/** The text font of the canvas (Barlow SemiBold) at Size: what every label built in code uses. */
	PTUI_API void SetFontSize(UTextBlock* Text, int32 Size);

	// --- "Modelo A" of the canvas (docs/UI/telas/*.dc.html; ui.md section 7). The colours are the files' own, written
	// as sRGB bytes; the fonts of the canvas (Teko, Barlow, JetBrains Mono) are not in the project yet. ---
	inline FLinearColor Hex(uint8 R, uint8 G, uint8 B, float Alpha = 1.f)
	{
		FLinearColor Color = FLinearColor::FromSRGBColor(FColor(R, G, B));
		Color.A = Alpha;
		return Color;
	}
	inline FLinearColor Cyan(float Alpha = 1.f) { return Hex(0x4e, 0xe3, 0xff, Alpha); }
	inline FLinearColor Gold(float Alpha = 1.f) { return Hex(0xff, 0xcf, 0x4a, Alpha); }
	inline FLinearColor Ink(float Alpha = 1.f) { return Hex(0x0b, 0x12, 0x24, Alpha); }
	inline FLinearColor Glass(float Alpha = 0.84f) { return Hex(0x0c, 0x12, 0x24, Alpha); }
	inline FLinearColor Label() { return Hex(0x93, 0xa3, 0xc7); }
	inline FLinearColor HealthGreen() { return Hex(0x6b, 0xe0, 0x8f); }
	inline FLinearColor ManaBlue() { return Hex(0x5a, 0xa9, 0xff); }
	inline FLinearColor Danger() { return Hex(0xff, 0x6b, 0x6b); }
	inline FLinearColor PromptGlass(float Alpha = 0.88f) { return Hex(0x09, 0x0e, 0x1e, Alpha); }
	inline FLinearColor PromptKeyInk() { return Hex(0x08, 0x10, 0x1f); }
	inline FLinearColor KeyboardKey() { return Hex(0xc9, 0xd3, 0xea); }

	/** A filled shape with round corners and (optionally) a thin outline: the panels, pills and buttons of the canvas. */
	inline FSlateBrush Round(const FLinearColor& Fill, float Radius, const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.f)
	{
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = FSlateColor(Fill);
		Brush.OutlineSettings = FSlateBrushOutlineSettings(FVector4(Radius, Radius, Radius, Radius), FSlateColor(Outline), OutlineWidth);
		return Brush;
	}
	/** The ".glass" panel of the canvas. */
	inline FSlateBrush GlassPanel(float Radius, const FLinearColor& Outline = FLinearColor(1.f, 1.f, 1.f, 0.1f))
	{
		return Round(Glass(), Radius, Outline, 1.f);
	}
	/** Green above half, gold to a quarter, red below (the thin health bars of the canvas). */
	inline FLinearColor HealthColor(float Fraction)
	{
		return Fraction > 0.5f ? HealthGreen() : Fraction > 0.25f ? Gold() : Danger();
	}
}
