// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTHostility.h"
#include "Characters/PTCreatureCharacter.h"
#include "Creatures/PTCreatureVariants.h"
#include "World/PTCapabilities.h"
#include "Characters/PTCharacterBase.h"

bool UPTHostility::CanDamage(const AActor* Attacker, const AActor* Victim)
{
	if (!Victim)
	{
		return false;
	}
	const FPTHostilityInfo VictimInfo = GetInfo(Victim);
	if (!Attacker)
	{
		return CanDamageInfo(nullptr, VictimInfo);
	}
	const FPTHostilityInfo AttackerInfo = GetInfo(Attacker);
	return CanDamageInfo(&AttackerInfo, VictimInfo);
}

bool UPTHostility::CanDamageInfo(const FPTHostilityInfo* Attacker, const FPTHostilityInfo& Victim)
{
	if (!Attacker)
	{
		return true; // the world: traps, hazards, GM damage
	}
	if (Victim.Kind == EPTBodyKind::Trainer && Victim.bHasActiveCreature)
	{
		return false; // a covered trainer: attacks never reach it, area attacks included (combate.md §8)
	}
	if (Attacker->Actor && Attacker->Actor == Victim.Actor)
	{
		return false;
	}
	if (Attacker->Side && Attacker->Side == Victim.Side)
	{
		return false; // a trainer and its own creatures
	}
	if (Attacker->GroupId != 0 && Attacker->GroupId == Victim.GroupId)
	{
		return false; // party members, pack members
	}
	if (Attacker->bDuelOnly && Victim.Kind == EPTBodyKind::Trainer)
	{
		return false; // a trainer's creature never hits a trainer: the fight is between the creatures (ADR-033)
	}
	if (Attacker->bDuelOnly || Victim.bDuelOnly)
	{
		// A trainer's creature and its challenger: only the two sides of that fight.
		// A party's dungeon run: every member of it is the challenger's side (the owner, 19/10).
		const FPTHostilityInfo& Duel = Attacker->bDuelOnly ? *Attacker : Victim;
		const UObject* Other = Attacker->bDuelOnly ? Victim.Side : Attacker->Side;
		const bool bChallenger = Other && (Duel.DuelSide == Other || Duel.DuelAllies.Contains(Other));
		return bChallenger && !(Attacker->bDuelOnly && Victim.bDuelOnly);
	}

	const bool bAttackerWild = Attacker->Faction == EPTFaction::Wild;
	const bool bVictimWild = Victim.Faction == EPTFaction::Wild;
	if (bAttackerWild != bVictimWild)
	{
		return true; // wild vs players
	}
	if (bAttackerWild)
	{
		return false; // wild creatures don't fight each other
	}
	return ArePvPEnemies(*Attacker, Victim);
}

bool UPTHostility::CanTarget(const AActor* Chooser, const AActor* Target)
{
	if (!Chooser || !Target)
	{
		return false;
	}
	// A sanctuary (a town): nothing wild chooses someone who stands in it, so a chase ends at its edge.
	// (A trainer's creature fights where its trainer stands, a town included.)
	if (const APTCreatureCharacter* Creature = Cast<APTCreatureCharacter>(Chooser); Creature && !Creature->IsPartner()
		&& !PTCreatureVariants::IsTrainerTeam(Creature->GetVariant()))
	{
		const UPTZoneSubsystem* Zones = UPTZoneSubsystem::Get(Target);
		if (Zones && Zones->NumZones() > 0 && Zones->GetRulesAt(Target->GetActorLocation()).bSanctuary)
		{
			return false;
		}
	}
	const FPTHostilityInfo ChooserInfo = GetInfo(Chooser);
	return CanTargetInfo(&ChooserInfo, GetInfo(Target));
}

bool UPTHostility::CanTargetInfo(const FPTHostilityInfo* Chooser, const FPTHostilityInfo& Target)
{
	// Someone has to choose: the world (traps) hits areas, it never picks a target.
	return Chooser && CanDamageInfo(Chooser, Target);
}

bool UPTHostility::ArePvPEnemies(const FPTHostilityInfo& /*A*/, const FPTHostilityInfo& /*B*/)
{
	// Accepted duel, free arena and ranked (E1/E2) will answer here. Until then, players never hurt each other.
	return false;
}

FPTHostilityInfo UPTHostility::GetInfo(const AActor* Actor)
{
	if (const APTCharacterBase* Character = Cast<APTCharacterBase>(Actor))
	{
		return Character->GetHostilityInfo();
	}
	FPTHostilityInfo Info;
	Info.Actor = Actor;
	return Info;
}
