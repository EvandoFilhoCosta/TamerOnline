// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PTHostility.generated.h"

/** Which side of the world a body fights for. */
UENUM(BlueprintType)
enum class EPTFaction : uint8
{
	/** A trainer, or a creature that belongs to one. */
	Player,
	/** A wild creature. */
	Wild,
};

/** What kind of body it is: the targeting rule treats trainers differently (combate.md §8). */
UENUM(BlueprintType)
enum class EPTBodyKind : uint8
{
	/** Anything else that can be hit (a dummy, a destructible). */
	Other,
	Trainer,
	Creature,
};

/** What the hostility rule needs to know about one body. */
struct FPTHostilityInfo
{
	/** The body itself (the same body never hurts itself). */
	const AActor* Actor = nullptr;
	EPTFaction Faction = EPTFaction::Wild;
	/** The player it belongs to (its PlayerState): a trainer and its partners share it. Null for wild creatures. */
	const UObject* Side = nullptr;
	/** Party (players) or pack (wild) id; 0 = none. Members of the same group never hurt each other. */
	int32 GroupId = 0;
	EPTBodyKind Kind = EPTBodyKind::Other;
	/**
	 * A trainer with a creature in the field: attackers can neither target nor hit it, area attacks included
	 * (combate.md §8). Always false until the active creature exists (M2 S5).
	 */
	bool bHasActiveCreature = false;
	/**
	 * A creature of an NPC trainer's team (treinadores.md): it and DuelSide (the challenger's PlayerState: the trainer
	 * and its creatures) can hurt each other, and nobody else can hurt it or be hurt by it.
	 */
	bool bDuelOnly = false;
	const UObject* DuelSide = nullptr;
	/** The challenger's party in a dungeon run for several players: they are its side too. */
	TArray<const UObject*, TInlineAllocator<4>> DuelAllies;
};

/**
 * Foundation F9: the single rule for who can hurt whom (ADR-006). The damage execution always asks CanDamage first;
 * player target selection (M2 S4) and AI target choice (M2 S7) ask CanTarget.
 */
UCLASS()
class PTGAMEPLAY_API UPTHostility : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Attacker null = the world: always allowed. The attacker is decided by source (combate.md §8,
	 * PTCombat::GetAttacker): damage whose instigator is a creature is an attack, even through a field it cast, so it
	 * never reaches a trainer whose creature is out. Damage with no instigator is a level hazard (lava, a campfire, fire
	 * ground placed in the map, PTDamageSelf): it hits anyone on it, a covered trainer included.
	 */
	UFUNCTION(BlueprintPure, Category = "TamerOnline|Combat")
	static bool CanDamage(const AActor* Attacker, const AActor* Victim);

	/**
	 * The rule, in order: no attacker → yes; a trainer with a creature out → no; same body, same side, same group → no;
	 * a duel creature → only its challenger's side;
	 * exactly one side wild → yes; wild vs wild → no; player vs player → ArePvPEnemies.
	 */
	static bool CanDamageInfo(const FPTHostilityInfo* Attacker, const FPTHostilityInfo& Victim);

	/**
	 * Can Chooser pick Target as the target of an attack (player selection, AI target choice)? Needs a chooser; then
	 * the damage rule, so a trainer with a creature out is never a target (combate.md §8).
	 */
	UFUNCTION(BlueprintPure, Category = "TamerOnline|Combat")
	static bool CanTarget(const AActor* Chooser, const AActor* Target);

	/** The targeting rule on described bodies (testable without actors). */
	static bool CanTargetInfo(const FPTHostilityInfo* Chooser, const FPTHostilityInfo& Target);

	/** Accepted duel, free arena, ranked match: none exists yet, so players never hurt each other (E1/E2). */
	static bool ArePvPEnemies(const FPTHostilityInfo& A, const FPTHostilityInfo& B);

	/** The info for any actor: a PT character describes itself; anything else is a wild body of its own. */
	static FPTHostilityInfo GetInfo(const AActor* Actor);
};
