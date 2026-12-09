// Copyright TamerOnline. All Rights Reserved.

#include "World/PTCapabilities.h"
#include "World/PTFieldObstacle.h"
#include "PTGameplay.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Creatures/PTCapture.h"
#include "Creatures/PTCreatureInstance.h"
#include "Creatures/PTSpeciesData.h"
#include "Misc/AutomationTest.h"
#include "PTGameplayTags.h"
#include "PTTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTCapabilitiesTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;

	UPTSpeciesData* MakeSpecies(int32 SpeciesId, int32 MinTrainerLevel, std::initializer_list<FGameplayTag> Capabilities)
	{
		UPTSpeciesData* Species = NewObject<UPTSpeciesData>(GetTransientPackage());
		Species->SpeciesId = SpeciesId;
		Species->MinTrainerLevel = MinTrainerLevel;
		Species->CatchRate = 0.3f;
		for (const FGameplayTag& Capability : Capabilities)
		{
			Species->Capabilities.AddTag(Capability);
		}
		return Species;
	}

	FPTCreatureInstance MakeRecord(int32 SpeciesId)
	{
		FPTCreatureInstance Record;
		Record.InstanceId = FGuid::NewGuid();
		Record.SpeciesId = static_cast<uint16>(SpeciesId);
		return Record;
	}
}

