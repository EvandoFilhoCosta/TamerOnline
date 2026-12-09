// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTCombatResolution.h"
#include "Combat/PTCombatTextActor.h"
#include "PTGameplay.h"
#include "Characters/PTCharacterBase.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/** ui.md 2.4: what a floating number says about a hit, from the cue's two magnitudes (damage and type effectiveness). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTHitFeedbackTest, "PT.Gameplay.Combat.HitFeedback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTHitFeedbackTest::RunTest(const FString& Parameters)
{
	using PTCombat::EHitKind;
	TestTrue(TEXT("A neutral hit"), PTCombat::GetHitKind(1.f, false) == EHitKind::Normal);
	TestTrue(TEXT("A strong type, single or double"), PTCombat::GetHitKind(2.f, false) == EHitKind::Strong && PTCombat::GetHitKind(1.5f, false) == EHitKind::Strong);
	TestTrue(TEXT("A weak type"), PTCombat::GetHitKind(0.5f, false) == EHitKind::Weak);
	TestTrue(TEXT("An immune victim"), PTCombat::GetHitKind(0.f, false) == EHitKind::Immune);
	TestTrue(TEXT("A miss is a miss whatever the type"), PTCombat::GetHitKind(2.f, true) == EHitKind::Miss && PTCombat::GetHitKind(0.f, true) == EHitKind::Miss);

	// A heal as a number (ui.md 2.4).
	TestEqual(TEXT("A potion's 120 shows as 120"), APTCharacterBase::HealShown(300.f, 420.f, 5.f), 120);
	TestEqual(TEXT("A rise too small shows nothing"), APTCharacterBase::HealShown(300.f, 303.f, 5.f), 0);
	TestEqual(TEXT("Damage is not a heal"), APTCharacterBase::HealShown(300.f, 200.f, 5.f), 0);
	TestEqual(TEXT("Coming back from 0 is a return, not a heal"), APTCharacterBase::HealShown(0.f, 900.f, 5.f), 0);
	TestTrue(TEXT("The heal is written with its plus"), APTCombatTextActor::HealText(120).ToString().StartsWith(TEXT("+")) && APTCombatTextActor::HealText(120).ToString().Contains(TEXT("120")));
	TestEqual(TEXT("A normal hit writes its number"), APTCombatTextActor::MainText(12, EHitKind::Normal).ToString(), FText::AsNumber(12).ToString());
	TestTrue(TEXT("A strong hit marks its number"), APTCombatTextActor::MainText(58, EHitKind::Strong).ToString().Contains(TEXT("58")) && APTCombatTextActor::MainText(58, EHitKind::Strong).ToString().Contains(TEXT("!")));
	TestTrue(TEXT("Only strong and weak hits have a caption"), !APTCombatTextActor::CaptionKey(EHitKind::Strong).IsNone() && !APTCombatTextActor::CaptionKey(EHitKind::Weak).IsNone()
		&& APTCombatTextActor::CaptionKey(EHitKind::Normal).IsNone() && APTCombatTextActor::CaptionKey(EHitKind::Miss).IsNone() && APTCombatTextActor::CaptionKey(EHitKind::Immune).IsNone());
	for (const TCHAR* Key : { TEXT("Miss"), TEXT("Hit.Immune"), TEXT("Hit.Strong"), TEXT("Hit.Weak"), TEXT("Hit.StrongNumber") })
	{
		const FText Text = FText::FromStringTable(PTGameplayStringTables::Combat, Key);
		TestFalse(*FString::Printf(TEXT("%s has a text"), Key), Text.IsEmpty() || Text.ToString().Contains(TEXT("MISSING")));
	}
	return true;
}

#endif
