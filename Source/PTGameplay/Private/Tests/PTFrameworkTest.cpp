// Copyright TamerOnline. All Rights Reserved.

#include "Framework/PTPlayerController.h"
#include "Misc/AutomationTest.h"

#include "Framework/PTGameMode.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTRespawnCenterTest, "PT.Gameplay.Framework.RespawnCenter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTRespawnCenterTest::RunTest(const FString& Parameters)
{
	using G = APTGameMode;
	const FName Town = G::MakeCenterFlag(TEXT("L_Starter"), TEXT("Npc_Healer"));
	TestEqual(TEXT("The flag names the map and the healer"), Town, FName(TEXT("center.L_Starter.Npc_Healer")));
	TSet<FName> Flags = { FName(TEXT("starter")), FName(TEXT("rival_7")) };
	TestTrue(TEXT("A character never healed has no place"), G::FindCenterActor(Flags, TEXT("L_Starter")).IsNone());
	Flags = G::WithCenter(Flags, Town);
	TestEqual(TEXT("Healed in town: it comes back there"), G::FindCenterActor(Flags, TEXT("L_Starter")), FName(TEXT("Npc_Healer")));
	TestTrue(TEXT("...but not on another map"), G::FindCenterActor(Flags, TEXT("L_Dev")).IsNone());
	TestTrue(TEXT("A map whose name only starts the same is another map"), G::FindCenterActor(Flags, TEXT("L_Start")).IsNone());
	Flags = G::WithCenter(Flags, G::MakeCenterFlag(TEXT("L_Dev"), TEXT("Npc_TestHealer")));
	TestTrue(TEXT("Healed somewhere else: the old place is forgotten"), G::FindCenterActor(Flags, TEXT("L_Starter")).IsNone());
	TestEqual(TEXT("...and the new one counts"), G::FindCenterActor(Flags, TEXT("L_Dev")), FName(TEXT("Npc_TestHealer")));
	TestTrue(TEXT("The other flags stay"), Flags.Contains(FName(TEXT("starter"))) && Flags.Contains(FName(TEXT("rival_7"))) && Flags.Num() == 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPlayerControllerTicksTest, "PT.Gameplay.Framework.PlayerControllerTicks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTPlayerControllerTicksTest::RunTest(const FString& Parameters)
{
	// The engine processes input and retries ClientRestart from PlayerTick; turning tick off breaks both.
	const APTPlayerController* Defaults = GetDefault<APTPlayerController>();
	TestTrue(TEXT("APTPlayerController can tick"), Defaults->PrimaryActorTick.bCanEverTick);
	TestTrue(TEXT("APTPlayerController starts with tick enabled"), Defaults->PrimaryActorTick.bStartWithTickEnabled);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPanelRulesTest, "PT.Gameplay.Panels.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTPanelRulesTest::RunTest(const FString& Parameters)
{
	const FName Side(TEXT("Side"));
	const FName Full(TEXT("Full"));
	TestTrue(TEXT("Side replaces Side"), APTPlayerController::ShouldClosePanel(Side, Side));
	TestTrue(TEXT("Full replaces Side"), APTPlayerController::ShouldClosePanel(Side, Full));
	TestTrue(TEXT("Side replaces Full"), APTPlayerController::ShouldClosePanel(Full, Side));
	TestTrue(TEXT("Full replaces Full"), APTPlayerController::ShouldClosePanel(Full, Full));
	TestFalse(TEXT("Unknown groups do not replace one another"), APTPlayerController::ShouldClosePanel(TEXT("Other"), TEXT("Other")));
	TestTrue(TEXT("Esc opens Start when no panel is open"), APTPlayerController::ShouldOpenMenu(false));
	TestFalse(TEXT("Esc does not open Start while closing a panel"), APTPlayerController::ShouldOpenMenu(true));
	return true;
}

#endif
