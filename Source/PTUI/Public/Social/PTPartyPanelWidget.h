// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTPartyPanelWidget.generated.h"

class UBorder;
class UImage;
class UMaterialInstanceDynamic;
class UProgressBar;
class UTextBlock;
class UVerticalBox;

/** One line of the party panel as the canvas draws it (pure data, PT.UI.PartyPanel). */
struct FPTPartyPanelLine
{
	FString Name;
	bool bLeader = false;
	int32 Level = 0;
	/** 0 = no creature out. */
	int32 SpeciesId = 0;
	/** 0..1; below 0 = not known here (the body is out of sight). */
	float TrainerHealth = -1.f;
	float CreatureHealth = -1.f;
};

/** Widget and portrait references must survive GC while the refresh timer uses them. */
USTRUCT()
struct FPTPartyPanelRow
{
	GENERATED_BODY()
	UPROPERTY(Transient)
	TObjectPtr<UBorder> Card;
	UPROPERTY(Transient)
	TObjectPtr<UImage> Picture;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PictureMaterial;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Name;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Tag;
	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> TrainerBar;
	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> CreatureBar;
	int32 ShownSpecies = -1;
};


/**
 * The party panel of screen 2.1 (night item 9): top left, "Group · shared loot" and one line per OTHER member: the
 * creature it has out (its picture), the name, the tag (LEADER · LV 18, NO CREATURE, LV 17), a thin orange bar of the
 * trainer's health and the creature's. Only a view: the party is APTPlayerController::GetPartyNames, the numbers come
 * from each member's PlayerState (always relevant) and, when its creature is in sight, that body. Hidden with no
 * party and behind full screens (the controller registers ExtraWidgets). No input.
 */
UCLASS()
class PTUI_API UPTPartyPanelWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** The tag of a line (pure): LEADER · LV n, NO CREATURE (a member with nothing out is a target), LV n. */
	static FText TagOf(const FPTPartyPanelLine& Line);
	/** The creature bar's colour by health (pure): green above half, gold above a fifth, red below. */
	static FLinearColor HealthColor(float Fraction);

	/** What the panel shows now (the local player's party, without the local player). */
	TArray<FPTPartyPanelLine> GatherLines() const;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	using FRow = FPTPartyPanelRow;

	void BuildLayout();
	void Refresh();
	FRow& RowAt(int32 Index);

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> List;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Header;

	UPROPERTY(Transient)
	TArray<FPTPartyPanelRow> Rows;
	FTimerHandle Timer;
};
