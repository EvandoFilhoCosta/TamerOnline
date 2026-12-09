// Copyright TamerOnline. All Rights Reserved.

#include "Attributes/PTDefenseSet.h"
#include "Attributes/PTManaSet.h"
#include "Attributes/PTMovementSet.h"
#include "Attributes/PTOffenseSet.h"
#include "Attributes/PTVitalSet.h"
#include "Characters/PTCreatureCharacter.h"
#include "Characters/PTTrainerCharacter.h"
#include "Framework/PTPlayerState.h"
#include "Progression/PTProgressionSettings.h"
#include "AbilitySystemComponent.h"
#include "Misc/AutomationTest.h"
#include "Net/UnrealNetwork.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTGASDefaultsTest, "PT.Gameplay.GAS.Placement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTGASDefaultsTest::RunTest(const FString& Parameters)
{
	// ADR-004: the trainer's ASC lives on the PlayerState (Mixed); a creature owns its own (Minimal unless partner).
	const APTPlayerState* PS = GetDefault<APTPlayerState>();
	const UAbilitySystemComponent* TrainerASC = PS->GetAbilitySystemComponent();
	if (TestNotNull(TEXT("PlayerState has an ASC"), TrainerASC))
	{
		TestTrue(TEXT("Trainer ASC replicates"), TrainerASC->GetIsReplicated());
		TestEqual(TEXT("Trainer ASC is Mixed"), TrainerASC->ReplicationMode, EGameplayEffectReplicationMode::Mixed);
	}
	TestEqual(TEXT("PlayerState net update frequency is the player budget"), PS->GetNetUpdateFrequency(), 30.f);

	const APTCreatureCharacter* Creature = GetDefault<APTCreatureCharacter>();
	const UAbilitySystemComponent* CreatureASC = Creature->GetAbilitySystemComponent();
	if (TestNotNull(TEXT("Creature has its own ASC"), CreatureASC))
	{
		TestTrue(TEXT("Creature ASC replicates"), CreatureASC->GetIsReplicated());
		TestEqual(TEXT("Wild creature ASC is Minimal"), CreatureASC->ReplicationMode, EGameplayEffectReplicationMode::Minimal);
	}
	TestFalse(TEXT("A creature is not a partner by default"), Creature->IsPartner());

	// Every body carries its HP/MP bar (the widget class is set in the Blueprint shells).
	TestNotNull(TEXT("Trainer has a VitalBar"), GetDefault<APTTrainerCharacter>()->GetVitalBar());
	TestNotNull(TEXT("Creature has a VitalBar"), Creature->GetVitalBar());

	// The trainer data is configured (the assets come from Tools/unreal/m1_gas_assets.py).
	const UPTProgressionSettings* Progression = GetDefault<UPTProgressionSettings>();
	TestFalse(TEXT("TrainerBaseStats is set"), Progression->TrainerBaseStats.IsNull());
	TestFalse(TEXT("TrainerLevelCurve is set"), Progression->TrainerLevelCurve.IsNull());
	TestEqual(TEXT("Level 0 clamps to 1"), Progression->ClampTrainerLevel(0), 1);
	TestEqual(TEXT("Levels above the maximum clamp to it"), Progression->ClampTrainerLevel(Progression->MaxTrainerLevel + 50), Progression->MaxTrainerLevel);
	return true;
}

