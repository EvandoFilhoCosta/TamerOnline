// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "PTCapabilities.generated.h"

class UBoxComponent;
class UPTSpeciesData;
struct FPTCreatureInstance;

/**
 * What a place allows (foundation F12; Vol. 2 ch. 14, Vol. 3 ch. 14). Data on a zone volume. A capability is a
 * Capability.* gameplay tag (Surf, Fly, Cut...); the same tags are on the species that have them.
 */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTZoneRules
{
	GENERATED_BODY()

	/** Capabilities nobody may use here (no mount in a dungeon, no fly in a cave, no surf in an event area). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone", meta = (Categories = "Capability"))
	FGameplayTagContainer Forbidden;

	/** Capabilities that need VIP here (the rule is switched off by policy for now, Vol. 4; the data exists from day one). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone", meta = (Categories = "Capability"))
	FGameplayTagContainer RequiresVip;

	/** Capabilities a team must have to be here at all (an island only reached by Surf; checked by whoever lets players in). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone", meta = (Categories = "Capability"))
	FGameplayTagContainer RequiredToEnter;

	/**
	 * A town (a safe area, mundo.md): nothing wild chooses a target that stands in here (UPTHostility::CanTarget), so a
	 * chase ends at its edge. Players never hurt each other anywhere yet; when duels exist they are refused here too.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	bool bSanctuary = false;

	/**
	 * The region this zone is part of (a route, a town: "Route1", "Aurora"). A party shares a defeat's experience among
	 * the members in the same region, at any height (the owner, 18/10). None: the map and whether it is a town decide.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	FName Region;

	/** The rules of two overlapping zones: everything either forbids, asks VIP for or requires. */
	void Append(const FPTZoneRules& Other);
};

/** Why a capability can or can't be used (server). */
UENUM()
enum class EPTCapabilityCheck : uint8
{
	Allowed,
	/** Not a Capability.* tag. */
	UnknownCapability,
	/** No creature of the team has it (or none the trainer's level may use). */
	NoCreature,
	/** The zone forbids it. */
	ForbiddenHere,
	/** The zone asks VIP for it and the player has none. */
	NeedsVip,
};

/**
 * Species and zone capabilities (foundation F12): pure rules. Which species has which capability is data
 * (species.csv `capabilities`), what a place allows is data on its zone volume. No movement mode and no obstacle uses
 * them yet (surf, fly, ride: M9; cut, rock smash, headbutt: M10): this is the one question they will all ask.
 */
namespace PTCapabilities
{
	/** Every Capability.* tag the project knows. */
	PTGAMEPLAY_API const FGameplayTagContainer& GetAll();

	PTGAMEPLAY_API bool SpeciesHas(const UPTSpeciesData& Species, const FGameplayTag& Capability);

	/**
	 * The first creature of Team that has Capability and that a trainer of TrainerLevel may use (pure). FindSpecies
	 * gives the loaded species of an id (null = unknown: that record is skipped). Fainted creatures count: a field
	 * capability is the party's, as with the HMs (Vol. 3 ch. 14). Null if none.
	 */
	PTGAMEPLAY_API const FPTCreatureInstance* FindCreatureWith(TConstArrayView<FPTCreatureInstance> Team, const FGameplayTag& Capability, int32 TrainerLevel,
		TFunctionRef<const UPTSpeciesData*(int32)> FindSpecies);

	/** May a team with (or without) a creature that has Capability use it where Rules apply (pure)? */
	PTGAMEPLAY_API EPTCapabilityCheck Check(const FGameplayTag& Capability, bool bTeamHasIt, const FPTZoneRules& Rules, bool bHasVip);

	/** The capabilities a team lacks to enter a place with Rules (pure): empty = it may enter. */
	PTGAMEPLAY_API FGameplayTagContainer MissingToEnter(const FPTZoneRules& Rules, const FGameplayTagContainer& TeamCapabilities);

	PTGAMEPLAY_API const TCHAR* LexToString(EPTCapabilityCheck Check);
}

/**
 * A box that gives its rules to everything inside it (F12): placed in a map, read by UPTZoneSubsystem. It is only
 * data: it blocks nothing and replicates nothing (both server and clients load it with the map). Overlapping zones add up.
 */
UCLASS()
class PTGAMEPLAY_API APTZoneRulesVolume : public AActor
{
	GENERATED_BODY()

public:
	APTZoneRulesVolume();

	const FPTZoneRules& GetRules() const { return Rules; }
	/** For tools and tests; designers set the rules in the details panel. */
	void SetRules(const FPTZoneRules& InRules) { Rules = InRules; }
	void SetBoxExtent(const FVector& Extent);

	/** Is Point inside the box (any rotation and scale)? */
	bool Contains(const FVector& Point) const;

protected:
	/** A zone is known to its world as soon as it exists there (before anything begins play), until it is gone. */
	virtual void PostInitializeComponents() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Destroyed() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zone")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	FPTZoneRules Rules;
};

/** Where the zones of a world are found (F12): the rules that apply at a point. */
UCLASS()
class PTGAMEPLAY_API UPTZoneSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UPTZoneSubsystem* Get(const UObject* WorldContext);

	/** The rules at Location: every zone that contains it, added up. No zone = no rule (everything allowed). */
	FPTZoneRules GetRulesAt(const FVector& Location) const;

	void Register(APTZoneRulesVolume* Zone);
	void Unregister(APTZoneRulesVolume* Zone);
	/** The zones that still exist. */
	int32 NumZones() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	TArray<TWeakObjectPtr<APTZoneRulesVolume>> Zones;
};
