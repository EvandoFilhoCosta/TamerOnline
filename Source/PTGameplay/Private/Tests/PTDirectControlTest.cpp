// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTPartnerAIController.h"
#include "Framework/PTPlayerController.h"
#include "Misc/AutomationTest.h"
#include "PTTestWorld.h"
#include "Characters/PTTrainerCharacter.h"
#include "Characters/PTCreatureCharacter.h"
#include "Framework/PTPlayerState.h"
#include "Combat/PTHostility.h"
#include "Combat/PTKillCredit.h"
#include "Creatures/PTPartner.h"
#include "GameFramework/CharacterMovementComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTDirectControlTest, "PT.Gameplay.DirectControl.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTDirectControlTest::RunTest(const FString& Parameters)
{
	using C = APTPlayerController;
	const FVector North(1.0, 0.0, 0.0);
	const FVector East(0.0, 1.0, 0.0);
	const FVector Zero = FVector::ZeroVector;
	// What the client tells the server while it steers.
	TestTrue(TEXT("Starting to walk is told at once"), C::ShouldSendDirectMove(Zero, North, 0.f, 8.f, 0.2f));
	TestTrue(TEXT("Stopping is told at once"), C::ShouldSendDirectMove(North, Zero, 0.f, 8.f, 0.2f));
	TestFalse(TEXT("Standing still says nothing"), C::ShouldSendDirectMove(Zero, Zero, 99.f, 8.f, 0.2f));
	TestFalse(TEXT("The same direction, a moment later, is not repeated yet"), C::ShouldSendDirectMove(North, North, 0.05f, 8.f, 0.2f));
	TestTrue(TEXT("...but it is repeated after a while (the server forgets an old one)"), C::ShouldSendDirectMove(North, North, 0.25f, 8.f, 0.2f));
	TestTrue(TEXT("A turn is told at once"), C::ShouldSendDirectMove(North, East, 0.01f, 8.f, 0.2f));
	const FVector Slight = FVector(1.0, 0.05, 0.0).GetSafeNormal();
	TestFalse(TEXT("A turn smaller than the step is not"), C::ShouldSendDirectMove(North, Slight, 0.01f, 8.f, 0.2f));

	// Where the server sends the creature.
	const FVector From(100.0, 200.0, 50.0);
	TestEqual(TEXT("A step ahead, on the floor's plane"), APTPartnerAIController::LeadGoal(From, North, 400.f), FVector(500.0, 200.0, 50.0));
	TestEqual(TEXT("A direction with height is flattened"), APTPartnerAIController::LeadGoal(From, FVector(0.0, 1.0, 5.0), 400.f), FVector(100.0, 600.0, 50.0));
	TestEqual(TEXT("No direction: it stays"), APTPartnerAIController::LeadGoal(From, Zero, 400.f), From);
	TestEqual(TEXT("A longer vector walks no farther (only the direction counts)"), APTPartnerAIController::LeadGoal(From, North * 30.0, 400.f), FVector(500.0, 200.0, 50.0));
	// The dodge.
	using B = APTPartnerAIController;
	TestTrue(TEXT("A led creature dodges"), B::CanDodge(true, false, false, 10.0, 0.0, 2.5f));
	TestFalse(TEXT("...not while the dodge recharges"), B::CanDodge(true, false, false, 10.0, 8.0, 2.5f));
	TestTrue(TEXT("...again once it has"), B::CanDodge(true, false, false, 10.6, 8.0, 2.5f));
	TestFalse(TEXT("A creature that follows its trainer has no dodge"), B::CanDodge(false, false, false, 10.0, 0.0, 2.5f));
	TestFalse(TEXT("A fainted one neither"), B::CanDodge(true, true, false, 10.0, 0.0, 2.5f));
	TestFalse(TEXT("Asleep or frozen, it stays"), B::CanDodge(true, false, true, 10.0, 0.0, 2.5f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTDirectControlPossessionTest, "PT.Gameplay.DirectControl.Possession",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPTDirectControlPossessionTest::RunTest(const FString& Parameters)
{
	FPTTestWorld TestWorld;
	APTPlayerController* Player = TestWorld.World->SpawnActor<APTPlayerController>();
	FActorSpawnParameters StateParams;
	StateParams.Owner = Player;
	APTPlayerState* State = TestWorld.World->SpawnActor<APTPlayerState>(StateParams);
	Player->SetPlayerState(State);
	APTTrainerCharacter* Trainer = TestWorld.World->SpawnActor<APTTrainerCharacter>();
	Player->Possess(Trainer);
	// Deferred: no data/catalog loading is needed to test real engine possession.
	APTCreatureCharacter* Creature = TestWorld.World->SpawnActorDeferred<APTCreatureCharacter>(APTCreatureCharacter::StaticClass(), FTransform::Identity);
	Creature->SetPartnerOf(Player);
	APTPartnerAIController* Brain = TestWorld.World->SpawnActor<APTPartnerAIController>();
	Brain->Possess(Creature);
	State->SetActivePartner(Creature);
	UAbilitySystemComponent* TrainerASC = Trainer->GetAbilitySystemComponent();
	UAbilitySystemComponent* CreatureASC = Creature->FindComponentByClass<UAbilitySystemComponent>();
	CreatureASC->InitAbilityActorInfo(Creature, Creature);
	TestEqual(TEXT("Before: player possesses trainer"), Player->GetPawn().Get(), static_cast<APawn*>(Trainer));
	TestEqual(TEXT("Before: AI possesses creature"), Brain->GetPawn().Get(), static_cast<APawn*>(Creature));
	for (int32 Cycle = 0; Cycle < 2; ++Cycle)
	{
		TestTrue(TEXT("Enter"), Player->SetDirectControl(true));
		TestTrue(TEXT("Repeated enter"), Player->SetDirectControl(true));
		TestEqual(TEXT("During: player possesses creature"), Player->GetPawn().Get(), static_cast<APawn*>(Creature));
		TestNull(TEXT("During: AI has relinquished movement"), Brain->GetPawn());
		TestEqual(TEXT("During: AI still handles creature commands"), Brain->GetCommandBody(), static_cast<APawn*>(Creature));
		TestEqual(TEXT("Passenger"), Trainer->GetRidden(), Creature);
		TestEqual(TEXT("Attached"), Trainer->GetAttachParentActor(), static_cast<AActor*>(Creature));
		TestTrue(TEXT("Hidden"), Trainer->IsHidden());
		TestFalse(TEXT("No passenger collision"), Trainer->GetActorEnableCollision());
		TestEqual(TEXT("Trainer lookup never returns creature"), Creature->GetPartnerTrainer(), static_cast<APawn*>(Trainer));
		TestEqual(TEXT("Owner preserved"), Creature->GetOwner(), static_cast<AActor*>(Player));
		TestNull(TEXT("Creature is not trainer identity"), Creature->GetPlayerState());
		TestEqual(TEXT("Trainer keeps PlayerState"), Trainer->GetPlayerState(), static_cast<APlayerState*>(State));
		TestEqual(TEXT("PlayerState keeps trainer body"), State->GetPawn(), static_cast<APawn*>(Trainer));
		TestEqual(TEXT("Trainer ASC unchanged"), Trainer->GetAbilitySystemComponent(), TrainerASC);
		TestEqual(TEXT("Trainer remains ASC avatar"), TrainerASC->GetAvatarActor(), static_cast<AActor*>(Trainer));
		TestEqual(TEXT("Creature ASC unchanged"), Creature->FindComponentByClass<UAbilitySystemComponent>(), CreatureASC);
		TestEqual(TEXT("Hostility owner unchanged"), UPTHostility::GetInfo(Creature).Side, static_cast<const UObject*>(State));
		UPTKillCreditSubsystem* Credit = TestWorld.World->GetSubsystem<UPTKillCreditSubsystem>();
		AActor* Victim = TestWorld.World->SpawnActor<AActor>();
		Credit->Record(Victim, Creature, 10.f);
		TestEqual(TEXT("Kill credit still belongs to trainer"), Credit->GetOwner(Victim), static_cast<APlayerState*>(State));
		TestTrue(TEXT("Exit"), Player->SetDirectControl(false));
		TestTrue(TEXT("Repeated exit"), Player->SetDirectControl(false));
		TestEqual(TEXT("After: player possesses trainer"), Player->GetPawn().Get(), static_cast<APawn*>(Trainer));
		TestEqual(TEXT("After: same AI possesses creature"), Creature->GetController(), static_cast<AController*>(Brain));
		TestFalse(TEXT("AI resumes follow mode"), Brain->IsLed());
		TestNull(TEXT("Detached"), Trainer->GetAttachParentActor());
		TestFalse(TEXT("Visible"), Trainer->IsHidden());
		TestTrue(TEXT("Collision restored"), Trainer->GetActorEnableCollision());
		TestNull(TEXT("No steering after exit"), Player->GetSteeredCreature());
		TestEqual(TEXT("After: owner preserved"), Creature->GetOwner(), static_cast<AActor*>(Player));
	}
	// Recall is the shared swap/faint path: it must return the trainer before destroying its creature.
	Player->SetDirectControl(true);
	TestTrue(TEXT("Recall"), PTPartner::Recall(*State));
	TestEqual(TEXT("Recall returns trainer"), Player->GetPawn().Get(), static_cast<APawn*>(Trainer));
	TestNull(TEXT("Recall clears passenger"), Trainer->GetRidden());
	TestTrue(TEXT("Swap keeps direct-control wish"), Player->WantsDirectControl());
	Player->SetDirectControl(false);
	TestFalse(TEXT("Explicit exit clears wish"), Player->WantsDirectControl());
	return true;
}

#endif