namespace PTGASDefaultsTest
{
	/** The attribute set classes among an actor default object's default subobjects (the ASC registers them at init). */
	TSet<const UClass*> GetAttributeSetClasses(const UObject* DefaultObject)
	{
		TArray<UObject*> Subobjects;
		const_cast<UObject*>(DefaultObject)->GetDefaultSubobjects(Subobjects); // non-const engine API; only reads
		TSet<const UClass*> Classes;
		for (const UObject* Subobject : Subobjects)
		{
			if (Subobject && Subobject->IsA<UAttributeSet>())
			{
				Classes.Add(Subobject->GetClass());
			}
		}
		return Classes;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTTrainerDefensiveSetTest, "PT.Gameplay.GAS.TrainerDefensiveSet",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTTrainerDefensiveSetTest::RunTest(const FString& Parameters)
{
	// ADR-011 (combate.md §7): the trainer never attacks and has no MP; creatures have every set.
	const TSet<const UClass*> Trainer = PTGASDefaultsTest::GetAttributeSetClasses(GetDefault<APTPlayerState>());
	TestTrue(TEXT("Trainer has the vital set"), Trainer.Contains(UPTVitalSet::StaticClass()));
	TestTrue(TEXT("Trainer has the defense set"), Trainer.Contains(UPTDefenseSet::StaticClass()));
	TestTrue(TEXT("Trainer has the movement set"), Trainer.Contains(UPTMovementSet::StaticClass()));
	TestFalse(TEXT("Trainer has no mana set"), Trainer.Contains(UPTManaSet::StaticClass()));
	TestFalse(TEXT("Trainer has no offense set"), Trainer.Contains(UPTOffenseSet::StaticClass()));
	TestEqual(TEXT("Trainer has exactly three sets"), Trainer.Num(), 3);

	const TSet<const UClass*> Creature = PTGASDefaultsTest::GetAttributeSetClasses(GetDefault<APTCreatureCharacter>());
	for (const UClass* SetClass : { UPTVitalSet::StaticClass(), UPTManaSet::StaticClass(), UPTDefenseSet::StaticClass(),
		UPTOffenseSet::StaticClass(), UPTMovementSet::StaticClass() })
	{
		TestTrue(FString::Printf(TEXT("Creature has %s"), *SetClass->GetName()), Creature.Contains(SetClass));
	}
	TestEqual(TEXT("Creature has exactly five sets"), Creature.Num(), 5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTAttributeReplicationTest, "PT.Gameplay.GAS.AttributeReplication",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTAttributeReplicationTest::RunTest(const FString& Parameters)
{
	// ADR-011: Health, MaxHealth and MoveSpeed reach everyone (bars, proxies' walk speed); every other attribute only
	// its owner. IncomingDamage is a server-only meta attribute and never replicates.
	const TSet<FName> Public = { TEXT("Health"), TEXT("MaxHealth"), TEXT("MoveSpeed") };
	int32 Checked = 0;
	for (const UClass* SetClass : { UPTVitalSet::StaticClass(), UPTManaSet::StaticClass(), UPTDefenseSet::StaticClass(),
		UPTOffenseSet::StaticClass(), UPTMovementSet::StaticClass() })
	{
		const_cast<UClass*>(SetClass)->SetUpRuntimeReplicationData(); // assigns RepIndex (the engine does it before replicating)
		TArray<FLifetimeProperty> Lifetime;
		SetClass->GetDefaultObject()->GetLifetimeReplicatedProps(Lifetime);
		for (TFieldIterator<FStructProperty> It(SetClass); It; ++It)
		{
			if (It->Struct != FGameplayAttributeData::StaticStruct())
			{
				continue;
			}
			const FLifetimeProperty* Found = Lifetime.FindByPredicate([&It](const FLifetimeProperty& Property)
			{
				return Property.RepIndex == It->RepIndex;
			});
			const FString Name = FString::Printf(TEXT("%s.%s"), *SetClass->GetName(), *It->GetName());
			if (It->GetFName() == TEXT("IncomingDamage"))
			{
				TestFalse(Name + TEXT(" doesn't replicate"), It->HasAnyPropertyFlags(CPF_Net));
				continue;
			}
			if (!TestNotNull(Name + TEXT(" replicates"), Found))
			{
				continue;
			}
			const ELifetimeCondition Expected = Public.Contains(It->GetFName()) ? COND_None : COND_OwnerOnly;
			TestEqual(Name + TEXT(" condition"), static_cast<int32>(Found->Condition), static_cast<int32>(Expected));
			TestEqual(Name + TEXT(" notifies always"), static_cast<int32>(Found->RepNotifyCondition), static_cast<int32>(REPNOTIFY_Always));
			++Checked;
		}
	}
	TestEqual(TEXT("Every replicated attribute was checked"), Checked, 13);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
