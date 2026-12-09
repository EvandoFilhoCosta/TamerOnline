// Copyright TamerOnline. All Rights Reserved.

#include "Abilities/PTCombatEffects.h"
#include "Attributes/PTDefenseSet.h"
#include "Attributes/PTMovementSet.h"
#include "Attributes/PTOffenseSet.h"
#include "Combat/PTMoveVfxActor.h"
#include "PTGameplayTags.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTMoveVfxTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMoveVfxRulesTest, "PT.Gameplay.Moves.Vfx.Rules", PTMoveVfxTest::Flags)

bool FPTMoveVfxRulesTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("A projectile starts at its source"), PTMoveVfx::ProjectilePosition(FVector(10.f, 0.f, 0.f), FVector(110.f, 0.f, 0.f), 0.f), FVector(10.f, 0.f, 0.f));
	TestEqual(TEXT("A projectile is half way at p=0.5"), PTMoveVfx::ProjectilePosition(FVector::ZeroVector, FVector(100.f, 20.f, 0.f), 0.5f), FVector(50.f, 10.f, 0.f));
	TestEqual(TEXT("A projectile never passes its target"), PTMoveVfx::ProjectilePosition(FVector::ZeroVector, FVector(100.f, 0.f, 0.f), 2.f), FVector(100.f, 0.f, 0.f));
	TestTrue(TEXT("A slash crosses its forward direction"), PTMoveVfx::SlashAngle(0.f) < 0.f && PTMoveVfx::SlashAngle(1.f) > 0.f);
	TestTrue(TEXT("Expansion grows"), PTMoveVfx::ExpandScale(0.f) < PTMoveVfx::ExpandScale(0.5f));
	TestEqual(TEXT("Opacity holds through most of the effect"), PTMoveVfx::FadeOpacity(0.5f), 1.f);
	TestEqual(TEXT("Opacity is gone at the end"), PTMoveVfx::FadeOpacity(1.f), 0.f);
	TestTrue(TEXT("An effect below the cap may spawn"), PTMoveVfx::CanSpawn(3, 4));
	TestFalse(TEXT("An effect at the cap is dropped"), PTMoveVfx::CanSpawn(4, 4));
	TestFalse(TEXT("A zero cap disables effects"), PTMoveVfx::CanSpawn(0, 0));
	TestEqual(TEXT("A burst at twice its reference size doubles"), PTMoveVfx::NiagaraScale(EPTMoveVfxKind::Burst, 200.f, 100.f), FVector(2.f));
	TestEqual(TEXT("A stream keeps its reach and scales its width"), PTMoveVfx::NiagaraScale(EPTMoveVfxKind::Stream, 45.f, 90.f), FVector(1.f, 0.5f, 0.5f));
	TestTrue(TEXT("A ring lies flat"), PTMoveVfx::NiagaraScale(EPTMoveVfxKind::Ring, 200.f, 200.f).Z < 0.1f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMoveVfxSystemsTest, "PT.Gameplay.Moves.Vfx.Systems", PTMoveVfxTest::Flags)

