// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTHudFrameWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UHorizontalBox;
class UTextBlock;
class APTCreatureCharacter;
struct FPTHudButton;
struct FPTItemGrant;

/**
 * The edges of screen 2.1 of the canvas: the round minimap with the place's name (top right), the system buttons and
 * the ball that would be thrown (bottom right), and the states of the creature that is out (over the move bar).
 * Purely a view: the buttons only fire the same delegates the keys fire.
 *
 * The minimap is a radar for now: the trainer in the middle, what is around as dots (wild red, people gold, the own
 * creature cyan), turned with the camera. The ground itself waits for the map capture (ui.md section 8).
 */
UCLASS()
class PTUI_API UPTHudFrameWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * Where something Delta away (world, cm) sits on the disc, in pixels from its centre (pure): up on the disc is where
	 * the camera looks. bInside is false beyond Range (the dot is not drawn).
	 */
	static FVector2D MinimapPoint(const FVector2D& Delta, float CameraYawDegrees, float Range, float Radius, bool& bInside);
	/** The PTWorld key of a place's name (pure): "Zone.<Map>", "Zone.<Map>.Town" inside a safe area. */
	static FString ZoneKey(const FString& MapName, bool bSanctuary);
	/** The name of the place at Location, and its key in OutKey: the town's inside a safe area, else the map's. */
	static FText ZoneName(const UWorld& World, const FVector& Location, FString* OutKey = nullptr);
	/** What a system button's key reads on this device (pure): nothing on touch. */
	static FString ButtonKey(const FPTHudButton& Button, bool bGamepad, bool bTouch);
	/** How far from the foot the corner's buttons sit (pure): beside the move bar, over it on a narrow screen (4:3). */
	static float CornerBottom(const FVector2D& ScreenSize);

	static constexpr int32 NumDots = 32;
	static constexpr float DiscSize = 168.f;
	/** A button of the corner opens something today (pure): the bag, the moves, the index; the map and the menu wait. */
	static bool ButtonWorks(FName Id);
	/** The tiles of the provisional menu, in order (pure): the panels that exist. */
	static TArray<FName> MenuTiles();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BuildLayout();
	void Refresh();
	void HandleButton(int32 Index);
	/** The corner's Menu button: the Start menu, as the key; the game's own choice box only when no menu listens. */
	void OpenMenu();
	/** A screen that does not exist yet says so. */
	void OpenSoon(FName Id);
	void HandleLootReceived(const TArray<FPTItemGrant>& Items, int64 Money, int32 MailedUnits);
	FDelegateHandle MenuHandle;
	FDelegateHandle MapHandle;
	FDelegateHandle LootHandle;
	/** A body of another player of this player's party (the minimap shows only those). */
	bool IsPartyMember(const AActor* Body) const;
	APTCreatureCharacter* FindOwnPartner() const;
	UBorder* MakeKey(UTextBlock*& OutText);

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> DotCanvas;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> Dots;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Needle;

	/** The minimap's ground: the map's picture from above (UPTMapSettings), around the player. */
	UPROPERTY(Transient)
	TObjectPtr<class UImage> GroundPicture;

	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> GroundMaterial;

	UPROPERTY(Transient)
	TObjectPtr<class UTexture2D> GroundTexture;

	FName GroundMap;
	void UpdateGround(const FVector& Here, float CameraYaw);

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ZoneText;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> CornerRow;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> ButtonKeys;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> ButtonKeyChips;

	// The ball that IA_ThrowBall would throw: its name, how many, the key.
	UPROPERTY(Transient)
	TObjectPtr<UBorder> BallSlot;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BallText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BallKey;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> BallKeyChip;

	/** One pill per state the creature can carry (burn, poison, paralysis), shown while it has it. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> StatePills;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> StateTexts;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> StateRow;

	bool bShowsAim = false;

	FTimerHandle Timer;
};
