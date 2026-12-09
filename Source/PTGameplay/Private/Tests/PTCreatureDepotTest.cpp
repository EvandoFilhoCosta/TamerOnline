// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureDepot.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Misc/AutomationTest.h"
#include "PTTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTCreatureDepotTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;

	FPTCreatureMoveRequest GoodRequest(bool bToDepot)
	{
		FPTCreatureMoveRequest Request;
		Request.bToDepot = bToDepot;
		Request.bHasRecord = Request.bAtDepot = true;
		Request.TeamCount = 3;
		Request.TeamCapacity = 6;
		Request.DepotCount = 10;
		Request.DepotCapacity = 120;
		return Request;
	}

	FPTCreatureInstance MakeRecord(int32 SpeciesId)
	{
		FPTCreatureInstance Record;
		Record.InstanceId = FGuid::NewGuid();
		Record.SpeciesId = static_cast<uint16>(SpeciesId);
		Record.CurrentHP = 33.f;
		Record.bShiny = true;
		Record.EquippedMoves[0] = 1;
		Record.MoveProgress.Add({ 1, 2 });
		Record.BonusMovePoints = 4;
		Record.BallType = 12;
		return Record;
	}
}

/** M4 (Vol. 2 ch. 11.1, Vol. 3 ch. 8.3): storing and withdrawing a creature: only at a depot, the team keeps 1 to 6. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureDepotTest, "PT.Gameplay.Creature.Depot", PTCreatureDepotTest::Flags)

bool FPTCreatureDepotTest::RunTest(const FString& Parameters)
{
	using namespace PTCreatureDepotTest;
	TestTrue(TEXT("Store: everything in order"), PTCreatureDepot::Check(GoodRequest(true)) == EPTCreatureMoveResult::Ok);
	TestTrue(TEXT("Withdraw: everything in order"), PTCreatureDepot::Check(GoodRequest(false)) == EPTCreatureMoveResult::Ok);

	FPTCreatureMoveRequest Request = GoodRequest(true);
	Request.bHasRecord = false;
	TestTrue(TEXT("A creature that isn't where the request says: never asked by an honest client"), PTCreatureDepot::Check(Request) == EPTCreatureMoveResult::Invalid);
	Request = GoodRequest(true);
	Request.bAtDepot = false;
	TestTrue(TEXT("Store: only at a depot point"), PTCreatureDepot::Check(Request) == EPTCreatureMoveResult::NotAtDepot);
	Request = GoodRequest(false);
	Request.bAtDepot = false;
	TestTrue(TEXT("Withdraw: only at a depot point"), PTCreatureDepot::Check(Request) == EPTCreatureMoveResult::NotAtDepot);
	Request = GoodRequest(true);
	Request.bInCombat = true;
	TestTrue(TEXT("Not during a fight"), PTCreatureDepot::Check(Request) == EPTCreatureMoveResult::InCombat);
	Request = GoodRequest(true);
	Request.TeamCount = 1;
	TestTrue(TEXT("Store: the last creature of the team stays"), PTCreatureDepot::Check(Request) == EPTCreatureMoveResult::LastCreature);
	Request.TeamCount = 2;
	TestTrue(TEXT("Store: with two, one may go"), PTCreatureDepot::Check(Request) == EPTCreatureMoveResult::Ok);
	Request = GoodRequest(true);
	Request.DepotCount = 120;
	TestTrue(TEXT("Store: the depot is full"), PTCreatureDepot::Check(Request) == EPTCreatureMoveResult::DepotFull);
	Request = GoodRequest(false);
	Request.TeamCount = 6;
	TestTrue(TEXT("Withdraw: the team already has six"), PTCreatureDepot::Check(Request) == EPTCreatureMoveResult::TeamFull);
	Request.TeamCount = 5;
	TestTrue(TEXT("Withdraw: the sixth place"), PTCreatureDepot::Check(Request) == EPTCreatureMoveResult::Ok);
	Request = GoodRequest(false);
	Request.TeamCount = 1;
	TestTrue(TEXT("Withdraw: a team of one can always grow"), PTCreatureDepot::Check(Request) == EPTCreatureMoveResult::Ok);

	// The record moves whole between the two lists: the same instance, nothing recreated.
	FPTTestWorld TestWorld;
	AActor* Owner = TestWorld.World->SpawnActor<AActor>();
	UPTCreatureTeamComponent* Team = NewObject<UPTCreatureTeamComponent>(Owner);
	Team->RegisterComponent();
	UPTCreatureTeamComponent* Depot = NewObject<UPTCreatureTeamComponent>(Owner);
	Depot->SetIsDepot();
	Depot->RegisterComponent();
	const FPTCreatureInstance Lead = MakeRecord(4);
	const FPTCreatureInstance Second = MakeRecord(5);
	Team->AddCreature(Lead);
	Team->AddCreature(Second);
	TestTrue(TEXT("Into the depot first"), Depot->AddCreature(Second) == EPTTeamAddResult::Added);
	TestTrue(TEXT("...then out of the team"), Team->RemoveCreature(Second.InstanceId));
	const FPTCreatureInstance* Stored = Depot->FindRecord(Second.InstanceId);
	TestTrue(TEXT("The stored record is the same, field by field (shiny, moves, upgrades, ball)"), Stored && *Stored == Second);
	TestTrue(TEXT("The team has one less and the depot one more"), Team->Num() == 1 && Depot->Num() == 1 && !Team->FindRecord(Second.InstanceId));
	TestTrue(TEXT("The depot refuses a record it already has (no duplicate)"), Depot->AddCreature(Second) == EPTTeamAddResult::InvalidRecord);
	TestTrue(TEXT("Back to the team"), Team->AddCreature(*Stored) == EPTTeamAddResult::Added && Depot->RemoveCreature(Second.InstanceId));
	TestTrue(TEXT("...whole again"), Team->FindRecord(Second.InstanceId) && *Team->FindRecord(Second.InstanceId) == Second && Depot->Num() == 0);
	TestTrue(TEXT("The depot holds far more than a team"), Depot->GetCapacity() > Team->GetCapacity());
	return true;
}

#endif
