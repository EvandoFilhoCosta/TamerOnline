// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Creatures/PTCreatureTypes.h"
#include "GameplayTagContainer.h"
#include "PTCreatureInstance.generated.h"

/**
 * A status the creature carries in its ball (the owner, 18/10: a burn or a poison doesn't end by recalling): which,
 * and the seconds it still had when it went back. The clock stops in the ball; it goes on when the creature comes out.
 */
USTRUCT(BlueprintType)
struct FPTStoredStatus
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Status")
	FGameplayTag Status;

	UPROPERTY(EditAnywhere, Category = "Status")
	float Seconds = 0.f;

	bool operator==(const FPTStoredStatus& Other) const { return Status == Other.Status && Seconds == Other.Seconds; }
};

/** The path picked where a move's upgrade has a choice (PTMoveUpgrades). */
UENUM(BlueprintType)
enum class EPTMovePath : uint8
{
	None,
	A,
	B,
};

/** Upgrade progress of one learned move (M4: PTMoveUpgrades, ideias-backlog.md #2). */
USTRUCT(BlueprintType)
struct FPTMoveProgress
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Move")
	uint16 MoveId = 0;

	UPROPERTY(EditAnywhere, Category = "Move")
	uint8 UpgradeLevel = 0;

	/** The paths picked at the first and at the second level that has a choice (None until that level is reached). */
	UPROPERTY(EditAnywhere, Category = "Move")
	EPTMovePath FirstPath = EPTMovePath::None;

	UPROPERTY(EditAnywhere, Category = "Move")
	EPTMovePath SecondPath = EPTMovePath::None;

	bool operator==(const FPTMoveProgress& Other) const
	{
		return MoveId == Other.MoveId && UpgradeLevel == Other.UpgradeLevel && FirstPath == Other.FirstPath && SecondPath == Other.SecondPath;
	}
};

