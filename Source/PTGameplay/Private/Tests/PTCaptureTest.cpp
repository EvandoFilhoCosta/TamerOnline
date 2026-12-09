// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCapture.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTSpeciesData.h"
#include "Items/PTItemCatalog.h"
#include "Misc/AutomationTest.h"
#include "PTTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTCaptureTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;

	/** Settings with known numbers, so the project's .ini can change without breaking the arithmetic checked here. */
	UPTCreatureSettings* MakeSettings()
	{
		UPTCreatureSettings* Settings = NewObject<UPTCreatureSettings>(GetTransientPackage());
		Settings->CaptureMinChance = 0.01f;
		Settings->CaptureMaxChance = 0.95f;
		Settings->CaptureTrainerBonus = 1.f;
		Settings->CaptureShinyMultiplier = 0.25f;
		Settings->CaptureLowHealthMultiplier = 1.f;
		Settings->CaptureStatusMultiplier = 1.f;
		Settings->BallThrowSeconds = 0.35f;
		Settings->CaptureAbsorbSeconds = 0.4f;
		Settings->CaptureShakeSeconds = 0.5f;
		return Settings;
	}

	FPTCaptureRequest GoodRequest()
	{
		FPTCaptureRequest Request;
		Request.Cooldown = 1.f;
		Request.bBodyExists = Request.bWildBody = Request.bOpenToPlayer = Request.bHasBall = Request.bHasRoom = true;
		Request.Distance = 500.f;
		Request.Range = 1200.f;
		return Request;
	}
}