/** Foundation F12: which creature of a team has a field capability, and what a zone's rules say about using it. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCapabilitiesRulesTest, "PT.Gameplay.World.Capabilities", PTCapabilitiesTest::Flags)

bool FPTCapabilitiesRulesTest::RunTest(const FString& Parameters)
{
	using namespace PTCapabilitiesTest;
	const FGameplayTag Cut = PTTags::Capability_Cut;
	const FGameplayTag Surf = PTTags::Capability_Surf;
	const FGameplayTag Fly = PTTags::Capability_Fly;
	const FGameplayTag Ride = PTTags::Capability_Ride;
	TestEqual(TEXT("The nine capabilities of the book"), PTCapabilities::GetAll().Num(), 9);

	const UPTSpeciesData* Small = MakeSpecies(4, 1, { Cut });
	const UPTSpeciesData* Big = MakeSpecies(6, 30, { Cut, Fly, Ride });
	TestTrue(TEXT("A species has what its data says"), PTCapabilities::SpeciesHas(*Big, Fly) && !PTCapabilities::SpeciesHas(*Small, Fly));
	TestFalse(TEXT("An empty tag is no capability"), PTCapabilities::SpeciesHas(*Big, FGameplayTag()));

	const TArray<FPTCreatureInstance> Team = { MakeRecord(4), MakeRecord(6) };
	const auto Find = [Small, Big](int32 SpeciesId) -> const UPTSpeciesData* { return SpeciesId == 4 ? Small : SpeciesId == 6 ? Big : nullptr; };
	const FPTCreatureInstance* Cutter = PTCapabilities::FindCreatureWith(Team, Cut, 50, Find);
	TestTrue(TEXT("The first creature of the team that has it"), Cutter && Cutter->InstanceId == Team[0].InstanceId);
	const FPTCreatureInstance* Flyer = PTCapabilities::FindCreatureWith(Team, Fly, 50, Find);
	TestTrue(TEXT("Any creature of the team counts, not only the lead"), Flyer && Flyer->InstanceId == Team[1].InstanceId);
	TestNull(TEXT("Nobody in the team has it"), PTCapabilities::FindCreatureWith(Team, Surf, 50, Find));
	TestNull(TEXT("A creature the trainer's level can't use lends nothing"), PTCapabilities::FindCreatureWith(Team, Fly, 10, Find));
	TestNull(TEXT("A species that isn't loaded is skipped"), PTCapabilities::FindCreatureWith({ MakeRecord(99) }, Cut, 50, Find));

	// The zone's rules.
	FPTZoneRules Open;
	TestTrue(TEXT("No rule: allowed with a creature that has it"), PTCapabilities::Check(Fly, true, Open, false) == EPTCapabilityCheck::Allowed);
	TestTrue(TEXT("No creature has it"), PTCapabilities::Check(Fly, false, Open, false) == EPTCapabilityCheck::NoCreature);
	TestTrue(TEXT("Not a capability"), PTCapabilities::Check(PTTags::Type_Fire, true, Open, false) == EPTCapabilityCheck::UnknownCapability);
	FPTZoneRules Cave;
	Cave.Forbidden.AddTag(Fly);
	Cave.RequiresVip.AddTag(Ride);
	TestTrue(TEXT("A cave forbids flying, whoever asks"), PTCapabilities::Check(Fly, true, Cave, true) == EPTCapabilityCheck::ForbiddenHere);
	TestTrue(TEXT("...and says so even to a team that couldn't fly"), PTCapabilities::Check(Fly, false, Cave, false) == EPTCapabilityCheck::ForbiddenHere);
	TestTrue(TEXT("What it doesn't forbid is allowed"), PTCapabilities::Check(Cut, true, Cave, false) == EPTCapabilityCheck::Allowed);
	TestTrue(TEXT("A capability that asks VIP here"), PTCapabilities::Check(Ride, true, Cave, false) == EPTCapabilityCheck::NeedsVip);
	TestTrue(TEXT("...is allowed with VIP"), PTCapabilities::Check(Ride, true, Cave, true) == EPTCapabilityCheck::Allowed);

	FPTZoneRules Island;
	Island.RequiredToEnter.AddTag(Surf);
	Island.RequiredToEnter.AddTag(Cut);
	FGameplayTagContainer TeamCaps;
	TeamCaps.AddTag(Cut);
	const FGameplayTagContainer Missing = PTCapabilities::MissingToEnter(Island, TeamCaps);
	TestTrue(TEXT("What a team lacks to enter"), Missing.Num() == 1 && Missing.HasTagExact(Surf));
	TeamCaps.AddTag(Surf);
	TestTrue(TEXT("Nothing missing: it may enter"), PTCapabilities::MissingToEnter(Island, TeamCaps).IsEmpty());

	// A species the data says can't be caught: nothing is thrown.
	UPTSpeciesData* Boss = MakeSpecies(150, 1, {});
	TestTrue(TEXT("A species with a catch rate can be caught"), Boss->CanBeCaught());
	Boss->bBossOnly = true;
	TestFalse(TEXT("Boss only: never"), Boss->CanBeCaught());
	Boss->bBossOnly = false;
	Boss->bCapturable = false;
	TestFalse(TEXT("Not capturable: never"), Boss->CanBeCaught());
	Boss->bCapturable = true;
	Boss->CatchRate = 0.f;
	TestFalse(TEXT("No catch rate: never"), Boss->CanBeCaught());
	FPTCaptureRequest Throw;
	Throw.bBodyExists = Throw.bWildBody = Throw.bOpenToPlayer = Throw.bHasBall = Throw.bHasRoom = true;
	Throw.Range = 1000.f;
	Throw.bCapturable = false;
	TestTrue(TEXT("A ball is not thrown at a species that can't be caught"), PTCapture::Check(Throw) == EPTCaptureResult::NotCapturable);
	return true;
}

/** Foundation F12: zones are boxes in the map; the rules at a point are the rules of every zone that contains it. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTZoneRulesTest, "PT.Gameplay.World.ZoneRules", PTCapabilitiesTest::Flags)

bool FPTZoneRulesTest::RunTest(const FString& Parameters)
{
	FPTTestWorld TestWorld;
	UPTZoneSubsystem* Zones = UPTZoneSubsystem::Get(TestWorld.World);
	if (!TestNotNull(TEXT("The zone subsystem"), Zones))
	{
		return false;
	}
	const auto MakeZone = [&TestWorld](const FVector& Center, const FVector& Extent, const FGameplayTag& Forbidden, const FGameplayTag& Vip)
	{
		APTZoneRulesVolume* Zone = TestWorld.World->SpawnActor<APTZoneRulesVolume>(Center, FRotator::ZeroRotator);
		FPTZoneRules Rules;
		if (Forbidden.IsValid())
		{
			Rules.Forbidden.AddTag(Forbidden);
		}
		if (Vip.IsValid())
		{
			Rules.RequiresVip.AddTag(Vip);
		}
		Zone->SetRules(Rules);
		Zone->SetBoxExtent(Extent);
		return Zone;
	};
	TestTrue(TEXT("No zone: no rule"), Zones->GetRulesAt(FVector::ZeroVector).Forbidden.IsEmpty());
	APTZoneRulesVolume* Cave = MakeZone(FVector(1000.f, 0.f, 0.f), FVector(500.f, 500.f, 300.f), PTTags::Capability_Fly, FGameplayTag());
	APTZoneRulesVolume* Event = MakeZone(FVector(1400.f, 0.f, 0.f), FVector(300.f, 300.f, 300.f), PTTags::Capability_Surf, PTTags::Capability_Ride);
	TestEqual(TEXT("Zones register themselves"), Zones->NumZones(), 2);

	TestTrue(TEXT("Inside the box"), Cave->Contains(FVector(1400.f, 400.f, 100.f)));
	TestFalse(TEXT("Outside the box"), Cave->Contains(FVector(1600.f, 0.f, 0.f)));
	TestFalse(TEXT("Above the box"), Cave->Contains(FVector(1000.f, 0.f, 400.f)));

	const FPTZoneRules InCave = Zones->GetRulesAt(FVector(700.f, 0.f, 0.f));
	TestTrue(TEXT("In one zone: its rules"), InCave.Forbidden.HasTagExact(PTTags::Capability_Fly) && !InCave.Forbidden.HasTagExact(PTTags::Capability_Surf));
	const FPTZoneRules InBoth = Zones->GetRulesAt(FVector(1300.f, 0.f, 0.f));
	TestTrue(TEXT("Where two zones overlap their rules add up"), InBoth.Forbidden.HasTagExact(PTTags::Capability_Fly) && InBoth.Forbidden.HasTagExact(PTTags::Capability_Surf)
		&& InBoth.RequiresVip.HasTagExact(PTTags::Capability_Ride));
	TestTrue(TEXT("Outside every zone: no rule"), Zones->GetRulesAt(FVector(-500.f, 0.f, 0.f)).Forbidden.IsEmpty());
	TestTrue(TEXT("The question a movement mode will ask: flying in the cave"), PTCapabilities::Check(PTTags::Capability_Fly, true, InCave, false) == EPTCapabilityCheck::ForbiddenHere);

	Event->Destroy();
	TestEqual(TEXT("A zone that is removed takes its rules with it"), Zones->NumZones(), 1);
	TestFalse(TEXT("...at once"), Zones->GetRulesAt(FVector(1300.f, 0.f, 0.f)).Forbidden.HasTagExact(PTTags::Capability_Surf));

	// The species data: every capability is one the project knows, and only a mount has a mount's speed.
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	Registry.ScanPathsSynchronous({ TEXT("/Game/TamerOnline/Data/Creatures") }, /*bForceRescan*/ false);
	TArray<FAssetData> Assets;
	Registry.GetAssetsByClass(UPTSpeciesData::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses*/ true);
	int32 WithCapabilities = 0;
	for (const FAssetData& Asset : Assets)
	{
		const UPTSpeciesData* Species = Cast<UPTSpeciesData>(Asset.GetAsset());
		if (!Species)
		{
			continue;
		}
		WithCapabilities += Species->Capabilities.IsEmpty() ? 0 : 1;
		TestTrue(*FString::Printf(TEXT("Species %d: every capability is a known one"), Species->SpeciesId), PTCapabilities::GetAll().HasAllExact(Species->Capabilities));
		TestTrue(*FString::Printf(TEXT("Species %d: a ride speed only with Capability.Ride"), Species->SpeciesId),
			(Species->RideSpeed > 0.f) == Species->Capabilities.HasTagExact(PTTags::Capability_Ride));
	}
	TestTrue(TEXT("The species data has capabilities"), WithCapabilities > 0);
	// The words PTCheckCapability writes in the log (docs/testes-pendentes.md, F12).
	TestEqual(TEXT("The answer's words: allowed"), FString(PTCapabilities::LexToString(EPTCapabilityCheck::Allowed)), FString(TEXT("allowed")));
	TestEqual(TEXT("The answer's words: nobody has it"), FString(PTCapabilities::LexToString(EPTCapabilityCheck::NoCreature)), FString(TEXT("no creature of the team has it")));
	TestEqual(TEXT("The answer's words: forbidden here"), FString(PTCapabilities::LexToString(EPTCapabilityCheck::ForbiddenHere)), FString(TEXT("forbidden in this zone")));
	return true;
}

