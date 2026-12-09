// Copyright TamerOnline. All Rights Reserved.

#include "Abilities/PTGE_CreatureLayers.h"
#include "Abilities/PTGameplayEffect.h"
#include "Abilities/PTGE_Layer_PartnerTrainerLevel.h"
#include "Progression/PTProgressionSettings.h"
#include "Creatures/PTCreatureInstance.h"
#include "Creatures/PTPartner.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTCreatureStats.h"
#include "Creatures/PTCreatureAnimInstance.h"
#include "Creatures/PTCreatureVariants.h"
#include "World/PTAncient.h"
#include "World/PTSignificance.h"
#include "World/PTFootprints.h"
#include "World/PTViewOcclusion.h"
#include "World/PTSurf.h"
#include "World/PTRideLook.h"
#include "World/PTMount.h"
#include "World/PTCitizenship.h"
#include "World/PTSpatialGrid.h"
#include "Economy/PTMarket.h"
#include "World/PTFishing.h"
#include "World/PTHeadbutt.h"
#include "Spawning/PTEncounter.h"
#include "Spawning/PTSpawnTable.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureVisualComponent.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTLocalCreatureVisuals.h"
#include "Creatures/PTSpeciesData.h"
#include "PTGameplayTags.h"
#include "Tests/PTTestWorld.h"
#include "Characters/PTCreatureCharacter.h"
#include "Misc/AutomationTest.h"
#include "Net/UnrealNetwork.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureNicknameTest, "PT.Gameplay.Creature.NicknameOverHead",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTCreatureNicknameTest::RunTest(const FString& Parameters)
{
	const FText Species = FText::FromString(TEXT("Creature004"));
	TestEqual(TEXT("A nickname shows instead of the species"), APTCreatureCharacter::PickDisplayName(TEXT("Flame"), Species).ToString(), FString(TEXT("Flame")));
	TestEqual(TEXT("No nickname: the species"), APTCreatureCharacter::PickDisplayName(FString(), Species).ToString(), FString(TEXT("Creature004")));
	TestEqual(TEXT("Only spaces is no nickname"), APTCreatureCharacter::PickDisplayName(TEXT("  "), Species).ToString(), FString(TEXT("Creature004")));
	TestTrue(TEXT("What a player typed is never translated"), APTCreatureCharacter::PickDisplayName(TEXT("Flame"), Species).IsCultureInvariant());
	return true;
}

namespace PTCreatureTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext
		| EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;

	/** A record with every field set to something other than its default. */
	FPTCreatureInstance MakeFullRecord()
	{
		FPTCreatureInstance Record;
		Record.InstanceId = FGuid::NewGuid();
		Record.SpeciesId = 6;
		Record.FormId = 1;
		Record.SkinId = 3;
		Record.Nickname = TEXT("Blaze");
		Record.CurrentHP = 42.5f;
		Record.CurrentMP = 7.f;
		Record.bShiny = true;
		Record.Potential[static_cast<int32>(EPTPotentialStat::Attack)] = EPTPotentialTier::Perfect;
		Record.Enhancement[static_cast<int32>(EPTEnhancementStat::Evasion)] = 3;
		Record.EquippedMoves[0] = 1;
		Record.EquippedMoves[5] = 2;
		Record.TaughtMoves = { 9 };
		Record.MoveProgress = { FPTMoveProgress{ 1, 2 } };
		Record.HeldItemId = 11;
		Record.MegaStoneId = 12;
		Record.Origin = EPTCreatureOrigin::Egg;
		Record.OriginalTrainerId = FGuid::NewGuid();
		Record.CaughtAt = FDateTime(2026, 10, 1, 12, 0, 0);
		Record.BallType = 4;
		Record.Binding = EPTBinding::Account;
		return Record;
	}

	/** A transient species with simple numbers (no asset needed). */
	UPTSpeciesData* MakeSpecies(float Attack, float MaxHealth)
	{
		UPTSpeciesData* Species = NewObject<UPTSpeciesData>(GetTransientPackage());
		Species->SpeciesId = 4;
		Species->Types.AddTag(PTTags::Type_Fire);
		Species->BaseStats.MaxHealth = MaxHealth;
		Species->BaseStats.MaxMana = 40.f;
		Species->BaseStats.Attack = Attack;
		Species->BaseStats.MoveSpeed = 450.f;
		return Species;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureRecordRoundTripTest, "PT.Gameplay.Creature.RecordRoundTrip", PTCreatureTest::Flags)

bool FPTCreatureRecordRoundTripTest::RunTest(const FString& Parameters)
{
	// F5 (ADR-012): the record is the creature; it must survive serialization and copies unchanged.
	const FPTCreatureInstance Original = PTCreatureTest::MakeFullRecord();
	TestTrue(TEXT("A full record is valid"), Original.IsValid());
	TestFalse(TEXT("An empty record is not"), FPTCreatureInstance().IsValid());

	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	FPTCreatureInstance::StaticStruct()->SerializeBin(Writer, const_cast<FPTCreatureInstance*>(&Original));
	FPTCreatureInstance Loaded;
	FMemoryReader Reader(Bytes);
	FPTCreatureInstance::StaticStruct()->SerializeBin(Reader, &Loaded);
	TestTrue(TEXT("Every field survives serialization"), Loaded == Original);

	const FPTCreatureInstance Copy = Original;
	TestTrue(TEXT("A copy keeps the InstanceId"), Copy.InstanceId == Original.InstanceId);
	FPTCreatureInstance Other = Original;
	Other.EquippedMoves[5] = 0;
	TestTrue(TEXT("Equality sees the static arrays"), Other != Original);

	TSet<FGuid> Ids;
	for (int32 Index = 0; Index < 100; ++Index)
	{
		Ids.Add(PTCreatureTest::MakeFullRecord().InstanceId);
	}
	TestEqual(TEXT("100 new records get 100 different InstanceIds"), Ids.Num(), 100);
	return true;
}

