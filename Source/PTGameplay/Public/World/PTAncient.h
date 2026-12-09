// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/WorldSubsystem.h"
#include "Abilities/PTCombatEffects.h"
#include "Combat/PTKillCredit.h"
#include "PTAncient.generated.h"

struct FPTDefeatedEvent;
struct FPTDamagedEvent;

/** An Ancient boss's anger in its later phases (its Attack): an effect class of its own, so its move buffs stay. */
UCLASS()
class PTGAMEPLAY_API UPTGE_AncientRage : public UPTGE_MoveBuff
{
	GENERATED_BODY()
};

/** The same for its SpAttack. */
UCLASS()
class PTGAMEPLAY_API UPTGE_AncientRageSpecial : public UPTGE_MoveBuff
{
	GENERATED_BODY()
};

/** One Ancient boss of the world's twelve (docs/gdd/ilha-ancestrais.md): its place in the order and what it opens. */
USTRUCT()
struct PTGAMEPLAY_API FPTAncientBoss
{
	GENERATED_BODY()

	/** 1 to 12, the order they are born in. Stable forever. */
	UPROPERTY(config, EditAnywhere, Category = "Ancient", meta = (ClampMin = "1", ClampMax = "12"))
	int32 Step = 1;

	/** The species it is (species.csv); it is drawn as the Ancient variant (much stronger, bigger, never caught). */
	UPROPERTY(config, EditAnywhere, Category = "Ancient")
	int32 SpeciesId = 0;

	/** The island its death opens for everyone (a zone key the map places). */
	UPROPERTY(config, EditAnywhere, Category = "Ancient")
	FName IslandKey;

	/** Days after its death until the next boss is born. */
	UPROPERTY(config, EditAnywhere, Category = "Ancient", meta = (ClampMin = "0"))
	int32 DaysToNext = 7;
};

/** One line of what every helper of a fallen Ancient gets (the owner, 20/10: only those who helped). */
USTRUCT()
struct PTGAMEPLAY_API FPTAncientRewardItem
{
	GENERATED_BODY()

	UPROPERTY(config, EditAnywhere, Category = "Ancient")
	int32 ItemId = 0;

	UPROPERTY(config, EditAnywhere, Category = "Ancient", meta = (ClampMin = "1"))
	int32 Count = 1;
};

/** The Ancient bosses. [/Script/PTGameplay.PTAncientSettings] of DefaultGame.ini, one +Bosses= line each. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Ancient bosses"))
class PTGAMEPLAY_API UPTAncientSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere, Category = "Ancient")
	TArray<FPTAncientBoss> Bosses;

	/**
	 * The phases of a fight (night item 21): each time the boss's health falls to one of these fractions it grows
	 * angrier (its Attack and SpAttack x PhaseOffenseMultiplier, once more per phase). PROVISIONAL.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Phases")
	TArray<float> PhaseHealthFractions;

	UPROPERTY(config, EditAnywhere, Category = "Phases", meta = (ClampMin = "1"))
	float PhaseOffenseMultiplier = 1.25f;

	/** How long a phase's anger lasts (s): the rest of a fight. */
	UPROPERTY(config, EditAnywhere, Category = "Phases", meta = (ClampMin = "1"))
	float PhaseSeconds = 3600.f;

	/**
	 * The reward (the owner, 20/10: exclusive to those who helped, plus bonuses): every side whose share of the damage
	 * reaches MinShare gets the title flag "title.ancient.<Step>" (a PROVISIONAL title), this experience and these items.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Reward", meta = (ClampMin = "0", ClampMax = "1"))
	float MinShare = 0.01f;

	UPROPERTY(config, EditAnywhere, Category = "Reward", meta = (ClampMin = "0"))
	int64 HelperXp = 0;

	UPROPERTY(config, EditAnywhere, Category = "Reward")
	TArray<FPTAncientRewardItem> HelperItems;

	const FPTAncientBoss* FindBySpecies(int32 SpeciesId) const;
	const FPTAncientBoss* FindByStep(int32 Step) const;
};

namespace PTAncient
{
	/** The step a death opens next (pure): the next line's step, or 0 when it was the last one. */
	PTGAMEPLAY_API int32 NextStep(const TArray<FPTAncientBoss>& Bosses, int32 Killed);
	/** The phase at that share of health (pure): how many of the fractions it has fallen to (0 = the first phase). */
	PTGAMEPLAY_API int32 PhaseOf(float HealthFraction, const TArray<float>& Fractions);
	/** The anger of a phase (pure): PerPhase to the power of the phase. */
	PTGAMEPLAY_API float PhaseMultiplier(int32 Phase, float PerPhase);
	/** Whether a side with Damage out of Total helped enough (pure). */
	PTGAMEPLAY_API bool IsHelper(float Damage, float Total, float MinShare);
	/** The title a helper of Step keeps (a character flag, saved). */
	PTGAMEPLAY_API FName TitleFlag(int32 Step);
}

/**
 * Server: watches the defeats; an Ancient boss falling is told to every player (its island appears for everyone) and
 * remembered as the world's step. The backend's world record (world_steps) is written by the online module when it
 * exists; until then the step lives in this server only and is logged.
 */
UCLASS()
class PTGAMEPLAY_API UPTAncientSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** The steps whose boss has fallen on this server (in order). */
	const TArray<int32>& GetKilledSteps() const { return KilledSteps; }

	/** Fired on the server when an Ancient boss falls (Step, SpeciesId): the online module records it. */
	DECLARE_MULTICAST_DELEGATE_TwoParams(FPTOnAncientFallen, int32 /*Step*/, int32 /*SpeciesId*/);
	FPTOnAncientFallen OnAncientFallen;

private:
	void HandleDefeated(const FPTDefeatedEvent& Event);
	/** Everyone who helped bring Boss down: the title, the experience, the items (UPTAncientSettings). */
	void RewardHelpers(const AActor& Boss, int32 Step);
	/** A hit on an Ancient boss: a new phase makes it angrier. */
	void HandleDamaged(const FPTDamagedEvent& Event);
	TArray<int32> KilledSteps;
	/** The phase each living boss has reached. */
	TMap<TWeakObjectPtr<AActor>, int32> Phases;
	/** Who has hurt each living boss: a copy of its kill credit, kept at every hit (the loot forgets it at the defeat). */
	TMap<TWeakObjectPtr<AActor>, FPTContributionLedger> Helpers;
	FDelegateHandle DefeatedHandle;
	FDelegateHandle DamagedHandle;
};
