// Copyright TamerOnline. All Rights Reserved.

#include "World/PTHeadbutt.h"
#include "Characters/PTCreatureCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTPartner.h"
#include "Engine/StaticMesh.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Interaction/PTInteractableComponent.h"
#include "Net/UnrealNetwork.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "Spawning/PTEncounter.h"
#include "Spawning/PTSpawnTable.h"
#include "Systems/PTRandomSubsystem.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "World/PTCapabilities.h"

EPTHeadbuttCheck PTHeadbutt::Decide(bool bResting, bool bCapabilityAllowed)
{
	if (bResting)
	{
		return EPTHeadbuttCheck::Resting;
	}
	return bCapabilityAllowed ? EPTHeadbuttCheck::Shake : EPTHeadbuttCheck::NeedCapability;
}

APTHeadbuttTree::APTHeadbuttTree()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true; // few, and everyone near sees it shake
	SetNetUpdateFrequency(1.f);
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	Tree = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Tree"));
	Tree->SetupAttachment(GetRootComponent());
	if (Cone.Succeeded())
	{
		Tree->SetStaticMesh(Cone.Object);
		Tree->SetRelativeLocation(FVector(0.f, 0.f, 150.f));
		Tree->SetRelativeScale3D(FVector(1.8f, 1.8f, 3.f));
	}

	Interactable = CreateDefaultSubobject<UPTInteractableComponent>(TEXT("Interactable"));
	Interactable->SetupAttachment(GetRootComponent());
	Interactable->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
	Interactable->SetInteractionType(PTTags::Interaction_Shake);
}

void APTHeadbuttTree::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (TreeMesh)
	{
		Tree->SetStaticMesh(TreeMesh);
		Tree->SetRelativeLocation(FVector::ZeroVector);
		Tree->SetRelativeScale3D(FVector(TreeScale));
	}
	TreeRotation = Tree->GetRelativeRotation();
}

void APTHeadbuttTree::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APTHeadbuttTree, ShakeCount);
	DOREPLIFETIME(APTHeadbuttTree, bResting);
}

EPTInteractionOutcome APTHeadbuttTree::ServerInteract(APlayerController& Player, UPTInteractableComponent& InInteractable)
{
	APTPlayerController* Controller = Cast<APTPlayerController>(&Player);
	const APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	if (!Controller || !Team || !Catalog || !Player.GetPawn())
	{
		return EPTInteractionOutcome::NotAvailable;
	}
	// The one question every field capability asks (F12); a species not in memory yet is an honest "not now".
	const TArray<FPTCreatureInstance> Records = Team->GetRecords();
	TArray<int32> Missing;
	for (const FPTCreatureInstance& Record : Records)
	{
		if (!Catalog->FindLoadedSpecies(Record.SpeciesId))
		{
			Missing.AddUnique(Record.SpeciesId);
		}
	}
	if (!Missing.IsEmpty())
	{
		Catalog->RequestSpecies(Missing, []() {});
		return EPTInteractionOutcome::NotAvailable;
	}
	const FPTCreatureInstance* With = PTCapabilities::FindCreatureWith(Records, PTTags::Capability_Headbutt, PS->GetTrainerLevel(),
		[Catalog](int32 SpeciesId) { return Catalog->FindLoadedSpecies(SpeciesId); });
	const UPTZoneSubsystem* Zones = UPTZoneSubsystem::Get(this);
	const FPTZoneRules Rules = Zones ? Zones->GetRulesAt(Player.GetPawn()->GetActorLocation()) : FPTZoneRules();
	const bool bAllowed = PTCapabilities::Check(PTTags::Capability_Headbutt, With != nullptr, Rules, /*bHasVip*/ false) == EPTCapabilityCheck::Allowed;
	switch (PTHeadbutt::Decide(bResting, bAllowed))
	{
	case EPTHeadbuttCheck::Resting:
		return EPTInteractionOutcome::AlreadyUsed;
	case EPTHeadbuttCheck::NeedCapability:
		return EPTInteractionOutcome::NotAvailable;
	default:
		break;
	}
	const UPTHeadbuttSettings* Settings = GetDefault<UPTHeadbuttSettings>();
	++ShakeCount;
	bResting = true;
	OnRep_ShakeCount();
	ForceNetUpdate();
	GetWorldTimerManager().SetTimer(RestTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { bResting = false; ForceNetUpdate(); }),
		Settings->RestSeconds, false);
	UPTRandomSubsystem* Random = UPTRandomSubsystem::Get(this);
	const bool bFalls = Random && Random->RollChance(TEXT("Headbutt.Encounter"), Settings->EncounterChance, GetName());
	UE_LOG(LogPTGameplay, Log, TEXT("%s shaken by %s (%s): %s"), *GetName(), *PS->GetPlayerName(), *With->Describe(), bFalls ? TEXT("a creature falls") : TEXT("nothing"));
	if (!bFalls)
	{
		Controller->ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::HeadbuttNothing));
		return EPTInteractionOutcome::Done;
	}
	Controller->ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::HeadbuttFell));
	// Beside the trunk, between it and the trainer, facing the trainer.
	const FVector ToTrainer = (Player.GetPawn()->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	const FVector Land = GetActorLocation() + ToTrainer * Settings->FallDistance + FVector(0.f, 0.f, 100.f);
	PTEncounter::Spawn(this, Table, Land, ToTrainer.Rotation(), TEXT("Headbutt"), [](APTCreatureCharacter*) {});
	return EPTInteractionOutcome::Done;
}

bool APTHeadbuttTree::IsInteractableFor(const APlayerController& Player, const UPTInteractableComponent& InInteractable) const
{
	return !bResting;
}

FText APTHeadbuttTree::GetResultMessage(const UPTInteractableComponent& InInteractable, EPTInteractionOutcome Outcome) const
{
	if (Outcome == EPTInteractionOutcome::NotAvailable)
	{
		return FText::FromStringTable(PTGameplayStringTables::World, TEXT("Obstacle.Needs.Headbutt"));
	}
	return Outcome == EPTInteractionOutcome::Done ? FText::GetEmpty() : IPTInteractionHandler::GetResultMessage(InInteractable, Outcome);
}

void APTHeadbuttTree::OnRep_ShakeCount()
{
	// A short sway, local and cosmetic (timers, no tick).
	ShakeFrame = 0;
	GetWorldTimerManager().SetTimer(ShakeTimer, this, &ThisClass::ShakeStep, 0.05f, true);
}

void APTHeadbuttTree::ShakeStep()
{
	constexpr int32 Frames = 12;
	if (++ShakeFrame >= Frames)
	{
		Tree->SetRelativeRotation(TreeRotation);
		GetWorldTimerManager().ClearTimer(ShakeTimer);
		return;
	}
	const float Fade = 1.f - static_cast<float>(ShakeFrame) / Frames;
	const float Angle = FMath::Sin(ShakeFrame * 1.9f) * 4.f * Fade;
	Tree->SetRelativeRotation(TreeRotation + FRotator(Angle, 0.f, Angle * 0.6f));
}