/** Night item 30: a field obstacle clears only on Allowed, and its "you need" line exists for each kind. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTFieldObstacleTest, "PT.Gameplay.World.FieldObstacle", PTCapabilitiesTest::Flags)

bool FPTFieldObstacleTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Allowed clears it"), PTFieldObstacle::Clears(EPTCapabilityCheck::Allowed));
	TestTrue(TEXT("No creature, a zone that forbids it or one that asks VIP do not"), !PTFieldObstacle::Clears(EPTCapabilityCheck::NoCreature)
		&& !PTFieldObstacle::Clears(EPTCapabilityCheck::ForbiddenHere) && !PTFieldObstacle::Clears(EPTCapabilityCheck::NeedsVip) && !PTFieldObstacle::Clears(EPTCapabilityCheck::UnknownCapability));
	TestEqual(TEXT("The line of a tree to cut"), PTFieldObstacle::NeedsKey(PTTags::Capability_Cut), FString(TEXT("Obstacle.Needs.Cut")));
	const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(PTGameplayStringTables::World);
	for (const FGameplayTag Kind : { FGameplayTag(PTTags::Capability_Cut), FGameplayTag(PTTags::Capability_RockSmash) })
	{
		TestTrue(*FString::Printf(TEXT("%s has its line"), *Kind.ToString()), Table.IsValid() && Table->FindEntry(FTextKey(PTFieldObstacle::NeedsKey(Kind))).IsValid());
	}
	return true;
}

#endif
