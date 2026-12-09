// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Engine/DeveloperSettings.h"
#include "PTMapWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UImage;
class USizeBox;
class UTextBlock;
class UTexture2D;

/** A map's picture from above (Tools/unreal/map_capture.py writes it and the line). */
USTRUCT()
struct PTUI_API FPTMapPicture
{
	GENERATED_BODY()

	/** The map's short name ("L_Starter"). */
	UPROPERTY(Config, EditAnywhere, Category = "Map")
	FName Map;

	UPROPERTY(Config, EditAnywhere, Category = "Map")
	TSoftObjectPtr<UTexture2D> Picture;

	/** The world point at the picture's middle (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "Map")
	FVector2D Center = FVector2D::ZeroVector;

	/** How much of the world the picture shows (cm): X up the picture, Y across it. */
	UPROPERTY(Config, EditAnywhere, Category = "Map")
	FVector2D Size = FVector2D(10000.0, 10000.0);
};

/** The maps' pictures. [/Script/PTUI.PTMapSettings] of DefaultGame.ini, one +Maps= line each. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "PT Map"))
class PTUI_API UPTMapSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category = "Map")
	TArray<FPTMapPicture> Maps;

	const FPTMapPicture* Find(FName Map) const;
	/** Where a world point falls on the picture (0-1; the top is +X, the right is +Y). Pure. */
	static FVector2D WorldToPicture(const FPTMapPicture& Picture, const FVector2D& World);
};

/**
 * The big map (ui.md 7.1, Map.dc.html; "a rever": PROVISIONAL): the place's picture from above with the player, the
 * team's creature out, healers, shops, dungeon entrances and the other people on it, and a legend. Opened by M, the
 * View button held and the HUD's map button (APTPlayerController::OnMapRequested); a full screen. It changes nothing.
 */
UCLASS()
class PTUI_API UPTMapWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 CloseButtonIndex = 1000;
	static constexpr int32 MaxMarks = 64;
	static constexpr int32 ScreenZOrder = 25;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BuildLayout();
	void Toggle();
	void Refresh();
	void HandleClicked(int32 Index);
	void HandlePanelShouldClose(const UObject* Panel);
	/** The picture of the map in use, loaded on demand; the frame takes its proportions. */
	void LoadPicture();

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Title;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Note;

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> PictureBox;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Picture;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> Marks;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> MarkDots;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Loaded;

	bool bOpen = false;
	bool bLayered = false;
	FName LoadedMap;
	FVector2D Shown = FVector2D::ZeroVector;
	FDelegateHandle OpenHandle;
	FDelegateHandle CloseHandle;
	FTimerHandle RefreshTimer;
};