/**
 * The user's bug of 2026-10-09: "swapping creatures, the one that comes in has less than half its health, with both
 * full". A record that is full must come out full whatever the trainer's level, and go back as full.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureSwapKeepsHealthTest, "PT.Gameplay.Partner.SwapKeepsHealth", PTCreatureTest::Flags)

bool FPTCreatureSwapKeepsHealthTest::RunTest(const FString& Parameters)
{
	const UCurveTable* Curve = GetDefault<UPTProgressionSettings>()->GetTrainerLevelCurve();
	if (!TestNotNull(TEXT("The trainer level curve"), Curve))
	{
		return false;
	}
	const int32 TrainerLevel = 50; // the curve gives a partner x3 MaxHealth here
	FPTTestWorld TestWorld;
	const UPTSpeciesData* Species = PTCreatureTest::MakeSpecies(100.f, 200.f);
	// A creature that never came out: its record is "full" as MakeNewRecord wrote it.
	const FPTCreatureInstance Fresh = PTCreatureStats::MakeNewRecord(*Species, EPTPotentialTier::Regular, EPTCreatureOrigin::Gift);

	const auto Release = [&](const FPTCreatureInstance& Record) -> UAbilitySystemComponent*
	{
		// The order of APTCreatureCharacter::ApplySpecies for a partner.
		UAbilitySystemComponent* ASC = TestWorld.SpawnAbilityActor();
		TArray<FActiveGameplayEffectHandle> Handles;
		PTCreatureStats::ApplySpecies(*ASC, *Species);
		PTCreatureStats::ApplyRecordLayers(*ASC, Record, Handles);
		const FGameplayEffectSpecHandle Level = UPTGE_Layer_PartnerTrainerLevel::MakeSpec(*ASC, Curve, TrainerLevel);
		if (Level.IsValid())
		{
			ASC->ApplyGameplayEffectSpecToSelf(*Level.Data.Get());
		}
		PTCreatureStats::ApplyRecordVitals(*ASC, Record, *Species);
		return ASC;
	};
	UAbilitySystemComponent* Out = Release(Fresh);
	const float MaxHealth = Out->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute());
	TestTrue(TEXT("The trainer's level raises the partner's MaxHealth"), MaxHealth > 200.f);
	TestEqual(TEXT("A full record comes out with full Health"), Out->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), MaxHealth, 0.01f);

	// Recalled at half, it comes out again at half; recalled full, full.
	FPTCreatureInstance Half = Fresh;
	Half.CurrentHP = PTCreatureStats::ToRecordHealth(MaxHealth * 0.5f, MaxHealth, *Species, Fresh);
	UAbilitySystemComponent* Again = Release(Half);
	TestEqual(TEXT("Half goes back and comes out as half"), Again->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), MaxHealth * 0.5f, 0.01f);
	FPTCreatureInstance Full = Fresh;
	Full.CurrentHP = PTCreatureStats::ToRecordHealth(MaxHealth, MaxHealth, *Species, Fresh);
	TestEqual(TEXT("Full goes back as what a healer calls full"), Full.CurrentHP, Fresh.CurrentHP, 0.01f);
	TestEqual(TEXT("Fainted goes back as 0"), PTCreatureStats::ToRecordHealth(0.f, MaxHealth, *Species, Fresh), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureLayerOrderTest, "PT.Gameplay.Creature.LayerOrder", PTCreatureTest::Flags)

bool FPTCreatureLayerOrderTest::RunTest(const FString& Parameters)
{
	// F6 (ADR-005): species base, then Potential, then Enhancement, each on the result of the one before.
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	FPTTestWorld TestWorld;
	UAbilitySystemComponent* ASC = TestWorld.SpawnAbilityActor();
	const UPTSpeciesData* Species = PTCreatureTest::MakeSpecies(100.f, 200.f);

	PTCreatureStats::ApplySpecies(*ASC, *Species);
	TestEqual(TEXT("Species base Attack"), ASC->GetNumericAttribute(UPTOffenseSet::GetAttackAttribute()), 100.f);
	TestEqual(TEXT("Health starts full"), ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), 200.f);
	TestTrue(TEXT("The species grants its type"), ASC->HasMatchingGameplayTag(PTTags::Type_Fire));

	FPTCreatureInstance Record;
	Record.InstanceId = FGuid::NewGuid();
	Record.SpeciesId = 4;
	Record.Potential[static_cast<int32>(EPTPotentialStat::Attack)] = EPTPotentialTier::Perfect;
	Record.Potential[static_cast<int32>(EPTPotentialStat::Health)] = EPTPotentialTier::Good;
	Record.Enhancement[static_cast<int32>(EPTEnhancementStat::Attack)] = 5;
	Record.CurrentHP = 50.f;
	Record.CurrentMP = 10.f;

	TArray<FActiveGameplayEffectHandle> Handles;
	PTCreatureStats::ApplyRecordLayers(*ASC, Record, Handles);
	PTCreatureStats::ApplyRecordLayers(*ASC, Record, Handles); // re-applying replaces, never stacks
	const float ExpectedAttack = 100.f * Settings->GetPotentialMultiplier(EPTPotentialTier::Perfect) * Settings->GetEnhancementMultiplier(5);
	TestEqual(TEXT("Attack = base x potential x enhancement (once)"), ASC->GetNumericAttribute(UPTOffenseSet::GetAttackAttribute()), ExpectedAttack, 0.01f);
	TestEqual(TEXT("Two layer effects"), Handles.Num(), 2);

	float MaxHealth = 0.f;
	float MaxMana = 0.f;
	PTCreatureStats::ComputeMaxVitals(*Species, Record, MaxHealth, MaxMana);
	TestEqual(TEXT("ComputeMaxVitals matches the built MaxHealth"), ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()), MaxHealth, 0.01f);
	TestEqual(TEXT("...and MaxMana"), ASC->GetNumericAttribute(UPTManaSet::GetMaxManaAttribute()), MaxMana, 0.01f);

	PTCreatureStats::ApplyRecordVitals(*ASC, Record, *Species);
	TestEqual(TEXT("Health comes from the record"), ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), 50.f);
	TestEqual(TEXT("Mana comes from the record"), ASC->GetNumericAttribute(UPTManaSet::GetManaAttribute()), 10.f);

	// The layer effects use their F6 channels.
	for (const FGameplayModifierInfo& Modifier : GetDefault<UPTGE_Layer_Potential>()->Modifiers)
	{
		TestEqual(TEXT("Potential modifiers are in the Potential channel"), UPTGameplayEffect::GetModifierChannelIndex(Modifier),
			PTAttributeLayers::ToChannelIndex(EPTAttributeLayer::Potential));
	}
	for (const FGameplayModifierInfo& Modifier : GetDefault<UPTGE_Layer_Enhancement>()->Modifiers)
	{
		TestEqual(TEXT("Enhancement modifiers are in the Enhancement channel"), UPTGameplayEffect::GetModifierChannelIndex(Modifier),
			PTAttributeLayers::ToChannelIndex(EPTAttributeLayer::Enhancement));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureTeamTest, "PT.Gameplay.Creature.TeamReplication", PTCreatureTest::Flags)

bool FPTCreatureTeamTest::RunTest(const FString& Parameters)
{
	// Private data: only the owner receives its team (CLAUDE.md, ADR-012).
	// RepIndex is assigned when the class sets up its replication data (the engine does it before replicating).
	UPTCreatureTeamComponent::StaticClass()->SetUpRuntimeReplicationData();
	TArray<FLifetimeProperty> Lifetime;
	GetDefault<UPTCreatureTeamComponent>()->GetLifetimeReplicatedProps(Lifetime);
	const FProperty* TeamProperty = UPTCreatureTeamComponent::StaticClass()->FindPropertyByName(TEXT("Team"));
	const FLifetimeProperty* Found = TeamProperty
		? Lifetime.FindByPredicate([TeamProperty](const FLifetimeProperty& Property) { return Property.RepIndex == TeamProperty->RepIndex; })
		: nullptr;
	if (TestNotNull(TEXT("The team replicates"), Found))
	{
		TestEqual(TEXT("...to the owner only"), static_cast<int32>(Found->Condition), static_cast<int32>(COND_OwnerOnly));
	}

	// The server's rules (a bare world has no creature catalog, so species aren't checked here).
	FPTTestWorld TestWorld;
	AActor* Owner = TestWorld.World->SpawnActor<AActor>();
	UPTCreatureTeamComponent* Team = NewObject<UPTCreatureTeamComponent>(Owner);
	Team->RegisterComponent();

	const int32 MaxTeam = GetDefault<UPTCreatureSettings>()->MaxTeamSize;
	TArray<FGuid> Added;
	for (int32 Index = 0; Index < MaxTeam; ++Index)
	{
		FPTCreatureInstance Record = PTCreatureTest::MakeFullRecord();
		Added.Add(Record.InstanceId);
		TestTrue(TEXT("A creature joins the team"), Team->AddCreature(Record) == EPTTeamAddResult::Added);
	}
	TestEqual(TEXT("The team is full"), Team->Num(), MaxTeam);
	TestTrue(TEXT("One more is refused"), Team->AddCreature(PTCreatureTest::MakeFullRecord()) == EPTTeamAddResult::TeamFull);

	TestTrue(TEXT("A creature leaves the team"), Team->RemoveCreature(Added[0]));
	FPTCreatureInstance Duplicate = PTCreatureTest::MakeFullRecord();
	Duplicate.InstanceId = Added[1];
	TestTrue(TEXT("A duplicate InstanceId is refused"), Team->AddCreature(Duplicate) == EPTTeamAddResult::InvalidRecord);
	TestTrue(TEXT("An empty record is refused"), Team->AddCreature(FPTCreatureInstance()) == EPTTeamAddResult::InvalidRecord);
	TestNotNull(TEXT("A record is found by its InstanceId"), Team->FindRecord(Added[2]));
	TestFalse(TEXT("Removing an unknown id does nothing"), Team->RemoveCreature(FGuid::NewGuid()));
	return true;
}

/**
 * M2 S3: where a species' visual comes from. The local placeholder set wins, then the species' own visual, then nothing
 * (the Blueprint's gray dummy). A machine without the local asset gets null without errors.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureLocalVisualsLookupTest, "PT.Gameplay.Creature.LocalVisualsLookup", PTCreatureTest::Flags)

bool FPTCreatureLocalVisualsLookupTest::RunTest(const FString& Parameters)
{
	using namespace PTCreatureTest;

	UPTSpeciesData* Species = MakeSpecies(10.f, 100.f);
	TestNull(TEXT("No species, no visual"), UPTLocalCreatureVisuals::ResolveVisual(nullptr, nullptr));
	TestNull(TEXT("A species without a mesh and no local set keeps the gray dummy"), UPTLocalCreatureVisuals::ResolveVisual(Species, nullptr));

	Species->Visual.Mesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/TamerOnline/Test/SKM_Species.SKM_Species")));
	TestTrue(TEXT("A species with a mesh uses its own visual"), UPTLocalCreatureVisuals::ResolveVisual(Species, nullptr) == &Species->Visual);

	UPTLocalCreatureVisuals* Local = NewObject<UPTLocalCreatureVisuals>(GetTransientPackage());
	FPTCreatureVisual& OtherSpecies = Local->Species.Add(Species->SpeciesId + 1);
	OtherSpecies.Mesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/_LocalPlaceholder/SKM_Other.SKM_Other")));
	TestTrue(TEXT("A local set without this species falls back to the species"), UPTLocalCreatureVisuals::ResolveVisual(Species, Local) == &Species->Visual);

	FPTCreatureVisual& Placeholder = Local->Species.Add(Species->SpeciesId);
	Placeholder.Mesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/_LocalPlaceholder/SKM_This.SKM_This")));
	Placeholder.Scale = 0.5f;
	const FPTCreatureVisual* Resolved = UPTLocalCreatureVisuals::ResolveVisual(Species, Local);
	TestTrue(TEXT("The local placeholder wins"), Resolved && Resolved->Scale == 0.5f && Resolved->Mesh == Placeholder.Mesh);

#if !UE_BUILD_SHIPPING
	bool bCalled = false;
	const UPTLocalCreatureVisuals* Loaded = Local;
	const TSharedPtr<FStreamableHandle> Handle = UPTCreatureDataSubsystem::LoadLocalVisualsAt(
		FSoftObjectPath(TEXT("/Game/_LocalPlaceholder/DA_PT_DoesNotExist.DA_PT_DoesNotExist")),
		[&bCalled, &Loaded](const UPTLocalCreatureVisuals* Visuals) { bCalled = true; Loaded = Visuals; });
	TestTrue(TEXT("A missing local asset answers at once"), bCalled && !Handle.IsValid());
	TestNull(TEXT("A missing local asset answers null"), Loaded);
#endif
	return true;
}

/** M2 S4: the clip a creature plays for its state (faint > hit > run > walk > battle idle > idle). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureAnimSlotPickTest, "PT.Gameplay.Creature.AnimSlotPick", PTCreatureTest::Flags)

bool FPTCreatureAnimSlotPickTest::RunTest(const FString& Parameters)
{
	constexpr float Walk = 10.f;
	constexpr float Run = 350.f;
	auto Pick = [](float Speed, bool bDead, bool bFaintDone, bool bInCombat, bool bHit)
	{
		FPTCreatureAnimInput Input;
		Input.Speed = Speed;
		Input.bDead = bDead;
		Input.bFaintDone = bFaintDone;
		Input.bInCombat = bInCombat;
		Input.bHitActive = bHit;
		return PTCreatureAnim::PickSlot(Input, Walk, Run);
	};
	TestEqual(TEXT("Standing still: Idle"), Pick(0.f, false, false, false, false), EPTCreatureAnimSlot::Idle);
	TestEqual(TEXT("Standing in combat: BattleIdle"), Pick(0.f, false, false, true, false), EPTCreatureAnimSlot::BattleIdle);
	TestEqual(TEXT("Slow: Walk"), Pick(100.f, false, false, true, false), EPTCreatureAnimSlot::Walk);
	TestEqual(TEXT("Fast: Run"), Pick(400.f, false, false, false, false), EPTCreatureAnimSlot::Run);
	TestEqual(TEXT("A hit wins over moving"), Pick(400.f, false, false, false, true), EPTCreatureAnimSlot::Hit);
	TestEqual(TEXT("Fainting wins over everything"), Pick(400.f, true, false, true, true), EPTCreatureAnimSlot::Faint);
	TestEqual(TEXT("After the faint clip: FaintLoop"), Pick(0.f, true, true, false, false), EPTCreatureAnimSlot::FaintLoop);
	TestTrue(TEXT("Idle, Walk and FaintLoop loop"), PTCreatureAnim::IsLooping(EPTCreatureAnimSlot::Idle)
		&& PTCreatureAnim::IsLooping(EPTCreatureAnimSlot::Walk) && PTCreatureAnim::IsLooping(EPTCreatureAnimSlot::FaintLoop));
	TestFalse(TEXT("Hit and Faint play once"), PTCreatureAnim::IsLooping(EPTCreatureAnimSlot::Hit) || PTCreatureAnim::IsLooping(EPTCreatureAnimSlot::Faint));
	return true;
}

/** M2 S4: Vitality (CPD 0) is the HP fraction, clamped, and the faint value while fainted (the tail flame follows it). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureVitalityCpdTest, "PT.Gameplay.Creature.VitalityCpd", PTCreatureTest::Flags)

bool FPTCreatureVitalityCpdTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Full HP: 1"), PTCreatureVisuals::ComputeVitality(80.f, 80.f, false, 0.05f), 1.f);
	TestEqual(TEXT("Half HP: 0.5"), PTCreatureVisuals::ComputeVitality(40.f, 80.f, false, 0.05f), 0.5f);
	TestEqual(TEXT("Over max is clamped"), PTCreatureVisuals::ComputeVitality(90.f, 80.f, false, 0.05f), 1.f);
	TestEqual(TEXT("No max yet: full"), PTCreatureVisuals::ComputeVitality(0.f, 0.f, false, 0.05f), 1.f);
	TestEqual(TEXT("Fainted: the faint value"), PTCreatureVisuals::ComputeVitality(0.f, 80.f, true, 0.05f), 0.05f);
	TestEqual(TEXT("The CPD index is 0 (M_PT_Creature)"), PTCreatureVisuals::VitalityCpdIndex, 0);
	return true;
}

/** M2 S4: the dedicated server never loads creature visuals (rule 6); clients and listen servers do. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureServerSkipsVisualsTest, "PT.Gameplay.Creature.ServerSkipsVisuals", PTCreatureTest::Flags)

bool FPTCreatureServerSkipsVisualsTest::RunTest(const FString& Parameters)
{
	TestFalse(TEXT("Dedicated server: no visuals"), PTCreatureVisuals::ShouldLoadVisuals(NM_DedicatedServer));
	TestTrue(TEXT("Client: visuals"), PTCreatureVisuals::ShouldLoadVisuals(NM_Client));
	TestTrue(TEXT("Listen server: visuals"), PTCreatureVisuals::ShouldLoadVisuals(NM_ListenServer));
	TestTrue(TEXT("Standalone: visuals"), PTCreatureVisuals::ShouldLoadVisuals(NM_Standalone));
	return true;
}

/** The heal service (PTHealTeam and the test healer NPC): a hurt record is full again, a fainted one is conscious again. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureHealRecordsTest, "PT.Gameplay.Creature.HealRecords", PTCreatureTest::Flags)

bool FPTCreatureHealRecordsTest::RunTest(const FString& Parameters)
{
	FPTTestWorld TestWorld;
	AActor* Owner = TestWorld.World->SpawnActor<AActor>();
	UPTCreatureTeamComponent* Team = NewObject<UPTCreatureTeamComponent>(Owner);
	Team->RegisterComponent();
	const UPTSpeciesData* Species = PTCreatureTest::MakeSpecies(15.f, 80.f);

	FPTCreatureInstance Hurt = PTCreatureTest::MakeFullRecord();
	FPTCreatureInstance Fainted = PTCreatureTest::MakeFullRecord();
	FPTCreatureInstance Unknown = PTCreatureTest::MakeFullRecord();
	Hurt.SpeciesId = Fainted.SpeciesId = Species->SpeciesId;
	Unknown.SpeciesId = 9999;
	Hurt.CurrentHP = 7.f;
	Hurt.CurrentMP = 1.f;
	Fainted.CurrentHP = 0.f;
	Fainted.CurrentMP = 0.f;
	Unknown.CurrentHP = 3.f;
	Team->AddCreature(Hurt);
	Team->AddCreature(Fainted);
	Team->AddCreature(Unknown);
	TestNull(TEXT("Before: the first conscious record is not the fainted one"), Team->FindFirstConscious() && Team->FindFirstConscious()->InstanceId == Fainted.InstanceId ? Team : nullptr);

	const int32 Healed = PTPartner::HealRecords(*Team, [Species](int32 SpeciesId) { return SpeciesId == Species->SpeciesId ? Species : nullptr; });
	TestEqual(TEXT("Two records healed; a species that isn't loaded is skipped"), Healed, 2);

	float MaxHealth = 0.f;
	float MaxMana = 0.f;
	PTCreatureStats::ComputeMaxVitals(*Species, Hurt, MaxHealth, MaxMana);
	const FPTCreatureInstance* HurtNow = Team->FindRecord(Hurt.InstanceId);
	const FPTCreatureInstance* FaintedNow = Team->FindRecord(Fainted.InstanceId);
	const FPTCreatureInstance* UnknownNow = Team->FindRecord(Unknown.InstanceId);
	if (TestNotNull(TEXT("The hurt record is still there"), HurtNow) && TestNotNull(TEXT("The fainted record is still there"), FaintedNow)
		&& TestNotNull(TEXT("The skipped record is still there"), UnknownNow))
	{
		TestEqual(TEXT("Hurt: full HP"), HurtNow->CurrentHP, MaxHealth);
		TestEqual(TEXT("Hurt: full MP"), HurtNow->CurrentMP, MaxMana);
		TestTrue(TEXT("Fainted: conscious again (HP > 0, full)"), FaintedNow->CurrentHP > 0.f && FaintedNow->CurrentHP == MaxHealth);
		TestEqual(TEXT("Skipped: untouched"), UnknownNow->CurrentHP, 3.f);
	}
	return true;
}

/** Hotfix 2026-10-05: the heal service restores the living trainer's HP too; a dead trainer is not revived. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureHealTrainerTest, "PT.Gameplay.Creature.HealTrainer", PTCreatureTest::Flags)

bool FPTCreatureHealTrainerTest::RunTest(const FString& Parameters)
{
	FPTTestWorld TestWorld;
	UAbilitySystemComponent* Trainer = TestWorld.SpawnTrainerAbilityActor();
	Trainer->SetNumericAttributeBase(UPTVitalSet::GetMaxHealthAttribute(), 150.f);
	Trainer->SetNumericAttributeBase(UPTVitalSet::GetHealthAttribute(), 40.f);
	TestFalse(TEXT("A dead trainer is not healed"), PTPartner::HealTrainer(Trainer, /*bDead*/ true));
	TestEqual(TEXT("...its HP stays"), Trainer->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), 40.f);
	TestTrue(TEXT("A living trainer is healed"), PTPartner::HealTrainer(Trainer, /*bDead*/ false));
	TestEqual(TEXT("...to full HP"), Trainer->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), 150.f);
	TestFalse(TEXT("No ASC: nothing to heal"), PTPartner::HealTrainer(nullptr, false));
	return true;
}


