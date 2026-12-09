// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTMoveBarWidget.generated.h"

class UBorder;
class UHorizontalBox;
class UTextBlock;
class UAbilitySystemComponent;
class APTCreatureCharacter;

/**
 * The move bar (M2 S6, ADR-016): the partner's 6 equipped moves while it is out. Each slot shows the slot number (the
 * Skill key), the move's localized name, its MP cost and the cooldown left, and is dimmed when the move can't be used
 * now (cooling down, not enough MP, no living target selected). Purely a view: the server decides (Net.Action.UseMove).
 *
 * Reads the owner's partner from replication only: its granted abilities (the move data is each spec's source object),
 * its Mana and its cooldown tags reach the trainer's client through Mixed replication (ADR-004). Updates on a timer
 * (UpdateInterval), no tick. A placeholder layout built in code; the final look comes with the UI chapter.
 */
UCLASS()
class PTUI_API UPTMoveBarWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** "8 MP · 2.5 s" style detail of a slot (PTUI String Table), pure for the test. */
	static FText FormatDetail(float ManaCost, float CooldownLeft);
	/** The seconds on a cooling slot (pure): one decimal under 10 s ("2.5"), whole above ("12"). */
	static FText FormatCooldown(float SecondsLeft);
	/** "300 / 900" (pure): what the orb writes for HP and for MP, rounded, never above the maximum. */
	static FText FormatVital(float Current, float Max);
	/** How many slots sit on each side of the orb (the canvas draws 3 + 3 for six moves; the game has NumMoveSlots). */
	static int32 SlotsPerSide(int32 NumSlots) { return (NumSlots + 1) / 2; }
	/** The pieces of the orb's health arc: how many of Num are lit at Fraction (pure). Empty only at zero health. */
	static int32 LitSegments(float Fraction, int32 Num);
	/** What a slot's key reads (pure): its number on the keyboard, the pad's label when there is one for it. */
	static FString KeyLabel(int32 SlotIndex, bool bGamepad, const TArray<FString>& PadLabels);
	/** Each half of the orb's ring (health on the left, MP on the right) is this many pieces. */
	static constexpr int32 NumArcSegments = 20;
	/**
	 * Where a piece of the ring sits, in degrees clockwise from the top (pure): both halves fill from the bottom up, the
	 * health half along the left, the MP half along the right (screen 2.1).
	 */
	static float ArcAngle(int32 Index, int32 Num, bool bLeftHalf);
	/** How far a slot is pushed down (px): the slots of each side come down in an arc, the outer one lowest (pure). */
	static float SlotDrop(int32 SlotIndex, int32 NumSlots);
	/** What the orb shows (pure): the trainer when no creature is out or the player asked for it. */
	static bool ShowsTrainer(bool bHasPartner, bool bAskedForTrainer) { return !bHasPartner || bAskedForTrainer; }
	/** Pure: how much of a cooldown is left, 0 to 1 (0 when the whole is unknown). */
	static float CooldownFraction(float Left, float Whole) { return Whole > 0.f ? FMath::Clamp(Left / Whole, 0.f, 1.f) : 0.f; }
	/** What a quick item's key reads on this device (pure): the ball's, the quick item's, then the keys after the moves. */
	static FString QuickKeyLabel(int32 QuickIndex, bool bGamepad, int32 EquippedSlots, const class UPTHudSettings& Hud);

	/** The first rectangle that holds Point, or INDEX_NONE (pure: which slot the mouse is on). */
	static int32 PickUnder(TConstArrayView<FBox2D> Rects, const FVector2D& Point);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	/** A usable item dragged out of the bag onto quick slot 1-3 goes there (Net.Action.SetQuickItem). */
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	UPROPERTY(EditDefaultsOnly, Category = "Layout")
	float UpdateInterval = 0.2f;

	UPROPERTY(EditDefaultsOnly, Category = "Layout")
	float BottomOffset = 18.f;

private:
	void BuildLayout();
	void Refresh();
	APTCreatureCharacter* FindOwnPartner() const;

	/** One slot of the bar, as the canvas draws it (screen 2.1): 60 x 60, the key, the type icon, the cost, the cooldown. */
	class USizeBox* BuildSlot(int32 SlotIndex, bool bFixed);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> SlotPanels;

	/** The 3 px stripe at the foot of a slot, in the colour of the move's type. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> SlotStripes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> SlotCosts;

	/** The dark cover with the seconds left while the slot cools down. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> SlotCovers;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> SlotSeconds;

	// The orb in the middle: the creature that is out (its ring follows its health), its name, HP and MP.
	UPROPERTY(Transient)
	TObjectPtr<UBorder> OrbRing;

	/** The health arc around the orb: small pieces that go dark from the end as health goes (screen 2.1). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> ArcSegments;

	// The finished look (2026-10-21): the HUD's materials. Without them (the assets missing) the pieces above stay.
	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> HealthArcMaterial;

	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> ManaArcMaterial;

	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> PortraitMaterial;

	/** One wedge per slot: the cooldown that sweeps away. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UMaterialInstanceDynamic>> CooldownMaterials;

	/** The picture on the orb's corner button (the trainer, or the creature's icon). */
	UPROPERTY(Transient)
	TObjectPtr<class UImage> SwapIcon;

	/** A quick item's own picture (a local sprite), over its coloured disc. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UImage>> QuickIcons;

	/** The MP half of the ring. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> ManaSegments;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> SlotKeys;

	/** The "+" of a slot with no move. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> SlotPlus;
	/** The whole square of each move slot and of each quick item: what the mouse is tested against. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<class USizeBox>> SlotRoots;
	UPROPERTY(Transient)
	TArray<TObjectPtr<class USizeBox>> QuickRoots;
	FDelegateHandle DialogueHandle;

	UPROPERTY(Transient)
	TObjectPtr<class USizeBox> OrbFaceSize;

	/** The small round button on the orb's corner: it swaps the orb between the creature and the trainer. */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SwapLetter;

	bool bOrbShowsTrainer = false;
	void HandleSwap(int32 Index);

	// The quick items under the bar (screen 2.1): the ball that would be thrown, then UPTHudSettings::QuickItemIds.
	static constexpr int32 NumQuickSlots = 4;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> QuickDiscs;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> QuickCounts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> QuickPlus;
	/** The item clock's "pizza" over each quick item (one clock for every item, F08 of 18/10). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UBorder>> QuickCovers;
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UMaterialInstanceDynamic>> QuickCooldownMaterials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> QuickKeys;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> QuickKeyChips;


	bool bShowsPadKeys = false;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> OrbFace;

	UPROPERTY(Transient)
	TObjectPtr<class UImage> OrbIcon;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> OrbName;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> OrbHealth;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> OrbMana;

	/** The move's type icon beside the slot's key (UPTCombatSettings::TypeIcons), hidden until its texture is loaded. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UImage>> SlotIcons;
	TSharedPtr<struct FStreamableHandle> IconsHandle;
	/** Diagnosis of F02 (18/10): the move each slot showed last, and for which creature; a slot that empties is logged. */
	TArray<int32> LastShownMoves;
	TWeakObjectPtr<AActor> LastShownPartner;

	FTimerHandle Timer;
};