bool FPTMoveVfxSystemsTest::RunTest(const FString& Parameters)
{
	const UPTMoveVfxSettings* Settings = GetDefault<UPTMoveVfxSettings>();
	for (const FPTMoveVfxFamily& Row : Settings->Families)
	{
		if (Row.Kind != EPTMoveVfxKind::None)
		{
			TestNotNull(*FString::Printf(TEXT("Family %s has a Niagara system"), *Row.Family.ToString()), Settings->FindSystem(Row.Kind));
		}
	}
	TestNotNull(TEXT("The hit burst has a Niagara system"), Settings->FindSystem(EPTMoveVfxKind::Burst));
	for (const FPTStateVfx& Row : Settings->StateEffects)
	{
		TestTrue(*FString::Printf(TEXT("The look of %s has a Niagara system"), *Row.Tag.ToString()),
			!Row.System.IsNull() || Settings->FindSystem(Row.Kind) != nullptr);
	}
	for (const FGameplayTag& Tag : { PTTags::Status_Burn.GetTag(), PTTags::Status_Poison.GetTag(), PTTags::Status_Paralysis.GetTag(),
		PTTags::Status_Sleep.GetTag(), PTTags::Status_Confusion.GetTag(), PTTags::Status_Freeze.GetTag(), PTTags::Effect_Buff.GetTag(),
		PTTags::Effect_Shield.GetTag(), PTTags::Effect_Debuff.GetTag() })
	{
		TestTrue(*FString::Printf(TEXT("%s has a look"), *Tag.ToString()),
			Settings->StateEffects.ContainsByPredicate([&Tag](const FPTStateVfx& Row) { return Row.Tag == Tag; }));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMoveVfxOwnLookTest, "PT.Gameplay.Moves.Vfx.OwnLook", PTMoveVfxTest::Flags)

bool FPTMoveVfxOwnLookTest::RunTest(const FString& Parameters)
{
	// A fresh settings object with one family and one look (efeitos-golpes.md): the look wins, the family stays the fallback.
	UPTMoveVfxSettings* Settings = NewObject<UPTMoveVfxSettings>();
	// A new settings object starts from the .ini's rows (it has a ClawMarks look of its own): start empty.
	Settings->Families.Reset();
	Settings->Looks.Reset();
	FPTMoveVfxFamily Family;
	Family.Family = TEXT("ClawSwipe");
	Family.Kind = EPTMoveVfxKind::Slash;
	Settings->Families.Add(Family);
	FPTMoveVfxFamily Look;
	Look.Family = TEXT("ClawMarks");
	Look.Kind = EPTMoveVfxKind::Burst;
	Look.Impact = TEXT("ClawMarks");
	Settings->Looks.Add(Look);

	const FPTMoveVfxFamily* Own = Settings->ResolveMove(TEXT("ClawMarks"), TEXT("ClawSwipe"));
	TestTrue(TEXT("A move that names a look draws it"), Own && Own->Family == TEXT("ClawMarks"));
	const FPTMoveVfxFamily* Fallback = Settings->ResolveMove(NAME_None, TEXT("ClawSwipe"));
	TestTrue(TEXT("A move with no look draws its family"), Fallback && Fallback->Family == TEXT("ClawSwipe"));
	const FPTMoveVfxFamily* Unknown = Settings->ResolveMove(TEXT("NotMadeYet"), TEXT("ClawSwipe"));
	TestTrue(TEXT("A look not made yet falls back to the family"), Unknown && Unknown->Family == TEXT("ClawSwipe"));
	TestNull(TEXT("No look and no family draws nothing"), Settings->ResolveMove(NAME_None, NAME_None));
	TestNotNull(TEXT("A look's impact is a look too"), Own ? Settings->FindLook(Own->Impact) : nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMoveVfxLookTagTest, "PT.Gameplay.Moves.Vfx.LookTag", PTMoveVfxTest::Flags)

bool FPTMoveVfxLookTagTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("An attack raise is a buff"), UPTGE_MoveBuff::GetLookTag(false, UPTOffenseSet::GetAttackAttribute(), 1.5f), PTTags::Effect_Buff.GetTag());
	TestEqual(TEXT("A defense raise is a shield"), UPTGE_MoveBuff::GetLookTag(false, UPTDefenseSet::GetDefenseAttribute(), 1.5f), PTTags::Effect_Shield.GetTag());
	TestEqual(TEXT("An enemy's lowering is a debuff"), UPTGE_MoveBuff::GetLookTag(true, UPTDefenseSet::GetDefenseAttribute(), 0.7f), PTTags::Effect_Debuff.GetTag());
	TestEqual(TEXT("Below 1 is a debuff even on oneself"), UPTGE_MoveBuff::GetLookTag(false, UPTMovementSet::GetMoveSpeedAttribute(), 0.8f), PTTags::Effect_Debuff.GetTag());
	return true;
}

#endif
