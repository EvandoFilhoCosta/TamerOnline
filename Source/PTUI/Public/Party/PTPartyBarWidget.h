// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Creatures/PTPartner.h"
#include "PTPartyBarWidget.generated.h"

class UButton;
class UTextBlock;
struct FStreamableHandle;

/**
 * The party bar (equipe.md, the user's block 7): the team's records, up to 6, on the left of the screen. Each slot shows
 * its key (F1-F6), the species name and its state (out, fainted, or its HP). A click or a tap on a slot asks the server
 * to release that creature, recalling the partner first (Net.Action.SwapPartner, APTPlayerController::RequestSwapPartner);
 * the server decides, including the swap cooldown.
 *
 * Reads the owner's records (owner-only replication) and the active record id from its PlayerState. Updates on a timer
 * (UpdateInterval), no tick. A placeholder layout built in code; the final look comes with the UI chapter. Gamepad: the
 * party wheel (reserved D-pad Right) comes later; touch taps the slots.
 */
UCLASS()
class PTUI_API UPTPartyBarWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** "HP 45", "Out", "Fainted" (PTUI String Table), pure for the test. */
	static FText FormatState(bool bOut, float CurrentHP);
	/** The state text of the creature that is out: "Out", "Staying" or "Attacking" (pure). */
	static FText FormatOutState(EPTPartnerOrder Order);
	/** "Ball: <name> x<count>" (pure). */
	static FText FormatBall(const FText& Name, int32 Count);
	/** The hint under the column (pure): the PTUI key for the device in use. */
	static FString HintKey(bool bGamepad, bool bTouch);
	/** The fraction a pill's health bar shows (pure): 0 for a fainted one, never above 1, 0 when the maximum is unknown. */
	static float HealthFraction(float CurrentHP, float MaxHP);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(EditDefaultsOnly, Category = "Layout")
	float UpdateInterval = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Layout")
	FMargin ScreenPadding = FMargin(24.f, 0.f, 0.f, 220.f);

private:
	static constexpr int32 MaxSlots = 6;
	// The pill of screen 2.1 of the canvas.
	/** Screen 2.1: a pill is 196 wide, the one that is out 212. */
	static constexpr float PillWidth = 196.f;
	static constexpr float ActivePillWidth = 212.f;
	static constexpr float PillRadius = 24.f;
	static constexpr float FaceDiameter = 40.f;

	void BuildLayout();
	void Refresh();
	void Pick(int32 SlotIndex);

	UFUNCTION()
	void OnSlot0Clicked() { Pick(0); }
	UFUNCTION()
	void OnSlot1Clicked() { Pick(1); }
	UFUNCTION()
	void OnSlot2Clicked() { Pick(2); }
	UFUNCTION()
	void OnSlot3Clicked() { Pick(3); }
	UFUNCTION()
	void OnSlot4Clicked() { Pick(4); }
	UFUNCTION()
	void OnSlot5Clicked() { Pick(5); }

	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> SlotButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> SlotNames;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> SlotStates;

	/** The round face of a pill, in the colour of the species' first type (screen 2.1 of the canvas). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UBorder>> SlotFaces;

	/** The species' icon on the face (PTCreatureArt); hidden when this machine has none. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UImage>> SlotIcons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<class USizeBox>> SlotSizes;

	/** The thin health bar of a pill. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UProgressBar>> SlotBars;

	/** Under the slots: the kind of ball the next throw uses and how many are left (IA_CycleBall changes it). */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BallText;

	FTimerHandle Timer;
	TSharedPtr<FStreamableHandle> SpeciesHandle;
};
