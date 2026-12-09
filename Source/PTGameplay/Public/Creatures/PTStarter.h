// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Creatures/PTCreatureTypes.h"
#include "PTStarter.generated.h"

class APTPlayerState;
class UPTSpeciesData;
enum class EPTStartingCreatureMode : uint8;

/** Why a starter request was refused (server), or Ok. */
UENUM()
enum class EPTStarterCheck : uint8
{
	Ok,
	/** The species is not one of the offered ones. */
	NotOffered,
	/** This character chose already (once in a character's life). */
	AlreadyChosen,
	/** The character owns a creature (team or depot): the first creature is for who has none. */
	HasCreatures,
	/** Not at someone who offers starters. */
	TooFar,
	/** The trainer is past the level a first creature is given at. */
	LevelTooHigh,
	BadNickname,
};

/**
 * The first creature (docs/gdd/equipe.md section 8, the user's answer 6 of 2026-10-13): a new character has none and
 * picks one of UPTCreatureSettings::StarterSpecies at an NPC that offers them (APTNpcActor::bOffersStarter), once.
 * Pure rules; the request is Net.Action.ChooseStarter (APTPlayerController::ServerChooseStarter).
 */
namespace PTStarter
{
	/** The once-per-character flag (APTPlayerState::HasCharacterFlag), saved with the character. */
	PTGAMEPLAY_API extern const FName ChosenFlag;
	/** Prefix of the flag that remembers the rival's species ("rival_<id>"). */
	PTGAMEPLAY_API extern const TCHAR* RivalFlagPrefix;

	PTGAMEPLAY_API EPTStarterCheck Check(TConstArrayView<int32> Offered, int32 SpeciesId, bool bAlreadyChose, int32 OwnedCreatures, bool bAtProfessor,
		int32 TrainerLevel, int32 MaxTrainerLevel, const FString& Nickname);

	/** A nickname is optional: empty, or 1 to MaxLen letters with single spaces between words. */
	PTGAMEPLAY_API bool IsValidNickname(const FString& Nickname, int32 MaxLen = 12);

	/**
	 * The rival's creature: the next one of the list after the player's (wrapping). The list is written so that each
	 * entry has the type advantage over the one before it (grass, fire, water). 0 when Mine is not in the list.
	 */
	PTGAMEPLAY_API int32 RivalPick(TConstArrayView<int32> Offered, int32 Mine);

	PTGAMEPLAY_API const TCHAR* LexToString(EPTStarterCheck Check);

	/** The dev starter (pure): never for a stored character, only in DevStarter mode, only on the listed maps (none listed = all). */
	PTGAMEPLAY_API bool ShouldGiveDevStarter(EPTStartingCreatureMode Mode, const TArray<FString>& Maps, const FString& MapName, bool bStoredCharacter);

	/**
	 * Server: the character gets its first creature (Check said Ok). Marks the choice and the rival's pick first, so the
	 * save that follows the team change already carries them. Returns the rival's species, or -1 when the team refused.
	 */
	PTGAMEPLAY_API int32 Give(APTPlayerState& Player, const UPTSpeciesData& Species, TConstArrayView<EPTPotentialTier> Potential, const FString& Nickname,
		TConstArrayView<int32> Offered);
}
