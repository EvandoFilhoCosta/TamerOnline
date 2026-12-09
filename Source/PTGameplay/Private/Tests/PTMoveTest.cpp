// Copyright TamerOnline. All Rights Reserved.

#include "Abilities/PTCombatEffects.h"
#include "Abilities/PTGA_Move.h"
#include "Combat/PTCombatResolution.h"
#include "Creatures/PTCreatureAnimInstance.h"
#include "Creatures/PTMoveData.h"
#include "PTGameplayTags.h"
#include "Tests/PTTestWorld.h"
#include "Misc/AutomationTest.h"
#include "Animation/AnimSequence.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTMoveTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext
		| EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMoveAnimFamilyTest, "PT.Gameplay.Moves.AnimFamily", PTMoveTest::Flags)

bool FPTMoveAnimFamilyTest::RunTest(const FString& Parameters)
{
	UAnimSequence* Physical = NewObject<UAnimSequence>(GetTransientPackage());
	UAnimSequence* Special = NewObject<UAnimSequence>(GetTransientPackage());
	UAnimSequence* Bite = NewObject<UAnimSequence>(GetTransientPackage());
	TMap<FName, TObjectPtr<UAnimSequenceBase>> Families;
	Families.Add(TEXT("Bite"), Bite);
	TestTrue(TEXT("A known family wins"), PTCreatureAnim::PickMoveMontage(Families, TEXT("Bite"), Physical, Special, true) == Bite);
	TestTrue(TEXT("An unknown physical family falls back"), PTCreatureAnim::PickMoveMontage(Families, TEXT("Tackle"), Physical, Special, true) == Physical);
	TestTrue(TEXT("An empty special family falls back"), PTCreatureAnim::PickMoveMontage(Families, NAME_None, Physical, Special, false) == Special);
	return true;
}

