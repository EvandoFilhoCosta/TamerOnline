// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTStarter.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTSpeciesData.h"
#include "Framework/PTPersistence.h"
#include "Framework/PTPlayerState.h"
#include "Tests/PTTestWorld.h"
#include "World/PTCapabilities.h"
#include "World/PTGateVolume.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTStarterTest, "PT.Gameplay.Creature.Starter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTStarterTest::RunTest(const FString& Parameters)
{
	using namespace PTStarter;
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	const TArray<int32>& Offered = Settings->StarterSpecies;
	if (!TestEqual(TEXT("The project offers three first creatures"), Offered.Num(), 3))
	{
		return false;
	}
	const int32 Max = Settings->StarterMaxTrainerLevel;

	// The request, as the server checks it.
	TestTrue(TEXT("A new character at the professor picks one of the three"), Check(Offered, Offered[1], false, 0, true, 1, Max, FString()) == EPTStarterCheck::Ok);
	TestTrue(TEXT("A species that is not offered"), Check(Offered, 6, false, 0, true, 1, Max, FString()) == EPTStarterCheck::NotOffered);
	TestTrue(TEXT("Species 0"), Check(Offered, 0, false, 0, true, 1, Max, FString()) == EPTStarterCheck::NotOffered);
	TestTrue(TEXT("A second time"), Check(Offered, Offered[0], true, 0, true, 1, Max, FString()) == EPTStarterCheck::AlreadyChosen);
	TestTrue(TEXT("A character that owns a creature (the depot counts)"), Check(Offered, Offered[0], false, 1, true, 1, Max, FString()) == EPTStarterCheck::HasCreatures);
	TestTrue(TEXT("Away from the professor"), Check(Offered, Offered[0], false, 0, false, 1, Max, FString()) == EPTStarterCheck::TooFar);
	TestTrue(TEXT("Past the starter level"), Check(Offered, Offered[0], false, 0, true, Max + 1, Max, FString()) == EPTStarterCheck::LevelTooHigh);
	TestTrue(TEXT("A nickname of letters"), Check(Offered, Offered[0], false, 0, true, 1, Max, TEXT("Little Flame")) == EPTStarterCheck::Ok);
	TestTrue(TEXT("A nickname with a number"), Check(Offered, Offered[0], false, 0, true, 1, Max, TEXT("Flame2")) == EPTStarterCheck::BadNickname);
	TestFalse(TEXT("A nickname too long"), IsValidNickname(TEXT("Abcdefghijklm")));
	TestFalse(TEXT("A nickname with two spaces together"), IsValidNickname(TEXT("A  B")));
	TestTrue(TEXT("No nickname is fine"), IsValidNickname(FString()));

	// The rival takes the one that beats the choice of the player: the list is grass, fire, water.
	TestEqual(TEXT("Grass: the rival takes fire"), RivalPick(Offered, Offered[0]), Offered[1]);
	TestEqual(TEXT("Fire: the rival takes water"), RivalPick(Offered, Offered[1]), Offered[2]);
	TestEqual(TEXT("Water: the rival takes grass"), RivalPick(Offered, Offered[2]), Offered[0]);
	TestEqual(TEXT("Not in the list: no rival"), RivalPick(Offered, 6), 0);

	// Who gets the dev starter: never a stored character, only on the listed maps.
	const TArray<FString> Maps = { TEXT("L_Dev") };
	TestTrue(TEXT("The test map: the dev starter"), ShouldGiveDevStarter(EPTStartingCreatureMode::DevStarter, Maps, TEXT("L_Dev"), false));
	TestFalse(TEXT("The opening map: none (the professor gives it)"), ShouldGiveDevStarter(EPTStartingCreatureMode::DevStarter, Maps, TEXT("L_Starter"), false));
	TestFalse(TEXT("A stored character: never"), ShouldGiveDevStarter(EPTStartingCreatureMode::DevStarter, Maps, TEXT("L_Dev"), true));
	TestFalse(TEXT("Mode None: never"), ShouldGiveDevStarter(EPTStartingCreatureMode::None, Maps, TEXT("L_Dev"), false));
	TestTrue(TEXT("The project keeps the dev starter on the map of the battery"), ShouldGiveDevStarter(Settings->StartingCreatureMode, Settings->DevStarterMaps, TEXT("L_Dev"), false));
	TestFalse(TEXT("...and gives none on the opening map"), ShouldGiveDevStarter(Settings->StartingCreatureMode, Settings->DevStarterMaps, TEXT("L_Starter"), false));

	// The gate and the town.
	TestTrue(TEXT("The gate turns back who has no creature"), APTGateVolume::ShouldTurnBack(0));
	TestFalse(TEXT("...and lets through who has one, even in the depot"), APTGateVolume::ShouldTurnBack(1));
	FPTZoneRules Route;
	FPTZoneRules Town;
	Town.bSanctuary = true;
	Route.Append(Town);
	TestTrue(TEXT("Overlapping zones: a sanctuary stays one"), Route.bSanctuary);

	// Giving it: the record, the once-per-character mark, and the save that follows carries both.
	const UPTSpeciesData* Species = LoadObject<UPTSpeciesData>(nullptr, TEXT("/Game/TamerOnline/Data/Creatures/Species/DA_PT_Species_Creature007.DA_PT_Species_Creature007"));
	if (!TestNotNull(TEXT("The species of the third starter exists"), Species))
	{
		return false;
	}
	TestEqual(TEXT("...with the id the project offers"), static_cast<int32>(Species->SpeciesId), Offered[2]);
	FPTTestWorld TestWorld;
	APTPlayerState* Player = TestWorld.World->SpawnActor<APTPlayerState>();
	Player->SetCharacter(FGuid::NewGuid(), 0);
	const TArray<EPTPotentialTier> Potential = { EPTPotentialTier::Good, EPTPotentialTier::Regular };
	TestEqual(TEXT("The character gets it and the rival takes grass"), Give(*Player, *Species, Potential, TEXT("Shelly"), Offered), Offered[0]);
	const TArray<FPTCreatureInstance> Team = Player->GetCreatureTeam()->GetRecords();
	if (TestEqual(TEXT("One creature in the team"), Team.Num(), 1))
	{
		TestTrue(TEXT("It is a starter with the nickname, the rolled potential and the character as its first trainer"), Team[0].Origin == EPTCreatureOrigin::Starter
			&& Team[0].Nickname == TEXT("Shelly") && Team[0].Potential[0] == EPTPotentialTier::Good && Team[0].OriginalTrainerId == Player->GetCharacterId());
	}
	TestTrue(TEXT("The choice is marked"), Player->HasCharacterFlag(ChosenFlag));
	TestTrue(TEXT("A second request is refused"), Check(Offered, Offered[0], Player->HasCharacterFlag(ChosenFlag), 0, true, 1, Max, FString()) == EPTStarterCheck::AlreadyChosen);
	TestTrue(TEXT("...also because it owns a creature now"), Check(Offered, Offered[0], false, Team.Num(), true, 1, Max, FString()) == EPTStarterCheck::HasCreatures);
	const FPTCharacterSnapshot Saved = PTCharacterSnapshot::Capture(*Player);
	TestTrue(TEXT("What is saved carries the creature, the mark and the pick of the rival (a reconnect keeps the choice)"), Saved.Team.Num() == 1
		&& Saved.Flags.Contains(ChosenFlag) && Saved.Flags.Contains(FName(*FString::Printf(TEXT("%s%d"), RivalFlagPrefix, Offered[0]))));
	return true;
}

#endif
