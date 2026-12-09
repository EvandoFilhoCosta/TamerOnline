// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTStarter.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTCreatureStats.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTSpeciesData.h"
#include "Framework/PTPlayerState.h"
#include "PTGameplay.h"

const FName PTStarter::ChosenFlag(TEXT("starter"));
const TCHAR* PTStarter::RivalFlagPrefix = TEXT("rival_");

EPTStarterCheck PTStarter::Check(TConstArrayView<int32> Offered, int32 SpeciesId, bool bAlreadyChose, int32 OwnedCreatures, bool bAtProfessor,
	int32 TrainerLevel, int32 MaxTrainerLevel, const FString& Nickname)
{
	if (SpeciesId <= 0 || !Offered.Contains(SpeciesId))
	{
		return EPTStarterCheck::NotOffered;
	}
	if (bAlreadyChose)
	{
		return EPTStarterCheck::AlreadyChosen;
	}
	if (OwnedCreatures > 0)
	{
		return EPTStarterCheck::HasCreatures;
	}
	if (!bAtProfessor)
	{
		return EPTStarterCheck::TooFar;
	}
	if (TrainerLevel > MaxTrainerLevel)
	{
		return EPTStarterCheck::LevelTooHigh;
	}
	return IsValidNickname(Nickname) ? EPTStarterCheck::Ok : EPTStarterCheck::BadNickname;
}

bool PTStarter::IsValidNickname(const FString& Nickname, int32 MaxLen)
{
	if (Nickname.IsEmpty())
	{
		return true;
	}
	if (Nickname.Len() > MaxLen || Nickname.StartsWith(TEXT(" ")) || Nickname.EndsWith(TEXT(" ")) || Nickname.Contains(TEXT("  ")))
	{
		return false;
	}
	for (const TCHAR Char : Nickname)
	{
		if (!FChar::IsAlpha(Char) && Char != TEXT(' '))
		{
			return false;
		}
	}
	return true;
}

int32 PTStarter::RivalPick(TConstArrayView<int32> Offered, int32 Mine)
{
	const int32 Index = Offered.IndexOfByKey(Mine);
	return Index == INDEX_NONE || Offered.Num() < 2 ? 0 : Offered[(Index + 1) % Offered.Num()];
}

const TCHAR* PTStarter::LexToString(EPTStarterCheck Check)
{
	switch (Check)
	{
	case EPTStarterCheck::Ok: return TEXT("ok");
	case EPTStarterCheck::NotOffered: return TEXT("the species is not offered");
	case EPTStarterCheck::AlreadyChosen: return TEXT("this character chose already");
	case EPTStarterCheck::HasCreatures: return TEXT("the character owns a creature");
	case EPTStarterCheck::TooFar: return TEXT("not at someone who offers starters");
	case EPTStarterCheck::LevelTooHigh: return TEXT("the trainer is past the starter level");
	case EPTStarterCheck::BadNickname: return TEXT("bad nickname");
	default: return TEXT("?");
	}
}

bool PTStarter::ShouldGiveDevStarter(EPTStartingCreatureMode Mode, const TArray<FString>& Maps, const FString& MapName, bool bStoredCharacter)
{
	return !bStoredCharacter && Mode == EPTStartingCreatureMode::DevStarter && (Maps.IsEmpty() || Maps.Contains(MapName));
}

int32 PTStarter::Give(APTPlayerState& Player, const UPTSpeciesData& Species, TConstArrayView<EPTPotentialTier> Potential, const FString& Nickname,
	TConstArrayView<int32> Offered)
{
	UPTCreatureTeamComponent* Team = Player.GetCreatureTeam();
	if (!Team)
	{
		return -1;
	}
	FPTCreatureInstance Record = PTCreatureStats::MakeNewRecord(Species, EPTPotentialTier::Regular, EPTCreatureOrigin::Starter);
	for (int32 Stat = 0; Stat < FMath::Min(Potential.Num(), static_cast<int32>(EPTPotentialStat::Count)); ++Stat)
	{
		Record.Potential[Stat] = Potential[Stat];
	}
	Record.Nickname = Nickname;
	Record.OriginalTrainerId = Player.GetCharacterId();
	Record.CaughtAt = FDateTime::UtcNow();

	const int32 Rival = RivalPick(Offered, Species.SpeciesId);
	const bool bHadFlag = Player.HasCharacterFlag(ChosenFlag);
	Player.SetCharacterFlag(ChosenFlag);
	if (Team->AddCreature(Record) != EPTTeamAddResult::Added)
	{
		if (!bHadFlag)
		{
			Player.ClearCharacterFlag(ChosenFlag);
		}
		return -1;
	}
	if (Rival > 0)
	{
		Player.SetCharacterFlag(FName(*FString::Printf(TEXT("%s%d"), RivalFlagPrefix, Rival)));
	}
	UE_LOG(LogPTGameplay, Log, TEXT("%s chose its first creature: %s (the rival took species %d)"), *Player.GetPlayerName(), *Record.Describe(), Rival);
	return Rival;
}