/** Night item 45: which wild creatures keep their vital bar, and the slower movement tick far from players. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTSignificanceTest, "PT.Gameplay.World.Significance", PTCreatureTest::Flags)

bool FPTSignificanceTest::RunTest(const FString& Parameters)
{
	const TArray<float> Distances = { 900.f, 100.f, 3000.f, 500.f, 2400.f };
	const TArray<bool> Keep = PTSignificance::PickNearest(Distances, 2, 2500.f);
	TestTrue(TEXT("The two nearest within reach keep their bar"), Keep.Num() == 5 && Keep[1] && Keep[3] && !Keep[0] && !Keep[2] && !Keep[4]);
	const TArray<bool> All = PTSignificance::PickNearest(Distances, 10, 2500.f);
	TestTrue(TEXT("...a room for many still leaves out the one beyond reach"), All[0] && All[1] && All[3] && All[4] && !All[2]);
	TestTrue(TEXT("Nobody: no bar"), PTSignificance::PickNearest({}, 5, 2500.f).IsEmpty());
	TestEqual(TEXT("Near a player: every frame"), PTSignificance::MovementInterval(1000.f, 3000.f, 0.2f), 0.f);
	TestEqual(TEXT("Far from all: the slower tick"), PTSignificance::MovementInterval(4000.f, 3000.f, 0.2f), 0.2f);
	return true;
}

/** ADR-035: when a body leaves a print on soft ground, and which foot. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTFootprintsTest, "PT.Gameplay.World.Footprints", PTCreatureTest::Flags)

bool FPTFootprintsTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Far enough on sand, walking: a print"), PTFootprints::ShouldPrint(70.f, 60.f, true, true));
	TestFalse(TEXT("Too close to the last one"), PTFootprints::ShouldPrint(30.f, 60.f, true, true));
	TestFalse(TEXT("Not on soft ground"), PTFootprints::ShouldPrint(70.f, 60.f, false, true));
	TestFalse(TEXT("Standing or in the air"), PTFootprints::ShouldPrint(70.f, 60.f, true, false));
	TestTrue(TEXT("The feet alternate"), PTFootprints::SideOffset(0, 20.f) < 0.f && PTFootprints::SideOffset(1, 20.f) > 0.f);
	TestTrue(TEXT("The project names sand as soft"), GetDefault<UPTFootprintSettings>()->SoftSurfaces.Contains(FString(TEXT("Sand"))));
	return true;
}

/** ADR-035: which trees start fading and which come back as the trainer walks. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTViewOcclusionTest, "PT.Gameplay.World.ViewOcclusion", PTCreatureTest::Flags)

bool FPTViewOcclusionTest::RunTest(const FString& Parameters)
{
	TArray<int32> Fade;
	TArray<int32> Restore;
	PTViewOcclusion::Diff(TSet<int32>{ 1, 2 }, TArray<int32>{ 2, 3 }, Fade, Restore);
	TestTrue(TEXT("The new one fades, the old one comes back, the one still near stays"), Fade == TArray<int32>{ 3 } && Restore == TArray<int32>{ 1 });
	PTViewOcclusion::Diff(TSet<int32>{}, TArray<int32>{}, Fade, Restore);
	TestTrue(TEXT("Nothing near: nothing changes"), Fade.IsEmpty() && Restore.IsEmpty());
	return true;
}

/** Night item 1: what deep water does with and without a creature that can Surf. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTSurfTest, "PT.Gameplay.World.Surf", PTCreatureTest::Flags)

bool FPTSurfTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("The shallows are walked"), PTSurf::Decide(false, false) == EPTSurfAnswer::Walk && PTSurf::Decide(false, true) == EPTSurfAnswer::Walk);
	TestTrue(TEXT("Deep water with Surf: the trainer surfs"), PTSurf::Decide(true, true) == EPTSurfAnswer::Surf);
	TestTrue(TEXT("...without it: back to the shore"), PTSurf::Decide(true, false) == EPTSurfAnswer::TurnBack);
	TestTrue(TEXT("The water volume swims"), GetDefault<APTWaterVolume>()->bWaterVolume);
	return true;
}

/** The ridden creature drawn under its trainer: on the ground, in the air, and swimming at the surface (27/10). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTRideLookTest, "PT.Gameplay.World.RideLook", PTCreatureTest::Flags)

bool FPTRideLookTest::RunTest(const FString& Parameters)
{
	UPTRideLookSettings* Settings = NewObject<UPTRideLookSettings>();
	Settings->SeatDrop = 80.f;
	Settings->SeatShare = 0.75f;
	Settings->SurfSink = 0.5f;
	const float Half = 90.f;
	const float Creature = 200.f;
	TestEqual(TEXT("A ridden or flying creature stands on the capsule's bottom"), PTRideLook::CreatureBaseZ(EPTRideMode::Fly, Half, Creature, 0.5f), -Half);
	TestEqual(TEXT("A surfing creature swims half under the surface"), PTRideLook::CreatureBaseZ(EPTRideMode::Surf, Half, Creature, 0.5f), -100.f);
	// Ride: back at -90 + 150 = 60, the hips 80 above the feet.
	TestEqual(TEXT("The trainer sits on the creature's back"), PTRideLook::TrainerFeetZ(EPTRideMode::Ride, Half, Creature, 1.f, *Settings), -20.f);
	const float SurfFeet = PTRideLook::TrainerFeetZ(EPTRideMode::Surf, Half, Creature, 1.f, *Settings);
	TestTrue(TEXT("On the water the trainer's hips stay above the surface (the capsule middle)"), SurfFeet + Settings->SeatDrop > 0.f);
	TestTrue(TEXT("A bigger trainer sits lower by its hips"), PTRideLook::TrainerFeetZ(EPTRideMode::Ride, Half, Creature, 1.2f, *Settings) < -20.f);
	return true;
}

/** Night item 2: what a ride request gets, the ride speed and the flyer's lift. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMountTest, "PT.Gameplay.World.Mount", PTCreatureTest::Flags)

bool FPTMountTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Busy first"), PTMount::Decide(true, true, true, true) == EPTMountCheck::Busy);
	TestTrue(TEXT("No creature that carries"), PTMount::Decide(false, false, true, false) == EPTMountCheck::NoCreature);
	TestTrue(TEXT("The zone forbids it"), PTMount::Decide(false, true, false, true) == EPTMountCheck::ForbiddenHere);
	TestTrue(TEXT("Rides"), PTMount::Decide(false, true, true, false) == EPTMountCheck::Ride);
	TestTrue(TEXT("A flyer flies"), PTMount::Decide(false, true, true, true) == EPTMountCheck::Fly);
	TestEqual(TEXT("Ride speed against the walk"), PTMount::SpeedScale(900.f, 450.f), 2.f);
	TestEqual(TEXT("Unknown speed keeps the walk"), PTMount::SpeedScale(0.f, 450.f), 1.f);
	TestEqual(TEXT("Below the height: climbs, at most 1"), PTMount::Lift(0.f, 350.f, 1.f), 1.f);
	TestEqual(TEXT("Above it: sinks"), PTMount::Lift(400.f, 350.f, 1.f), -0.5f);
	const UPTMountSettings* Settings = GetDefault<UPTMountSettings>();
	TestTrue(TEXT("The height and its tolerance are data"), Settings->FlyHeight > 0.f && Settings->FlyHeightTolerance > 0.f);
	return true;
}

/** Night items 3 and 4: the reel's timing, the headbutt answer and the encounter weights. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTFishingTest, "PT.Gameplay.World.Fishing", PTCreatureTest::Flags)

bool FPTFishingTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("No bite yet: too early"), PTFishing::Judge(10.0, -1.0, 1.5f) == EPTFishPress::TooEarly);
	TestTrue(TEXT("Before the bite: too early"), PTFishing::Judge(10.0, 11.0, 1.5f) == EPTFishPress::TooEarly);
	TestTrue(TEXT("Inside the window: caught"), PTFishing::Judge(11.2, 10.0, 1.5f) == EPTFishPress::Caught);
	TestTrue(TEXT("After it: too late"), PTFishing::Judge(12.0, 10.0, 1.5f) == EPTFishPress::TooLate);
	TestTrue(TEXT("A resting tree"), PTHeadbutt::Decide(true, true) == EPTHeadbuttCheck::Resting);
	TestTrue(TEXT("No Headbutt"), PTHeadbutt::Decide(false, false) == EPTHeadbuttCheck::NeedCapability);
	TestTrue(TEXT("Shaken"), PTHeadbutt::Decide(false, true) == EPTHeadbuttCheck::Shake);
	UPTSpawnTable* Table = NewObject<UPTSpawnTable>();
	FPTSpawnEntry A; A.SpeciesId = 129; A.Weight = 6.f;
	FPTSpawnEntry B; B.SpeciesId = 147; B.Weight = -1.f;
	Table->Entries = { A, B };
	const TArray<float> Weights = PTEncounter::Weights(*Table);
	TestTrue(TEXT("Weights follow the table, never below 0"), Weights.Num() == 2 && Weights[0] == 6.f && Weights[1] == 0.f);
	const UPTFishingSettings* Fishing = GetDefault<UPTFishingSettings>();
	TestTrue(TEXT("The bite wait and window are data"), Fishing->BiteMaxMs >= Fishing->BiteMinMs && Fishing->ReactSeconds > 0.f && Fishing->RodItemId > 0);
	TestTrue(TEXT("A headbutt chance in 0..1"), GetDefault<UPTHeadbuttSettings>()->EncounterChance >= 0.f && GetDefault<UPTHeadbuttSettings>()->EncounterChance <= 1.f);
	return true;
}

/** Night item 7: the Market's book follows the backend's rules (one settlement, the fee, the cap, returns once). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMarketBookTest, "PT.Gameplay.Economy.Market", PTCreatureTest::Flags)

bool FPTMarketBookTest::RunTest(const FString& Parameters)
{
	UPTMarketSettings* Settings = NewObject<UPTMarketSettings>();
	Settings->FeePercent = 7;
	Settings->MaxListingsPerCharacter = 2;
	Settings->ListingHours = 1;
	Settings->MaxPrice = 1000;
	FPTMarketBook Book;
	FGuid A, B, C;
	TestTrue(TEXT("A price above the cap"), Book.List(TEXT("s"), TEXT("Seller"), 1, 2, 1001, 0.0, *Settings, A) == EPTMarketNotice::BadPrice);
	TestTrue(TEXT("Listed"), Book.List(TEXT("s"), TEXT("Seller"), 1, 2, 100, 0.0, *Settings, A) == EPTMarketNotice::Listed);
	TestTrue(TEXT("Listed again"), Book.List(TEXT("s"), TEXT("Seller"), 1, 1, 30, 0.0, *Settings, B) == EPTMarketNotice::Listed);
	TestTrue(TEXT("The cap"), Book.List(TEXT("s"), TEXT("Seller"), 1, 1, 30, 0.0, *Settings, C) == EPTMarketNotice::TooManyLines);
	const TArray<FPTMarketLine> Found = Book.Search(1, 10, 1.0);
	TestTrue(TEXT("Cheapest first"), Found.Num() == 2 && Found[0].Price == 30 && Found[1].Price == 100);
	int64 Price = 0;
	TestTrue(TEXT("One's own line"), Book.Buy(TEXT("s"), A, 1.0, *Settings, Price) == EPTMarketNotice::OwnLine);
	TestTrue(TEXT("Bought"), Book.Buy(TEXT("b"), A, 1.0, *Settings, Price) == EPTMarketNotice::Bought && Price == 100);
	TestTrue(TEXT("Settles once"), Book.Buy(TEXT("c"), A, 1.0, *Settings, Price) == EPTMarketNotice::NotFound);
	const TArray<FPTMarketReturn> ToSeller = Book.Collect(TEXT("s"));
	TestTrue(TEXT("The seller gets the price minus the fee"), ToSeller.Num() == 1 && ToSeller[0].Money == 100 - FPTMarketBook::Fee(100, 7) && ToSeller[0].Money == 93);
	TestTrue(TEXT("Collected once"), Book.Collect(TEXT("s")).IsEmpty());
	const TArray<FPTMarketReturn> ToBuyer = Book.Collect(TEXT("b"));
	TestTrue(TEXT("The buyer gets the items"), ToBuyer.Num() == 1 && ToBuyer[0].ItemId == 1 && ToBuyer[0].Count == 2);
	TestTrue(TEXT("Someone else can't take a line back"), Book.Cancel(TEXT("b"), B) == EPTMarketNotice::NotSeller);
	TestEqual(TEXT("A line past its time ends"), Book.Expire(2.0 * 3600.0), 1);
	const TArray<FPTMarketReturn> Back = Book.Collect(TEXT("s"));
	TestTrue(TEXT("...and its items go back"), Back.Num() == 1 && Back[0].Count == 1 && Book.NumOpen() == 0);
	return true;
}

/** Night item 21: the grid answers every item in the cells a circle touches, and none far away. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTSpatialGridTest, "PT.Gameplay.World.SpatialGrid", PTCreatureTest::Flags)

bool FPTSpatialGridTest::RunTest(const FString& Parameters)
{
	FPTSpatialGrid Grid(1000.f);
	Grid.Add(1, FVector(100.f, 100.f, 0.f));
	Grid.Add(2, FVector(1900.f, 100.f, 0.f));
	Grid.Add(3, FVector(-50.f, -50.f, 0.f));
	Grid.Add(4, FVector(9000.f, 9000.f, 0.f));
	TArray<int32> Found;
	Grid.Query(FVector(150.f, 150.f, 0.f), 200.f, Found);
	TestTrue(TEXT("Its own cell and the neighbour the circle crosses"), Found.Contains(1) && Found.Contains(3));
	TestFalse(TEXT("Not a far cell"), Found.Contains(4));
	Found.Reset();
	Grid.Query(FVector(1000.f, 100.f, 0.f), 950.f, Found);
	TestTrue(TEXT("A wide circle covers both cells"), Found.Contains(1) && Found.Contains(2));
	TestTrue(TEXT("Negative coordinates have their own cells"), FPTSpatialGrid::CellOf(FVector(-50.f, -50.f, 0.f), 1000.f) == FIntPoint(-1, -1));
	return true;
}

/** ADR-035 decision 10: citizenship is bought for a known city with a Center, if the money covers it. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCitizenshipTest, "PT.Gameplay.World.Citizenship", PTCreatureTest::Flags)

bool FPTCitizenshipTest::RunTest(const FString& Parameters)
{
	FPTCitizenshipCity City;
	City.CityId = TEXT("Aurora");
	City.Price = 500;
	TestTrue(TEXT("No such city"), PTCitizenship::Check(nullptr, true, 1000) == EPTCitizenshipCheck::UnknownCity);
	TestTrue(TEXT("A city with no Center in the map"), PTCitizenship::Check(&City, false, 1000) == EPTCitizenshipCheck::UnknownCity);
	TestTrue(TEXT("Not enough money"), PTCitizenship::Check(&City, true, 499) == EPTCitizenshipCheck::NotEnoughMoney);
	TestTrue(TEXT("Bought"), PTCitizenship::Check(&City, true, 500) == EPTCitizenshipCheck::Ok);
	TestFalse(TEXT("A heal does not move the respawn (the owner, 20/10)"), GetDefault<UPTCitizenshipSettings>()->bHealSetsRespawn);
	TestNotNull(TEXT("Aurora sells it"), GetDefault<UPTCitizenshipSettings>()->Find(TEXT("Aurora")));
	return true;
}

/** The owner's answer of 20/10: only those who helped bring an Ancient down get its title and rewards. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTAncientRewardTest, "PT.Gameplay.World.AncientReward", PTCreatureTest::Flags)

bool FPTAncientRewardTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("A real share helped"), PTAncient::IsHelper(50.f, 1000.f, 0.01f));
	TestFalse(TEXT("A scratch below the share did not"), PTAncient::IsHelper(5.f, 1000.f, 0.01f));
	TestFalse(TEXT("No damage, no help"), PTAncient::IsHelper(0.f, 1000.f, 0.f));
	TestEqual(TEXT("The title flag names the step"), PTAncient::TitleFlag(3), FName(TEXT("title.ancient.3")));
	const UPTAncientSettings* Settings = GetDefault<UPTAncientSettings>();
	TestTrue(TEXT("The reward is data"), Settings->HelperXp > 0 && Settings->HelperItems.Num() > 0);
	return true;
}
#endif // WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureAnimLegsTest, "PT.Gameplay.Creature.AnimLegs", PTCreatureTest::Flags)

bool FPTCreatureAnimLegsTest::RunTest(const FString& Parameters)
{
	// A biped of the local models: root > pelvis > (spine_01 > spine_02 > head, arms) and (legs).
	const TArray<FName> Names = { TEXT("root"), TEXT("pelvis"), TEXT("spine_01"), TEXT("spine_02"), TEXT("head"),
		TEXT("left_arm_01"), TEXT("left_hand"), TEXT("left_leg_01"), TEXT("left_foot"), TEXT("tail_01") };
	const TArray<int32> Parents = { -1, 0, 1, 2, 3, 3, 5, 1, 7, 1 };
	const TArray<uint8> Mask = PTCreatureAnim::MakeLegsMask(Names, Parents);
	TestEqual(TEXT("One entry per bone"), Mask.Num(), Names.Num());
	TestEqual(TEXT("The hips walk"), Mask[1], uint8(1));
	TestEqual(TEXT("The spine plays the move"), Mask[2], uint8(0));
	TestEqual(TEXT("The head plays the move"), Mask[4], uint8(0));
	TestEqual(TEXT("The arms play the move"), Mask[6], uint8(0));
	TestEqual(TEXT("The legs walk"), Mask[7] + Mask[8], 2);
	TestEqual(TEXT("The tail walks"), Mask[9], uint8(1));

	// A leg hanging from the spine (a quadruped's front leg named as a leg) still walks.
	const TArray<uint8> Front = PTCreatureAnim::MakeLegsMask({ TEXT("root"), TEXT("spine_01"), TEXT("front_leg"), TEXT("front_paw") }, { -1, 0, 1, 2 });
	TestEqual(TEXT("A front leg walks"), Front[2], uint8(1));
	TestEqual(TEXT("And what hangs from it"), Front[3], uint8(1));

	TestTrue(TEXT("No spine: the move plays on the whole body"), PTCreatureAnim::MakeLegsMask({ TEXT("root"), TEXT("fin") }, { -1, 0 }).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTAncientTest, "PT.Gameplay.Creature.Ancient", PTCreatureTest::Flags)

bool FPTAncientTest::RunTest(const FString& Parameters)
{
	// The Ancient bosses (docs/gdd/ilha-ancestrais.md): never caught, much stronger, born one after the other.
	TestFalse(TEXT("An Ancient boss is never caught"), PTCreatureVariants::IsCapturable(EPTCreatureVariant::Ancient));
	float Health = 1.f, Offense = 1.f;
	TestTrue(TEXT("It has its multipliers"), PTCreatureVariants::GetMultipliers(EPTCreatureVariant::Ancient, Health, Offense) && Health > 10.f && Offense > 1.f);
	TArray<FPTAncientBoss> Bosses;
	for (const int32 Step : { 3, 1, 2 })
	{
		FPTAncientBoss& Boss = Bosses.AddDefaulted_GetRef();
		Boss.Step = Step;
		Boss.SpeciesId = 100 + Step;
	}
	TestEqual(TEXT("Nothing killed: the first is next"), PTAncient::NextStep(Bosses, 0), 1);
	TestEqual(TEXT("After the first, the second"), PTAncient::NextStep(Bosses, 1), 2);
	TestEqual(TEXT("After the last, none"), PTAncient::NextStep(Bosses, 3), 0);
	// Night item 21: the phases of the fight.
	const TArray<float> Fractions = { 0.66f, 0.33f };
	TestEqual(TEXT("Full health: the first phase"), PTAncient::PhaseOf(1.f, Fractions), 0);
	TestEqual(TEXT("At two thirds: the second"), PTAncient::PhaseOf(0.66f, Fractions), 1);
	TestEqual(TEXT("Below a third: the third"), PTAncient::PhaseOf(0.1f, Fractions), 2);
	TestTrue(TEXT("The anger grows once per phase"), FMath::IsNearlyEqual(PTAncient::PhaseMultiplier(0, 1.25f), 1.f) && FMath::IsNearlyEqual(PTAncient::PhaseMultiplier(2, 1.25f), 1.5625f));
	TestTrue(TEXT("The project has two phase marks"), GetDefault<UPTAncientSettings>()->PhaseHealthFractions.Num() == 2);
	return true;
}