/** M4 (Vol. 2 ch. 11.2): chance = species x ball x variant x trainer bonus (x health x status), clamped. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCaptureChanceTest, "PT.Gameplay.Capture.Chance", PTCaptureTest::Flags)

bool FPTCaptureChanceTest::RunTest(const FString& Parameters)
{
	UPTCreatureSettings* Settings = PTCaptureTest::MakeSettings();
	FPTCaptureOdds Odds;
	Odds.SpeciesRate = 0.4f;
	TestEqual(TEXT("A plain ball: the species' rate"), PTCapture::Chance(Odds, *Settings), 0.4f, 0.0001f);
	Odds.BallMultiplier = 1.5f;
	TestEqual(TEXT("A better ball multiplies it"), PTCapture::Chance(Odds, *Settings), 0.6f, 0.0001f);
	Odds.bShiny = true;
	TestEqual(TEXT("A shiny is harder"), PTCapture::Chance(Odds, *Settings), 0.15f, 0.0001f);
	Odds.bShiny = false;
	Settings->CaptureTrainerBonus = 1.2f;
	TestEqual(TEXT("The trainer's bonus multiplies it"), PTCapture::Chance(Odds, *Settings), 0.72f, 0.0001f);
	Settings->CaptureTrainerBonus = 1.f;

	Odds.BallMultiplier = 5.f;
	TestEqual(TEXT("Never above the maximum"), PTCapture::Chance(Odds, *Settings), 0.95f, 0.0001f);
	Odds.SpeciesRate = 0.f;
	TestEqual(TEXT("Never below the minimum"), PTCapture::Chance(Odds, *Settings), 0.01f, 0.0001f);

	// The health and status modifiers are neutral by default and are data when they are wanted.
	Odds.SpeciesRate = 0.2f;
	Odds.BallMultiplier = 1.f;
	Odds.bHasStatus = true;
	Odds.HealthFraction = 0.f;
	TestEqual(TEXT("Neutral modifiers change nothing"), PTCapture::Chance(Odds, *Settings), 0.2f, 0.0001f);
	Settings->CaptureStatusMultiplier = 1.5f;
	TestEqual(TEXT("A status multiplies it"), PTCapture::Chance(Odds, *Settings), 0.3f, 0.0001f);
	Settings->CaptureLowHealthMultiplier = 2.f;
	TestEqual(TEXT("...and so does no health left"), PTCapture::Chance(Odds, *Settings), 0.6f, 0.0001f);
	Odds.HealthFraction = 1.f;
	TestEqual(TEXT("Full health: no health bonus"), PTCapture::Chance(Odds, *Settings), 0.3f, 0.0001f);
	Odds.HealthFraction = 0.5f;
	TestEqual(TEXT("Half health: half the bonus"), PTCapture::Chance(Odds, *Settings), 0.45f, 0.0001f);

	TestEqual(TEXT("The sequence: flight, absorb, three shakes"), PTCapture::SequenceSeconds(3, *Settings), 0.35f + 0.4f + 1.5f, 0.0001f);
	return true;
}

/** M4 (Vol. 2 ch. 10.1 and 11.1): what the server checks before a ball is thrown, and who a body is open to. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCaptureCheckTest, "PT.Gameplay.Capture.Check", PTCaptureTest::Flags)

bool FPTCaptureCheckTest::RunTest(const FString& Parameters)
{
	using namespace PTCaptureTest;
	TestTrue(TEXT("Everything in order: thrown"), PTCapture::Check(GoodRequest()) == EPTCaptureResult::Ok);
	// The owner, 18/10: not from the top of a cliff, not through a wall.
	{
		FPTCaptureRequest Level = GoodRequest();
		Level.MaxHeightDelta = 200.f;
		Level.HeightDelta = -150.f;
		TestTrue(TEXT("A little lower: the same level, thrown"), PTCapture::Check(Level) == EPTCaptureResult::Ok);
		Level.HeightDelta = -600.f;
		TestTrue(TEXT("Down below a cliff: another level"), PTCapture::Check(Level) == EPTCaptureResult::OtherLevel);
		Level.HeightDelta = 600.f;
		TestTrue(TEXT("Up on a ledge: another level"), PTCapture::Check(Level) == EPTCaptureResult::OtherLevel);
		FPTCaptureRequest Blocked = GoodRequest();
		Blocked.bInSight = false;
		TestTrue(TEXT("Something in the way"), PTCapture::Check(Blocked) == EPTCaptureResult::NotInSight);
	}

	FPTCaptureRequest Request = GoodRequest();
	Request.SecondsSinceLastThrow = 0.4;
	TestTrue(TEXT("Too soon after the last throw"), PTCapture::Check(Request) == EPTCaptureResult::OnCooldown);
	Request = GoodRequest();
	Request.bBodyExists = false;
	TestTrue(TEXT("The body is gone: an honest no"), PTCapture::Check(Request) == EPTCaptureResult::NoBody);
	Request = GoodRequest();
	Request.bWildBody = false;
	TestTrue(TEXT("A standing creature or a partner: never asked by an honest client"), PTCapture::Check(Request) == EPTCaptureResult::Invalid);
	Request = GoodRequest();
	Request.bHasBall = false;
	TestTrue(TEXT("No such ball with the player: Invalid"), PTCapture::Check(Request) == EPTCaptureResult::Invalid);
	Request = GoodRequest();
	Request.bBeingCaptured = true;
	TestTrue(TEXT("One capture per body at a time"), PTCapture::Check(Request) == EPTCaptureResult::Busy);
	Request = GoodRequest();
	Request.bOpenToPlayer = false;
	TestTrue(TEXT("Somebody else's body, inside the owner's time"), PTCapture::Check(Request) == EPTCaptureResult::NotYours);
	Request = GoodRequest();
	Request.Distance = 1300.f;
	TestTrue(TEXT("Out of the ball's reach"), PTCapture::Check(Request) == EPTCaptureResult::TooFar);
	Request = GoodRequest();
	Request.bHasRoom = false;
	TestTrue(TEXT("Team and depot full: nothing is thrown"), PTCapture::Check(Request) == EPTCaptureResult::NoRoom);

	TestTrue(TEXT("The owner uses its body at once"), PTCapture::IsBodyOpenTo(true, true, 10.0, 35.0));
	TestFalse(TEXT("Others wait for the owner's time"), PTCapture::IsBodyOpenTo(true, false, 10.0, 35.0));
	TestTrue(TEXT("...then the body is free"), PTCapture::IsBodyOpenTo(true, false, 35.0, 35.0));
	TestTrue(TEXT("A body nobody owns is open to all"), PTCapture::IsBodyOpenTo(false, false, 0.0, 35.0));
	return true;
}

/** M4 (Vol. 2 ch. 11.1 and 11.3): the caught creature's record, its rolled potential, and the seventh one's place. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCaptureRecordTest, "PT.Gameplay.Capture.Record", PTCaptureTest::Flags)

bool FPTCaptureRecordTest::RunTest(const FString& Parameters)
{
	const TArray<float> Weights = { 60.f, 28.f, 10.f, 2.f };
	TestTrue(TEXT("A low draw: Regular"), PTCapture::PickPotential(Weights, 0.f) == EPTPotentialTier::Regular);
	TestTrue(TEXT("Just under 60 %: still Regular"), PTCapture::PickPotential(Weights, 0.59f) == EPTPotentialTier::Regular);
	TestTrue(TEXT("Past 60 %: Good"), PTCapture::PickPotential(Weights, 0.61f) == EPTPotentialTier::Good);
	TestTrue(TEXT("Past 88 %: Great"), PTCapture::PickPotential(Weights, 0.9f) == EPTPotentialTier::Great);
	TestTrue(TEXT("The top 2 %: Perfect"), PTCapture::PickPotential(Weights, 0.99f) == EPTPotentialTier::Perfect);
	TestTrue(TEXT("No weights: Regular"), PTCapture::PickPotential(TArray<float>(), 0.5f) == EPTPotentialTier::Regular);

	UPTSpeciesData* Species = NewObject<UPTSpeciesData>(GetTransientPackage());
	Species->SpeciesId = 4;
	Species->BaseStats.MaxHealth = 90.f;
	Species->BaseStats.MaxMana = 40.f;
	const TArray<EPTPotentialTier> Potential = { EPTPotentialTier::Perfect, EPTPotentialTier::Good, EPTPotentialTier::Regular,
		EPTPotentialTier::Great, EPTPotentialTier::Regular, EPTPotentialTier::Good };
	const FDateTime Now(2026, 10, 6, 12, 0, 0);
	const FPTCreatureInstance Record = PTCapture::MakeRecord(*Species, Potential, /*BallItemId*/ 11, /*bShiny*/ true, Now);
	const FPTCreatureInstance Other = PTCapture::MakeRecord(*Species, Potential, 11, false, Now);
	TestTrue(TEXT("A caught creature is a valid record"), Record.IsValid());
	TestTrue(TEXT("Every capture gets its own InstanceId"), Record.InstanceId != Other.InstanceId);
	TestEqual(TEXT("Its species"), static_cast<int32>(Record.SpeciesId), 4);
	TestTrue(TEXT("Origin: capture"), Record.Origin == EPTCreatureOrigin::Capture);
	TestEqual(TEXT("The ball it was caught with"), Record.BallType, 11);
	TestTrue(TEXT("When"), Record.CaughtAt == Now);
	TestTrue(TEXT("A shiny stays shiny"), Record.bShiny && !Other.bShiny);
	TestTrue(TEXT("Free to trade"), Record.Binding == EPTBinding::Free);
	TestTrue(TEXT("The rolled potential is on the record"), Record.GetPotential(EPTPotentialStat::Health) == EPTPotentialTier::Perfect
		&& Record.GetPotential(EPTPotentialStat::SpAttack) == EPTPotentialTier::Great && Record.GetPotential(EPTPotentialStat::Defense) == EPTPotentialTier::Regular);
	const float PerfectHealth = 90.f * GetDefault<UPTCreatureSettings>()->GetPotentialMultiplier(EPTPotentialTier::Perfect);
	TestEqual(TEXT("It arrives with its bars full, at its own maximum"), Record.CurrentHP, PerfectHealth, 0.01f);

	// The seventh creature: the team refuses it, the creature depot (the same list, another size) takes it.
	FPTTestWorld TestWorld;
	AActor* Owner = TestWorld.World->SpawnActor<AActor>();
	UPTCreatureTeamComponent* Team = NewObject<UPTCreatureTeamComponent>(Owner);
	Team->RegisterComponent();
	UPTCreatureTeamComponent* Depot = NewObject<UPTCreatureTeamComponent>(Owner);
	Depot->SetIsDepot();
	Depot->RegisterComponent();
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	TestEqual(TEXT("The team's size"), Team->GetCapacity(), Settings->MaxTeamSize);
	TestEqual(TEXT("The depot's size"), Depot->GetCapacity(), Settings->CreatureDepotSize);
	for (int32 Index = 0; Index < Settings->MaxTeamSize; ++Index)
	{
		Team->AddCreature(PTCapture::MakeRecord(*Species, Potential, 10, false, Now));
	}
	const FPTCreatureInstance Seventh = PTCapture::MakeRecord(*Species, Potential, 10, false, Now);
	// The kind of ball a throw uses, and IA_CycleBall.
	TestEqual(TEXT("No ball: none"), PTCapture::PickBallKind({}, 11), 0);
	TestEqual(TEXT("Nothing chosen: the first kind owned"), PTCapture::PickBallKind({ 10, 11, 12 }, 0), 10);
	TestEqual(TEXT("The chosen kind while one is left"), PTCapture::PickBallKind({ 10, 11, 12 }, 12), 12);
	TestEqual(TEXT("The chosen kind ran out: back to the first owned"), PTCapture::PickBallKind({ 10, 11 }, 12), 10);
	TestEqual(TEXT("Cycle: the next kind"), PTCapture::NextBallKind({ 10, 11, 12 }, 10), 11);
	TestEqual(TEXT("Cycle: wraps"), PTCapture::NextBallKind({ 10, 11, 12 }, 12), 10);
	TestEqual(TEXT("Cycle with one kind: the same"), PTCapture::NextBallKind({ 11 }, 11), 11);
	TestEqual(TEXT("Cycle with none"), PTCapture::NextBallKind({}, 11), 0);
	TestTrue(TEXT("The team is full for the seventh"), Team->AddCreature(Seventh) == EPTTeamAddResult::TeamFull);
	TestTrue(TEXT("...the depot takes it"), Depot->AddCreature(Seventh) == EPTTeamAddResult::Added && Depot->FindRecord(Seventh.InstanceId) != nullptr);
	return true;
}

