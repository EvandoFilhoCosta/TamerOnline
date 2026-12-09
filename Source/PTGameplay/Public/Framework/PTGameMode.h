// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PTGameMode.generated.h"

struct FPTDefeatedEvent;

/**
 * World rules and player spawning. Exists only on the server.
 * Default classes are set here; the pawn class comes from the BP_PTGameMode config shell.
 *
 * Trainer death (ADR-006): listens to the Defeated event. A defeated trainer gets State.Dead (replicated to everyone),
 * stops, and respawns after UPTCombatSettings::RespawnDelay as a new body at FindRespawnPoint, with full vitals.
 */
UCLASS()
class PTGAMEPLAY_API APTGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	APTGameMode();

	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	/** Where a dead trainer comes back when it has no healing place on this map: a PlayerStart. */
	virtual AActor* FindRespawnPoint(AController* Player);

	/** The prefix of the character flag that names the last place a character was healed: "center.<Map>.<Actor>". */
	static const TCHAR* const CenterFlagPrefix;
	/** That flag for a healer of a map (pure). */
	static FName MakeCenterFlag(const FString& MapName, FName ActorName);
	/** The healer's actor name a character's flags name for MapName, or None: another map's place does not count (pure). */
	static FName FindCenterActor(const TSet<FName>& Flags, const FString& MapName);
	/** Flags with NewCenter as the only healing place: a character has one at a time (pure). */
	static TSet<FName> WithCenter(const TSet<FName>& Flags, FName NewCenter);
	/** Server: Player's team was healed by Healer: a faint brings the trainer back there from now on (saved with the character). */
	void NoteHealedAt(APlayerController& Player, const AActor& Healer);
	/** Server: the healer Player comes back at, if its flag names one that stands in this map. */
	AActor* FindRespawnCenter(const AController* Player) const;

protected:
	/** Preloads the small server data every player needs on join (trainer base stats, level curve, appearance catalog). */
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** With a character store running (IPTPersistence), a player's ticket is redeemed before it is let in (M5). */
	virtual void PreLoginAsync(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, const FOnPreLoginCompleteDelegate& OnComplete) override;
	/** The stored character becomes the player's, before its body exists. */
	virtual FString InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal = TEXT("")) override;

	/** Gives the player its staff role (F17): the dev setting until the backend owns roles (M5). */
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

private:
	void HandleDefeated(const FPTDefeatedEvent& Event);
	void FinishPreLogin(const FString& Error, FString Options, FString Address, FUniqueNetIdRepl UniqueId, FOnPreLoginCompleteDelegate OnComplete);
	void RespawnTrainer(TWeakObjectPtr<AController> WeakController);
	/** Outside Shipping: one record of UPTCreatureSettings::DevStarterSpecies for a trainer with an empty team (M2 S5). */
	void GiveDevStarter(class APTPlayerState& Player);
	/** Removes a fainted body after Delay seconds, unless a capture is running on it (then it waits for the capture). */
	void RemoveBodyAfter(class APTCreatureCharacter& Creature, float Delay);

	/** A wild creature fainted (ADR-013): State.Dead (the faint), then its body is removed after FaintDespawnDelay. */
	void HandleCreatureFainted(class APTCreatureCharacter& Creature, const FPTDefeatedEvent& Event);
	/** A wild creature fainted: who owns the defeat gets experience, and so does the creature it has out (progressao.md). */
	void GrantKillXp(class APTCreatureCharacter& Victim);

	FDelegateHandle DefeatedHandle;

	/** Round-robin cursor over the level's PlayerStarts, so players who join together don't spawn stacked. */
	int32 NextPlayerStartIndex = 0;
};
