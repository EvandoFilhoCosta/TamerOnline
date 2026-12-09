// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Appearance/PTAppearanceTypes.h"
#include "Creatures/PTCreatureInstance.h"
#include "Creatures/PTDexComponent.h"
#include "Items/PTItemTypes.h"
#include "PTPersistence.generated.h"

class APlayerController;
class AController;
class APTPlayerState;

/**
 * Everything of a character that outlives a session (M5, docs/gdd/contas.md section 7): what character_load answers and
 * what character_save takes. Plain data; the backend service (PTOnline) only carries it as text.
 */
struct PTGAMEPLAY_API FPTCharacterSnapshot
{
	FGuid CharacterId;
	FString Name;
	/** The optimistic save version: a save only lands when the stored version is still this one. */
	int32 Version = 0;
	int32 StaffRole = 0;
	int32 TrainerLevel = 1;
	/** Experience inside TrainerLevel. */
	int64 TrainerXp = 0;
	int64 Money = 0;
	/** The map the character was in (its short name) and where; Position counts only on that map. */
	FString Region;
	FVector Position = FVector::ZeroVector;
	bool bHasAppearance = false;
	FPTAppearance Appearance;
	TArray<FPTCreatureInstance> Team;
	TArray<FPTCreatureInstance> Depot;
	TArray<FPTItemInstance> Items;
	TArray<FPTDexEntry> Dex;
	/** Things that happen once per character (the starter was chosen...). */
	TArray<FName> Flags;
	/** Numbers a character keeps by name (a quest's count): stored in the same "flags" object, as numbers. */
	TMap<FName, int32> Counters;
	/** The format the stored save was written in (FromLoadJson); a save is always written in CurrentFormat. */
	int32 Format = 1;
	/** System mail still waiting (format 2). Its items are in Items, with the mail as their container. */
	TArray<FPTMailMessage> Mails;
	/** Once-per-character records of the world: opened chests... (format 2). */
	TArray<FName> Records;
};

namespace PTCharacterSnapshot
{
	/**
	 * The format a save is written in. 1: the character, creatures, items, index, flags. 2 (2026-10-14): + system mail and
	 * once-per-character records. A new field with a sensible default needs no new number; a change of meaning does, with
	 * its step in FromLoadJson (a stored save of an older format must keep loading: PT.Gameplay.Persistence.OldSaves).
	 * A save of a NEWER format than this server knows is refused: an old server must never overwrite it.
	 */
	inline constexpr int32 CurrentFormat = 2;

	/** Server: what the character is right now. */
	PTGAMEPLAY_API FPTCharacterSnapshot Capture(const APTPlayerState& Player);
	/** Server, at join (before the body exists): the stored character becomes this player's. */
	PTGAMEPLAY_API void Apply(APTPlayerState& Player, const FPTCharacterSnapshot& Snapshot);
	/** The p_data of character_save. The same character gives the same text, so "did anything change" is a comparison. */
	PTGAMEPLAY_API FString ToSaveJson(const FPTCharacterSnapshot& Snapshot);
	/** Reads character_load's answer. False when it is not a character (null, an error). */
	PTGAMEPLAY_API bool FromLoadJson(const FString& Json, FPTCharacterSnapshot& Out);
	PTGAMEPLAY_API FString GuidToText(const FGuid& Id);
}

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UPTPersistence : public UInterface
{
	GENERATED_BODY()
};

/**
 * The service that stores characters (implemented by a game instance subsystem of PTOnline; none in a bare test world).
 * The game mode asks it at the three moments of a session; the game itself never knows where a character is stored.
 * Without it, or while it is not active, everything is as before M5: nothing is loaded and nothing is saved.
 */
class PTGAMEPLAY_API IPTPersistence
{
	GENERATED_BODY()

public:
	/** The game instance's service, or null. */
	static IPTPersistence* Find(const UObject* WorldContext);

	/** Server: the world started (the service registers this server). */
	virtual void ServerStarted(UWorld& World) = 0;
	/** Server, PreLogin: Done("") lets the player in, anything else is the refusal's text. May answer later. */
	virtual void AdmitPlayer(const FString& Options, TFunction<void(const FString& /*Error*/)> Done) = 0;
	/** Server, the player's controller and PlayerState exist, the body not yet. True when a stored character was applied. */
	virtual bool PlayerJoined(APlayerController& Player, const FString& Options) = 0;
	/** Server: the player is leaving (its partner is already back in its record). */
	virtual void PlayerLeaving(AController& Player) = 0;
	/** Server: something that must not be lost just happened to this character (the game asks, the service decides how). */
	virtual void SaveSoon(APTPlayerState& Player) = 0;
};
