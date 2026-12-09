// Copyright TamerOnline. All Rights Reserved.

#include "Framework/PTPlayerController.h"
#include "Interaction/PTChestActor.h"
#include "Combat/PTCombatSettings.h"
#include "Interaction/PTInteractableComponent.h"
#include "Interaction/PTInteractionSettings.h"
#include "Interaction/PTNpcActor.h"
#include "Tests/PTTestWorld.h"
#include "PTGameplayTags.h"
#include "Components/StaticMeshComponent.h"
#include "Interaction/PTInteractionChecks.h"
#include "Targeting/PTFocusComponent.h"
#include "Targeting/PTFocusMath.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTFocusScoreTest, "PT.Gameplay.Focus.Score",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTFocusScoreTest::RunTest(const FString& Parameters)
{
	using PTFocusMath::Score;
	FPTFocusRules Rules;
	Rules.FrontConeHalfAngleDeg = 70.f;
	Rules.CloseRadius = 120.f;
	Rules.AnglePenalty = 1.f;
	Rules.SwitchMargin = 0.2f;
	const FVector Origin = FVector::ZeroVector;
	const FVector Forward = FVector::ForwardVector;
	constexpr float Range = 250.f;

	TestTrue(TEXT("Straight ahead scores its distance"), FMath::IsNearlyEqual(Score(Origin, Forward, FVector(200, 0, 0), Range, Rules), 200.f));
	TestTrue(TEXT("Beyond range can't be focused"), Score(Origin, Forward, FVector(300, 0, 0), Range, Rules) < 0.f);
	TestTrue(TEXT("Behind and far can't be focused"), Score(Origin, Forward, FVector(-200, 0, 0), Range, Rules) < 0.f);
	TestTrue(TEXT("Behind but close counts"), Score(Origin, Forward, FVector(-100, 0, 0), Range, Rules) >= 0.f);
	TestTrue(TEXT("Outside the cone (80 deg) and far can't be focused"), Score(Origin, Forward, FVector(35, 198, 0), Range, Rules) < 0.f);
	TestTrue(TEXT("In front beats the same distance to the side"),
		Score(Origin, Forward, FVector(200, 0, 0), Range, Rules) < Score(Origin, Forward, FVector(141, 141, 0), Range, Rules));
	TestTrue(TEXT("A candidate on another floor is out of range (3D distance)"), Score(Origin, Forward, FVector(100, 0, 400), Range, Rules) < 0.f);
	TestTrue(TEXT("On top of the trainer is fine"), FMath::IsNearlyZero(Score(Origin, Forward, FVector::ZeroVector, Range, Rules)));

	using PTFocusMath::ShouldSwitch;
	TestTrue(TEXT("No current focus: any valid best wins"), ShouldSwitch(-1.f, 180.f, 0.2f));
	TestFalse(TEXT("Slightly better doesn't steal the focus"), ShouldSwitch(100.f, 90.f, 0.2f));
	TestTrue(TEXT("Clearly better steals the focus"), ShouldSwitch(100.f, 70.f, 0.2f));
	TestTrue(TEXT("Current lost and nothing valid: clear it"), ShouldSwitch(-1.f, -1.f, 0.2f));
	TestFalse(TEXT("Current valid and nothing else: keep it"), ShouldSwitch(100.f, -1.f, 0.2f));

	using PTFocusMath::NextInCycle;
	const TArray<int32> Sorted = { 7, 3, 9 };
	TestEqual(TEXT("Cycle moves to the next"), NextInCycle(Sorted, 7), 1);
	TestEqual(TEXT("Cycle wraps around"), NextInCycle(Sorted, 9), 0);
	TestEqual(TEXT("Not in the list: start at the best"), NextInCycle(Sorted, 42), 0);
	TestEqual(TEXT("Empty list: none"), NextInCycle(TArray<int32>(), 1), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTInteractionServerChecksTest, "PT.Gameplay.Interaction.ServerChecks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTInteractionServerChecksTest::RunTest(const FString& Parameters)
{
	using PTInteraction::CheckRequest;
	FPTInteractRequest Good;
	Good.bTargetExists = true;
	Good.bHasPawn = true;
	Good.bHasHandler = true;
	Good.bEnabled = true;
	Good.Distance = 200.f;
	Good.Range = 250.f;
	Good.Tolerance = 75.f;
	Good.bNeedsLineOfSight = true;
	Good.bHasLineOfSight = true;
	TestTrue(TEXT("In range and in sight is Ok"), CheckRequest(Good) == EPTInteractCheck::Ok);

	FPTInteractRequest Edge = Good;
	Edge.Distance = 320.f;
	TestTrue(TEXT("Past the range but inside the latency tolerance is Ok"), CheckRequest(Edge) == EPTInteractCheck::Ok);

	FPTInteractRequest Far = Good;
	Far.Distance = 3400.f;
	TestTrue(TEXT("Across the map is Invalid (out of range)"), CheckRequest(Far) == EPTInteractCheck::InvalidOutOfRange);

	FPTInteractRequest Dead = Far;
	Dead.bTrainerDead = true;
	TestTrue(TEXT("A dead trainer is an honest drop, checked before range"), CheckRequest(Dead) == EPTInteractCheck::DropDead);

	FPTInteractRequest Gone = Good;
	Gone.bTargetExists = false;
	TestTrue(TEXT("A target that is gone is an honest drop"), CheckRequest(Gone) == EPTInteractCheck::DropNoTarget);

	FPTInteractRequest NoPawn = Good;
	NoPawn.bHasPawn = false;
	TestTrue(TEXT("No body right now is an honest drop"), CheckRequest(NoPawn) == EPTInteractCheck::DropNoPawn);

	FPTInteractRequest NoHandler = Good;
	NoHandler.bHasHandler = false;
	TestTrue(TEXT("No handler is Invalid"), CheckRequest(NoHandler) == EPTInteractCheck::InvalidNotInteractable);

	FPTInteractRequest Disabled = Good;
	Disabled.bEnabled = false;
	TestTrue(TEXT("Disabled is Invalid"), CheckRequest(Disabled) == EPTInteractCheck::InvalidDisabled);

	FPTInteractRequest Blocked = Good;
	Blocked.bHasLineOfSight = false;
	TestTrue(TEXT("A wall in between is dropped, not Invalid"), CheckRequest(Blocked) == EPTInteractCheck::BlockedLineOfSight);

	FPTInteractRequest NoSightNeeded = Blocked;
	NoSightNeeded.bNeedsLineOfSight = false;
	TestTrue(TEXT("Line of sight is ignored when not required"), CheckRequest(NoSightNeeded) == EPTInteractCheck::Ok);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTChestOncePerCharacterTest, "PT.Gameplay.Interaction.ChestOncePerCharacter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTChestOncePerCharacterTest::RunTest(const FString& Parameters)
{
	FPTOncePerCharacter Chest;
	TestTrue(TEXT("Character A opens it"), Chest.TryUse(TEXT("A")));
	TestFalse(TEXT("Character A can't open it again"), Chest.TryUse(TEXT("A")));
	TestTrue(TEXT("Character B still can"), Chest.TryUse(TEXT("B")));
	TestTrue(TEXT("A is remembered"), Chest.HasUsed(TEXT("A")));
	TestFalse(TEXT("C isn't"), Chest.HasUsed(TEXT("C")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTInteractionDefaultsTest, "PT.Gameplay.Interaction.Defaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTInteractionDefaultsTest::RunTest(const FString& Parameters)
{
	// The focus is local to the player's machine: on the controller, never replicated, and without a tick.
	const UPTFocusComponent* Focus = GetDefault<APTPlayerController>()->GetFocus();
	if (TestNotNull(TEXT("Controller has a Focus component"), Focus))
	{
		TestFalse(TEXT("Focus is not replicated"), Focus->GetIsReplicated());
		TestFalse(TEXT("Focus doesn't tick (timer)"), Focus->PrimaryComponentTick.bCanEverTick);
	}
	TestFalse(TEXT("The test chest doesn't replicate (static map actor)"), GetDefault<APTChestActor>()->GetIsReplicated());
	return true;
}

/**
 * M2 S4c (ADR-014): the highlight of a usable object is a CPD float on every mesh of its owner (the material turns it
 * into a rim), switched on and off locally; and the test NPC talks.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTInteractionHighlightTest, "PT.Gameplay.Interaction.Highlight",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTInteractionHighlightTest::RunTest(const FString& Parameters)
{
	FPTTestWorld TestWorld;
	APTNpcActor* Npc = TestWorld.World->SpawnActor<APTNpcActor>();
	UPTInteractableComponent* Interactable = Npc ? Npc->FindComponentByClass<UPTInteractableComponent>() : nullptr;
	if (!TestNotNull(TEXT("NPC with an interactable"), Interactable))
	{
		return false;
	}
	TArray<UStaticMeshComponent*> Meshes;
	Npc->GetComponents(Meshes);
	TestEqual(TEXT("The NPC has a body, a head and a place for a local model"), Meshes.Num(), 3);
	TestTrue(TEXT("The NPC talks"), Interactable->GetInteractionType() == PTTags::Interaction_Talk);
	TestFalse(TEXT("The phrase has a default"), Npc->GetPhrase().IsEmpty());

	auto LitCount = [&Meshes]()
	{
		int32 Lit = 0;
		for (const UStaticMeshComponent* Mesh : Meshes)
		{
			const TArray<float>& Data = Mesh->GetCustomPrimitiveData().Data;
			Lit += Data.IsValidIndex(PTInteraction::HighlightCpdIndex) && Data[PTInteraction::HighlightCpdIndex] > 0.5f ? 1 : 0;
		}
		return Lit;
	};
	TestEqual(TEXT("Unlit at first"), LitCount(), 0);
	Interactable->ApplyHighlight(true, false);
	TestTrue(TEXT("Lit: the component says so"), Interactable->IsHighlighted());
	TestEqual(TEXT("Lit (rim mode): every mesh carries CPD Highlight = 1"), LitCount(), Meshes.Num());
	Interactable->ApplyHighlight(false, false);
	TestEqual(TEXT("Unlit again"), LitCount(), 0);

	// ADR-020: the outline mode writes Custom Depth/Stencil instead of the CPD rim; unlit clears both.
	auto OutlinedCount = [&Meshes]()
	{
		int32 Outlined = 0;
		for (const UStaticMeshComponent* Mesh : Meshes)
		{
			Outlined += Mesh->bRenderCustomDepth && Mesh->CustomDepthStencilValue == GetDefault<UPTInteractionSettings>()->OutlineStencilValue ? 1 : 0;
		}
		return Outlined;
	};
	Interactable->ApplyHighlight(true, true);
	TestEqual(TEXT("Outline: every mesh writes the stencil"), OutlinedCount(), Meshes.Num());
	TestEqual(TEXT("Outline: no CPD rim at the same time"), LitCount(), 0);
	Interactable->ApplyHighlight(true, false);
	TestEqual(TEXT("Rim: no stencil"), OutlinedCount(), 0);
	TestEqual(TEXT("Rim: CPD lit"), LitCount(), Meshes.Num());
	Interactable->ApplyHighlight(false, true);
	TestEqual(TEXT("Off: nothing"), OutlinedCount() + LitCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTFaceButtonTest, "PT.Gameplay.Interaction.FaceButton",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTFaceButtonTest::RunTest(const FString& Parameters)
{
	// The gamepad's A (the user's rule of 2026-10-13): interact when something usable is in front and no fight is on.
	using C = APTPlayerController;
	const int32 A = GetDefault<UPTInteractionSettings>()->GamepadInteractSkillSlot;
	TestTrue(TEXT("The project names a slot for the contextual button"), A >= 0);
	TestTrue(TEXT("Something usable in front, out of combat: A interacts"), C::ShouldFaceButtonInteract(true, A, A, true, false));
	TestFalse(TEXT("In combat A is its move"), C::ShouldFaceButtonInteract(true, A, A, true, true));
	TestFalse(TEXT("Nothing usable: A is its move"), C::ShouldFaceButtonInteract(true, A, A, false, false));
	TestFalse(TEXT("The other face buttons are always moves"), C::ShouldFaceButtonInteract(true, A + 1, A, true, false));
	TestFalse(TEXT("The keyboard's number key is always the move"), C::ShouldFaceButtonInteract(false, A, A, true, false));
	TestFalse(TEXT("-1 turns the rule off"), C::ShouldFaceButtonInteract(true, -1, -1, true, false));
	TestEqual(TEXT("The contextual button is the one of move 1 (the A of the gamepad, the layout of 2026-10-14)"), A, 0);

	// A connection that ends in combat leaves the body in the world for a while.
	TestTrue(TEXT("In combat: the body lingers"), C::ShouldLingerOnLogout(true, false, 10.f));
	TestFalse(TEXT("Out of combat: it leaves at once"), C::ShouldLingerOnLogout(false, false, 10.f));
	TestFalse(TEXT("A dead trainer leaves at once"), C::ShouldLingerOnLogout(true, true, 10.f));
	TestFalse(TEXT("0 seconds turns it off"), C::ShouldLingerOnLogout(true, false, 0.f));
	TestTrue(TEXT("The project keeps a body a few seconds"), GetDefault<UPTCombatSettings>()->CombatLogoutLingerSeconds > 0.f);
	TestTrue(TEXT("Two characters never share the tag of a body left behind"), C::MakeLingerTag(FGuid(1, 2, 3, 4)) != C::MakeLingerTag(FGuid(1, 2, 3, 5)));
	TestEqual(TEXT("The record a character keeps of a chest names the map and the chest"), APTChestActor::MakeRecordId(TEXT("L_Dev"), TEXT("Chest_Test")), FName(TEXT("chest.L_Dev.Chest_Test")));
	return true;
}

#endif