/** M2 S6 (ADR-016): when a partner may use a move, in order: partner, move, target, hostility, MP, cooldown. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMoveUseChecksTest, "PT.Gameplay.Move.UseChecks", PTMoveTest::Flags)

bool FPTMoveUseChecksTest::RunTest(const FString& Parameters)
{
	using PTMoves::CheckUse;
	// A move held to charge (the beam): the charge follows the time held, never past full, and adds power in proportion.
	TestEqual(TEXT("Half the charge time is half charged"), PTMoves::ChargeFraction(0.75f, 1.5f), 0.5f);
	TestEqual(TEXT("Held longer stays full"), PTMoves::ChargeFraction(9.f, 1.5f), 1.f);
	TestEqual(TEXT("A move with no charge time is never charged"), PTMoves::ChargeFraction(3.f, 0.f), 0.f);
	TestEqual(TEXT("Full charge with a bonus of 1 doubles the power"), PTMoves::ChargedPower(110.f, 1.f, 1.f), 220.f);
	TestEqual(TEXT("Half charge adds half the bonus"), PTMoves::ChargedPower(100.f, 0.5f, 1.f), 150.f);
	TestEqual(TEXT("No charge keeps the power"), PTMoves::ChargedPower(100.f, 0.f, 1.f), 100.f);
	TestEqual(TEXT("All good"), CheckUse(true, false, true, true, false, true, 40.f, 8.f, false), EPTMoveCheck::Ok);
	TestEqual(TEXT("No partner"), CheckUse(false, false, true, true, false, true, 40.f, 8.f, false), EPTMoveCheck::NoPartner);
	TestEqual(TEXT("Fainted partner"), CheckUse(true, true, true, true, false, true, 40.f, 8.f, false), EPTMoveCheck::PartnerFainted);
	TestEqual(TEXT("Empty slot"), CheckUse(true, false, false, true, false, true, 40.f, 8.f, false), EPTMoveCheck::NoMoveInSlot);
	TestEqual(TEXT("No target selected"), CheckUse(true, false, true, false, false, true, 40.f, 8.f, false), EPTMoveCheck::NoTarget);
	TestEqual(TEXT("Fainted target"), CheckUse(true, false, true, true, true, true, 40.f, 8.f, false), EPTMoveCheck::TargetFainted);
	TestEqual(TEXT("A target it may not hurt"), CheckUse(true, false, true, true, false, false, 40.f, 8.f, false), EPTMoveCheck::CannotHurtTarget);
	TestEqual(TEXT("Not enough MP"), CheckUse(true, false, true, true, false, true, 5.f, 8.f, false), EPTMoveCheck::NotEnoughMana);
	TestEqual(TEXT("Cooling down"), CheckUse(true, false, true, true, false, true, 40.f, 8.f, true), EPTMoveCheck::CoolingDown);
	TestEqual(TEXT("A free move works with 0 MP"), CheckUse(true, false, true, true, false, true, 0.f, 0.f, false), EPTMoveCheck::Ok);
	return true;
}

/** M2 S6: one cooldown tag per slot; melee or projectile by range; the cost and cooldown effects. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMoveDefinitionsTest, "PT.Gameplay.Move.Definitions", PTMoveTest::Flags)

bool FPTMoveDefinitionsTest::RunTest(const FString& Parameters)
{
	TSet<FGameplayTag> Seen;
	for (int32 Slot = 0; Slot < PTCreature::NumMoveSlots; ++Slot)
	{
		const FGameplayTag Tag = PTTags::GetMoveSlotCooldownTag(Slot);
		TestTrue(FString::Printf(TEXT("Slot %d has a cooldown tag under Cooldown.Move"), Slot + 1), Tag.MatchesTag(PTTags::Cooldown_Move));
		Seen.Add(Tag);
	}
	TestEqual(TEXT("One tag per slot of the bar, all different"), Seen.Num(), PTCreature::NumMoveSlots);
	TestFalse(TEXT("No tag outside the bar"), PTTags::GetMoveSlotCooldownTag(PTCreature::NumMoveSlots).IsValid());

	UPTMoveData* Scratch = NewObject<UPTMoveData>(GetTransientPackage());
	Scratch->Range = 200.f;
	UPTMoveData* Ember = NewObject<UPTMoveData>(GetTransientPackage());
	Ember->Range = 900.f;
	TestTrue(TEXT("A short move is melee"), PTMoves::GetAbilityClass(*Scratch) == UPTGA_MoveMelee::StaticClass());
	TestTrue(TEXT("A long move is a projectile"), PTMoves::GetAbilityClass(*Ember) == UPTGA_MoveProjectile::StaticClass());

	const UPTGA_Move* Move = GetDefault<UPTGA_MoveMelee>();
	TestEqual(TEXT("Moves run on the server only (M2 decision 4)"), Move->GetNetExecutionPolicy(), EGameplayAbilityNetExecutionPolicy::ServerOnly);
	TestEqual(TEXT("The cost is instant"), GetDefault<UPTGE_MoveCost>()->DurationPolicy, EGameplayEffectDurationType::Instant);
	TestEqual(TEXT("The cooldown lasts"), GetDefault<UPTGE_MoveCooldown>()->DurationPolicy, EGameplayEffectDurationType::HasDuration);
	return true;
}

/** M2 S6 (ADR-006, ADR-016): a creature's attack spec is tagged Damage.Attack (it rolls accuracy), with its type. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMoveAttackSpecTest, "PT.Gameplay.Move.AttackSpec", PTMoveTest::Flags)

bool FPTMoveAttackSpecTest::RunTest(const FString& Parameters)
{
	FPTTestWorld TestWorld;
	UAbilitySystemComponent* Attacker = TestWorld.SpawnAbilityActor();
	const FGameplayEffectSpecHandle Spec = PTCombat::MakeAttackSpec(*Attacker, Attacker->GetOwnerActor(), 40.f, PTTags::Type_Fire, true);
	if (!TestTrue(TEXT("The spec is made"), Spec.IsValid()))
	{
		return false;
	}
	FGameplayTagContainer Tags;
	Spec.Data->GetAllAssetTags(Tags);
	TestTrue(TEXT("Damage.Attack: it rolls accuracy vs evasion"), Tags.HasTagExact(PTTags::Damage_Attack));
	TestTrue(TEXT("The move's type"), Tags.HasTagExact(PTTags::Type_Fire));
	TestTrue(TEXT("Special"), Tags.HasTagExact(PTTags::Damage_Special));
	TestEqual(TEXT("The power"), Spec.Data->GetSetByCallerMagnitude(PTTags::SetByCaller_Damage_Power, false), 40.f);
	TestTrue(TEXT("The attacker is the body behind the instigator"), PTCombat::GetAttacker(Spec.Data->GetEffectContext()) == Attacker->GetOwnerActor());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
