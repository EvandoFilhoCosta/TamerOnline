// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class APTPlayerState;
class APlayerController;
class UAbilitySystemComponent;
class UPTCreatureTeamComponent;
class UPTSpeciesData;
struct FPTCreatureInstance;

/**
 * An honest "no" about the partner that the player is told on the HUD (2026-10-08): none of these is a hacked
 * request, so none is a rejection. The HUD's text is "Partner.<name>" in the PTUI String Table.
 */
enum class EPTPartnerNotice : uint8
{
	/** The trainer's level is below the species' minimum (a Creature006 given to a level 1 trainer). */
	LevelTooLow,
	/** That creature is fainted. */
	Fainted,
	/** Every creature of the team is fainted. */
	NoConsciousCreature,
	/** The swap cooldown still runs. */
	SwapCooldown,
	/** Stay / Come back (Vol. 2 ch. 6.3): the partner now stays, now follows again, or none is out. */
	Staying,
	Following,
	NoPartnerOut,
	/** A gate that only lets through who has a creature (APTGateVolume). */
	NeedPartnerFirst,
	/** A first creature was asked for by a character that has one already. */
	StarterAlreadyHave,
	/** Deep water and no creature of the team that can Surf (or the zone forbids it): back to the shore. */
	NeedSurf,
	/** A ride was asked for and no creature of the team carries a trainer (Capability.Ride) at the trainer's level. */
	NeedRide,
	/** A ride was asked for where the zone forbids it. */
	RideForbidden,
	/** A ride was asked for in a fight, fainted or in the water. */
	RideBusy,
	/** On the creature's back (walking) / flying / on foot again. */
	Riding,
	Flying,
	OnFoot,
	/** Fishing (night item 3): the line is cast / something bites, press again / caught / it got away / no rod / the spot is someone else's. */
	FishCast,
	FishBite,
	FishCaught,
	FishEscaped,
	NeedRod,
	FishSpotTaken,
	/** Headbutt (night item 4): nothing fell / a creature fell. */
	HeadbuttNothing,
	HeadbuttFell,
	/** Citizenship (ADR-035): bought, a faint brings you back to this city's Center / not enough money. */
	CitizenBought,
	CitizenNoMoney,
};

/** What the partner that is out is doing, for its owner's HUD (the party bar; 2026-10-10). */
enum class EPTPartnerOrder : uint8
{
	/** Following its trainer (or nothing is out). */
	Follow,
	/** Told to stay. */
	Stay,
	/** Engaged: it keeps attacking a target by itself. */
	Attack,
};

/** Why a release can't happen (server; the controller turns it into a rejection or a notice). */
enum class EPTReleaseCheck : uint8
{
	Ok,
	NoTrainer,
	TrainerDead,
	AlreadyOut,
	NoConsciousCreature,
	LevelTooLow,
};

/**
 * The partner's lifecycle on the server (Vol. 2 ch. 6.1, M2 S5): release the lead conscious record as a body beside
 * its trainer, recall it writing its vitals back into the record, and the checks between. Shared by the controller's
 * Net.Action.TogglePartner, the game mode (faint, logout) and the tests.
 */
namespace PTPartner
{
	/** The checks before a release, given the record and its loaded species (pure; PT.Gameplay.Partner.ReleaseCheck). */
	PTGAMEPLAY_API EPTReleaseCheck CheckRelease(bool bHasTrainerBody, bool bTrainerDead, bool bAlreadyOut,
		const FPTCreatureInstance* Record, int32 SpeciesMinTrainerLevel, int32 TrainerLevel);

	PTGAMEPLAY_API const TCHAR* LexToString(EPTReleaseCheck Check);

	/** The String Table key suffix of a notice ("LevelTooLow"...). */
	PTGAMEPLAY_API const TCHAR* LexToString(EPTPartnerNotice Notice);

	/**
	 * Server: releases the lead conscious record of Player's team, or the record with InstanceId when it is valid (the
	 * party bar). The species and the body class load asynchronously; OnDone runs with the result (Ok once the body
	 * exists).
	 */
	PTGAMEPLAY_API void Release(APlayerController& Player, TFunction<void(EPTReleaseCheck)> OnDone, const FGuid& InstanceId = FGuid());

	/**
	 * May the trainer swap now (equipe.md §2)? Yes once Cooldown seconds passed since the last swap, or at once when
	 * the partner fainted since then (pure; PT.Gameplay.Partner.SwapRule).
	 */
	PTGAMEPLAY_API bool CanSwap(double Now, double LastSwapTime, float Cooldown, bool bFaintedSinceSwap);

	/**
	 * Server: every record of Team back to full HP and MP from data (a fainted one is conscious again). FindSpecies
	 * returns the loaded species of an id, or null (that record is skipped). Returns how many records were restored.
	 */
	PTGAMEPLAY_API int32 HealRecords(UPTCreatureTeamComponent& Team, TFunctionRef<const UPTSpeciesData*(int32)> FindSpecies);

	/**
	 * Server: the one "heal the team" service (the staff command PTHealTeam and the test healer NPC): loads the species,
	 * then HealRecords, restores the active partner's body too if it is out and conscious, and the living trainer's HP.
	 */
	PTGAMEPLAY_API void HealTeam(APlayerController& Player);

	/**
	 * Server: the trainer's own vitals back to full (the same heal service; the trainer's ASC is on its PlayerState).
	 * A dead trainer is not revived: false, nothing changes.
	 */
	PTGAMEPLAY_API bool HealTrainer(UAbilitySystemComponent* TrainerASC, bool bDead);

	/** Server: recalls the partner, if any: its Health and Mana go back into its record, then the body is removed. */
	PTGAMEPLAY_API bool Recall(APTPlayerState& Trainer);
}
