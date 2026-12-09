// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTDexComponent.h"
#include "Characters/PTCreatureCharacter.h"
#include "Creatures/PTCapture.h"
#include "Creatures/PTCreatureSettings.h"
#include "Misc/AutomationTest.h"
#include "Net/UnrealNetwork.h"
#include "PTTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTDexTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;

	/** The replication condition of a property of Class, or -1 if it doesn't replicate. */
	int32 ConditionOf(UClass* Class, const UObject* Defaults, const TCHAR* PropertyName)
	{
		Class->SetUpRuntimeReplicationData(); // RepIndex is assigned here (the engine does it before replicating)
		TArray<FLifetimeProperty> Lifetime;
		Defaults->GetLifetimeReplicatedProps(Lifetime);
		const FProperty* Property = Class->FindPropertyByName(PropertyName);
		const FLifetimeProperty* Found = Property ? Lifetime.FindByPredicate([Property](const FLifetimeProperty& Entry) { return Entry.RepIndex == Property->RepIndex; }) : nullptr;
		return Found ? static_cast<int32>(Found->Condition) : -1;
	}
}

/** M4 (Vol. 2 ch. 11.3): the creature index: seen, caught, shiny; private to its owner; nothing ever goes back. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTDexComponentTest, "PT.Gameplay.Dex.Index", PTDexTest::Flags)

bool FPTDexComponentTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("The index replicates to its owner only"), PTDexTest::ConditionOf(UPTDexComponent::StaticClass(), GetDefault<UPTDexComponent>(), TEXT("Dex")),
		static_cast<int32>(COND_OwnerOnly));

	FPTTestWorld TestWorld;
	AActor* Owner = TestWorld.World->SpawnActor<AActor>();
	UPTDexComponent* Dex = NewObject<UPTDexComponent>(Owner);
	Dex->RegisterComponent();
	int32 Changes = 0;
	Dex->OnDexChanged.AddLambda([&Changes]() { ++Changes; });

	TestTrue(TEXT("An empty index"), Dex->NumSeen() == 0 && Dex->NumCaught() == 0 && !Dex->IsSeen(4));
	TestTrue(TEXT("The first fight with a species: seen"), Dex->MarkSeen(6));
	TestTrue(TEXT("...and only seen"), Dex->IsSeen(6) && !Dex->IsCaught(6));
	TestFalse(TEXT("Seeing it again is nothing new"), Dex->MarkSeen(6));
	TestTrue(TEXT("Owning one: caught"), Dex->MarkCaught(4));
	TestTrue(TEXT("...which is seen too"), Dex->IsSeen(4) && Dex->IsCaught(4) && !Dex->IsCaughtShiny(4));
	TestFalse(TEXT("Owning another one is nothing new"), Dex->MarkCaught(4));
	TestTrue(TEXT("The first shiny of the species is new"), Dex->MarkCaught(4, /*bShiny*/ true));
	TestTrue(TEXT("...and registered"), Dex->IsCaughtShiny(4));
	TestFalse(TEXT("A later plain one doesn't undo the shiny"), Dex->MarkCaught(4));
	TestTrue(TEXT("...the shiny stays"), Dex->IsCaughtShiny(4));
	TestTrue(TEXT("A species seen before and then caught keeps one entry"), Dex->MarkCaught(6) && Dex->NumSeen() == 2);
	TestFalse(TEXT("Seeing a caught species changes nothing"), Dex->MarkSeen(4));
	TestTrue(TEXT("Caught never goes back"), Dex->IsCaught(4) && Dex->IsCaught(6));
	TestFalse(TEXT("Species 0 is nothing"), Dex->MarkSeen(0) || Dex->MarkCaught(0));
	Dex->MarkSeen(5);
	TestTrue(TEXT("The counts"), Dex->NumSeen() == 3 && Dex->NumCaught() == 2);
	const TArray<FPTDexEntry> Entries = Dex->GetEntries();
	TestTrue(TEXT("The entries come by species number"), Entries.Num() == 3 && Entries[0].SpeciesId == 4 && Entries[1].SpeciesId == 5 && Entries[2].SpeciesId == 6);
	TestEqual(TEXT("The owner is told of each change, and only of changes"), Changes, 5);
	return true;
}

/** M4 (Vol. 2 ch. 9): shiny is decided when the creature spawns, told once to every client, and makes capture harder. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTShinyTest, "PT.Gameplay.Creature.Shiny", PTDexTest::Flags)

bool FPTShinyTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Shiny replicates once, with the body"), PTDexTest::ConditionOf(APTCreatureCharacter::StaticClass(), GetDefault<APTCreatureCharacter>(), TEXT("bShiny")),
		static_cast<int32>(COND_InitialOnly));

	FPTTestWorld TestWorld;
	APTCreatureCharacter* Plain = TestWorld.World->SpawnActorDeferred<APTCreatureCharacter>(APTCreatureCharacter::StaticClass(), FTransform::Identity);
	APTCreatureCharacter* Shiny = TestWorld.World->SpawnActorDeferred<APTCreatureCharacter>(APTCreatureCharacter::StaticClass(), FTransform::Identity);
	if (TestNotNull(TEXT("A wild creature"), Plain) && TestNotNull(TEXT("Another one"), Shiny))
	{
		Plain->SetWildSpecies(4);
		Shiny->SetWildSpecies(4, EPTCreatureVariant::Normal, /*bShiny*/ true);
		TestFalse(TEXT("A wild creature is not shiny unless the spawn roll says so"), Plain->IsShiny());
		TestTrue(TEXT("The spawn's roll is the creature's"), Shiny->IsShiny());
		Plain->Destroy();
		Shiny->Destroy();
	}

	// The capture chance: the shiny multiplier of the settings (the book: about 0.2 to 0.3).
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	FPTCaptureOdds Odds;
	Odds.SpeciesRate = 0.4f;
	const float PlainChance = PTCapture::Chance(Odds, *Settings);
	Odds.bShiny = true;
	const float ShinyChance = PTCapture::Chance(Odds, *Settings);
	TestTrue(TEXT("A shiny is harder to catch"), ShinyChance < PlainChance);
	TestTrue(TEXT("The project's shiny multiplier makes a shiny rare to catch (ADR-032: about 8 % at a catch rate of 0.6)"),
		Settings->CaptureShinyMultiplier >= 0.1f && Settings->CaptureShinyMultiplier <= 0.15f);
	return true;
}

#endif