/**
 * Foundation F5: a creature that belongs to someone (Vol. 2 ch. 4.3, ADR-012). The creature is this record; an actor in
 * the world is only its manifestation, created from it and written back to it. Every creature has a unique InstanceId
 * (trade anti-duplication, support, a shiny's history). Many fields only get systems in later milestones (enhancement,
 * forms, skins, eggs, TMs, items); they exist now because adding a field to every saved creature later is expensive.
 *
 * Only small ids are stored: species, forms, skins, moves and items are looked up in data. There is no level and no XP:
 * a creature's power comes from its species, its trainer's level, its potential and its enhancement (F6).
 */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTCreatureInstance
{
	GENERATED_BODY()

	// --- Identity ---
	/** Unique forever; created on the server (FGuid::NewGuid). Invalid = an empty record. */
	UPROPERTY(EditAnywhere, Category = "Identity")
	FGuid InstanceId;

	/** UPTSpeciesData::SpeciesId (ADR-012: the national dex number). Evolving changes this, never the instance. */
	UPROPERTY(EditAnywhere, Category = "Identity")
	uint16 SpeciesId = 0;

	/** 0 = the species' normal form (forms: E1). */
	UPROPERTY(EditAnywhere, Category = "Identity")
	uint8 FormId = 0;

	/** 0 = none (addons: E1). */
	UPROPERTY(EditAnywhere, Category = "Identity")
	uint16 SkinId = 0;

	/** Player-chosen; empty = the species name. Validated on the server (UPTCreatureSettings::MaxNicknameLength). */
	UPROPERTY(EditAnywhere, Category = "Identity")
	FString Nickname;

	// --- State ---
	/** Written back when the creature is recalled (M2 S5). */
	UPROPERTY(EditAnywhere, Category = "State")
	float CurrentHP = 0.f;

	UPROPERTY(EditAnywhere, Category = "State")
	float CurrentMP = 0.f;

	/** Stays with the creature. Leader and Shadow captain are spawn variants and never reach the record (Vol. 2 ch. 9). */
	UPROPERTY(EditAnywhere, Category = "State")
	bool bShiny = false;

	/** Reserved (F5, 2026-10-02): rolled at capture or set by the species later; nothing reads it yet. */
	UPROPERTY(EditAnywhere, Category = "State")
	EPTCreatureGender Gender = EPTCreatureGender::Genderless;

	// --- Quality (F6 layers) ---
	/** Per EPTPotentialStat; rolled on the server at capture (F15, M4). */
	UPROPERTY(EditAnywhere, Category = "Quality", meta = (ArraySizeEnum = "EPTPotentialStat"))
	EPTPotentialTier Potential[(uint8)EPTPotentialStat::Count] = {};

	/** Per EPTEnhancementStat; enhancement levels (E1). */
	UPROPERTY(EditAnywhere, Category = "Quality", meta = (ArraySizeEnum = "EPTEnhancementStat"))
	uint8 Enhancement[(uint8)EPTEnhancementStat::Count] = {};

	/** Growth steps bought with elemental cubes (ADR-033 section 3). */
	UPROPERTY(EditAnywhere, Category = "Quality")
	uint8 GrowthStep = 0;

	/** The statuses it carries in the ball (PTStatus::CaptureStored / RestoreStored); a full heal empties it. */
	UPROPERTY(EditAnywhere, Category = "Quality")
	TArray<FPTStoredStatus> Statuses;

	// --- Moves ---
	/** The moves Skills 1-6 command (0 = empty slot). */
	UPROPERTY(EditAnywhere, Category = "Moves")
	uint16 EquippedMoves[PTCreature::NumMoveSlots] = {};

	/** Moves taught by TM, beyond the species list (reserved). */
	UPROPERTY(EditAnywhere, Category = "Moves")
	TArray<uint16> TaughtMoves;

	/** Upgrade levels and paths of learned moves (M4: PTMoveUpgrades). They travel with the creature. */
	UPROPERTY(EditAnywhere, Category = "Moves")
	TArray<FPTMoveProgress> MoveProgress;

	/** Upgrade points this creature earned itself (quests, rewards), on top of the ones its trainer's level gives. */
	UPROPERTY(EditAnywhere, Category = "Moves")
	uint16 BonusMovePoints = 0;

	/** Experience this creature earned while it was out (progressao.md): it pays upgrade points, never a level. */
	UPROPERTY(EditAnywhere, Category = "Moves")
	int64 Xp = 0;

	// --- Items (M3) ---
	UPROPERTY(EditAnywhere, Category = "Items")
	int32 HeldItemId = 0;

	UPROPERTY(EditAnywhere, Category = "Items")
	int32 MegaStoneId = 0;

	// --- Origin ---
	UPROPERTY(EditAnywhere, Category = "Origin")
	EPTCreatureOrigin Origin = EPTCreatureOrigin::Capture;

	/** The character that first owned it (M5: character ids). Zero until then. */
	UPROPERTY(EditAnywhere, Category = "Origin")
	FGuid OriginalTrainerId;

	/** Server UTC time it entered the game. */
	UPROPERTY(EditAnywhere, Category = "Origin")
	FDateTime CaughtAt;

	/** The item id of the ball it was caught with (M3/M4); 0 = none. */
	UPROPERTY(EditAnywhere, Category = "Origin")
	int32 BallType = 0;

	UPROPERTY(EditAnywhere, Category = "Origin")
	EPTBinding Binding = EPTBinding::Free;

	bool IsValid() const { return InstanceId.IsValid() && SpeciesId != 0; }

	EPTPotentialTier GetPotential(EPTPotentialStat Stat) const { return Potential[static_cast<int32>(Stat)]; }
	uint8 GetEnhancement(EPTEnhancementStat Stat) const { return Enhancement[static_cast<int32>(Stat)]; }

	/** Every field equal (InstanceId included). */
	bool operator==(const FPTCreatureInstance& Other) const;
	bool operator!=(const FPTCreatureInstance& Other) const { return !(*this == Other); }

	/** For logs: "Species 4 {guid}". */
	FString Describe() const;

	/**
	 * The equipped moves as a list, slot by slot (what is saved: a list with no fixed length), and back. A shorter saved
	 * list (a record from when the bar had six moves) leaves the new slots empty; a longer one is cut at the bar's size.
	 */
	TArray<int32> GetEquippedMoveList() const;
	void SetEquippedMoveList(TConstArrayView<int32> Moves);
};