/** M4: the capture data exists: the balls' multipliers (items.csv) and every species' catch rate (species.csv). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCaptureDataTest, "PT.Gameplay.Capture.Data", PTCaptureTest::Flags)

bool FPTCaptureDataTest::RunTest(const FString& Parameters)
{
	const UPTItemCatalog* Catalog = GetDefault<UPTItemSettings>()->Catalog.LoadSynchronous();
	if (!TestNotNull(TEXT("The item catalog"), Catalog))
	{
		return false;
	}
	const TPair<int32, float> Balls[] = { TPair<int32, float>(10, 1.f), TPair<int32, float>(11, 1.5f), TPair<int32, float>(12, 2.f) };
	for (const TPair<int32, float>& Ball : Balls)
	{
		const FPTItemDefinition* Def = Catalog->Find(Ball.Key);
		if (TestNotNull(*FString::Printf(TEXT("Ball item %d"), Ball.Key), Def))
		{
			TestTrue(*FString::Printf(TEXT("Item %d is a ball"), Ball.Key), Def->IsBall());
			TestEqual(*FString::Printf(TEXT("Item %d: the book's multiplier"), Ball.Key), Def->BallMultiplier, Ball.Value, 0.0001f);
		}
	}
	for (const FPTItemDefinition& Def : Catalog->Items)
	{
		TestTrue(*FString::Printf(TEXT("Item %d: only balls have a ball multiplier"), Def.ItemId), Def.IsBall() == (Def.Category == EPTItemCategory::Ball));
	}

	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	Registry.ScanPathsSynchronous({ TEXT("/Game/TamerOnline/Data/Creatures") }, /*bForceRescan*/ false);
	TArray<FAssetData> Assets;
	Registry.GetAssetsByClass(UPTSpeciesData::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses*/ true);
	TestTrue(TEXT("There are species"), Assets.Num() > 0);
	for (const FAssetData& Asset : Assets)
	{
		if (const UPTSpeciesData* Species = Cast<UPTSpeciesData>(Asset.GetAsset()))
		{
			TestTrue(*FString::Printf(TEXT("Species %d has a catch rate in (0, 1]"), Species->SpeciesId), Species->CatchRate > 0.f && Species->CatchRate <= 1.f);
		}
	}
	return true;
}

#endif
