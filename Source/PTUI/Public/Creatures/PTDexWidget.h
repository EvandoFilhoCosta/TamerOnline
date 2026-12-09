// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "GameplayTagContainer.h"
#include "PTDexWidget.generated.h"

class UBorder;
class UImage;
class UPTIndexedButton;
class UTextBlock;
class UVerticalBox;
struct FPTDexEntry;
struct FStreamableHandle;

/**
 * The creature index (ui.md 5.3, docs/UI/telas/Bestiary.dc.html; Vol. 2 ch. 11.3): the whole screen, opened and closed
 * by IA_Dex (P, the gamepad View button, the touch "Dex" button) and by the Start menu's tile. On the left every
 * species of the game in pages of forty, "???" until the character has seen it; on the right the page of the selected
 * one: its picture (PTCreatureArt), types, what the character knows of it, how it evolves and the trainer level it
 * needs. It reads the owner's replicated index (UPTDexComponent) and the species data. Read only.
 */
UCLASS()
class PTUI_API UPTDexWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 Columns = 8;
	static constexpr int32 Rows = 5;
	static constexpr int32 PageSize = Columns * Rows;

	/**
	 * One line per entry, in species order (pure, for the test): "No. 004 Creature004: caught", "... caught (shiny too)",
	 * "No. 006 Creature006: seen". NameOf gives a species' display name (empty = not loaded yet: "?").
	 */
	static TArray<FText> BuildLines(const TArray<FPTDexEntry>& Entries, TFunctionRef<FText(int32)> NameOf);
	/** The "Where to find" lines (pure): one per place, or the "no record" line when there is none. */
	static FText WhereLines(const TArray<FText>& Places, const FText& None);
	/** The types that hit a species of DefenderTypes harder than normal (pure), in AllTypes' order. */
	static TArray<FGameplayTag> WeakTypes(const struct FPTTypeChart& Chart, const FGameplayTagContainer& DefenderTypes, const TArray<FGameplayTag>& AllTypes);
	/** The types that hit for less than normal, using the same type chart as combat. */
	static TArray<FGameplayTag> ResistTypes(const struct FPTTypeChart& Chart, const FGameplayTagContainer& DefenderTypes, const TArray<FGameplayTag>& AllTypes);
	/** One move of the species' page (pure): its name, with the trainer level it needs when that is above 1. */
	static FText MoveLine(const FText& Name, int32 MinTrainerLevel, const FText& LevelFormat);
	/** A move with every data-driven unlock gate used by the creature screen. */
	static FText MoveUnlockLine(const FText& Name, int32 MinTrainerLevel, int32 GrowthStep, const FText& LevelFormat,
		const FText& GrowthFormat, const FText& BothFormat);
	/** Requirements printed under one step of the evolution line. */
	static FText EvolutionNeedLine(int32 TrainerLevel, const FText& ItemName, int32 GrowthStep, const FText& LevelFormat,
		const FText& ItemFormat, const FText& GrowthFormat, const FText& AllFormat);
	/** The String Table key of the register button's label (pure): register, registered already, or not seen yet. */
	static FName RegisterKey(bool bCaught, bool bRegistered);
	/** A species' number as the index writes it (pure): 4 is "004". */
	static FString NumberText(int32 SpeciesId);
	/** Does an entry pass the filter (pure)? 0 all, 1 seen, 2 caught. The others are drawn faded, as on the canvas. */
	static bool PassesFilter(int32 Filter, bool bSeen, bool bCaught);
	/**
	 * The evolution line of SpeciesId, from its first form (pure): EvolvesTo answers the next form of a species (0 =
	 * none). At most MaxForms, and never a loop.
	 */
	static TArray<int32> EvolutionLine(int32 SpeciesId, const TArray<int32>& AllIds, TFunctionRef<int32(int32)> EvolvesTo, int32 MaxForms = 3);
	/**
	 * Where the selection goes (pure): Index is a position in the whole list of Count species; the grid is Columns
	 * wide. Left and right stop at the ends of the list; up and down move a row and stop at the first and last rows.
	 */
	static int32 MoveSelection(int32 Index, int32 DeltaRow, int32 DeltaColumn, int32 Count);

	bool IsOpen() const { return bOpen; }
	int32 GetSelectedSpecies() const { return AllIds.IsValidIndex(Selected) ? AllIds[Selected] : 0; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** While open, the screen also refreshes on this timer (the index, the species and the pictures may arrive late). */
	UPROPERTY(EditDefaultsOnly, Category = "Layout", meta = (ClampMin = "0.1"))
	float RefreshInterval = 0.3f;

private:
	static constexpr int32 CloseButtonIndex = 10000;
	static constexpr int32 FilterButtonBase = 1000;
	static constexpr int32 PageButtonBase = 2000;
	static constexpr int32 RegisterButtonIndex = 3000;
	/** Over the HUD's own panels, under the boxes that ask something. */
	static constexpr int32 ScreenZOrder = 25;

	void BuildLayout();
	void Toggle();
	void HandlePanelShouldClose(const UObject* Panel);
	void Refresh();
	void HandleClicked(int32 Index);
	FLinearColor TypeColorOf(const class UPTSpeciesData* Species) const;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CountText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ShowingText;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> FilterFrames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> FilterTexts;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> PageButtons;

	// The forty cells of a page.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> CellButtons;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> CellFrames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> CellNumbers;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> CellMarks;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> CellDiscs;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> CellPictures;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> CellNames;

	// The page of the selected species.
	UPROPERTY(Transient)
	TObjectPtr<UBorder> DetailPanel;
	UPROPERTY(Transient)
	TObjectPtr<UBorder> DetailDisc;
	UPROPERTY(Transient)
	TObjectPtr<UImage> DetailPicture;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailNumber;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailName;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> TypePills;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> TypeTexts;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> WhereText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> WeakText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ResistsText;
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> MovesList;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> GrowthText;
	TSharedPtr<FStreamableHandle> MovesHandle;
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> KnownBlock;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> EvoDiscs;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> EvoPictures;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> EvoNames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> EvoNeeds;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MinLevelText;
	UPROPERTY(Transient)
	TObjectPtr<UPTIndexedButton> RegisterButton;
	UPROPERTY(Transient)
	TObjectPtr<UBorder> RegisterFrame;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> RegisterText;

	bool bOpen = false;
	bool bLayered = false;
	int32 Filter = 0;
	/** A position in AllIds (every species of the game, by number). */
	int32 Selected = 0;
	TArray<int32> AllIds;
	FTimerHandle RefreshTimer;
	FDelegateHandle ToggleHandle;
	FDelegateHandle PanelCloseHandle;
	TSharedPtr<FStreamableHandle> SpeciesHandle;
};
