// Copyright TamerOnline. All Rights Reserved.

#include "World/PTFieldObstacle.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Framework/PTPlayerState.h"
#include "Interaction/PTInteractableComponent.h"
#include "Interaction/PTInteractionSettings.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

bool PTFieldObstacle::Clears(EPTCapabilityCheck Check)
{
	return Check == EPTCapabilityCheck::Allowed;
}

FString PTFieldObstacle::NeedsKey(const FGameplayTag& Capability)
{
	FString Name = Capability.ToString();
	Name.RemoveFromStart(TEXT("Capability."));
	return TEXT("Obstacle.Needs.") + Name;
}

APTFieldObstacle::APTFieldObstacle()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	// Few, and they change the way for everyone (collision): known on every machine, never culled by distance.
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(1.f);
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// A plain shape until the map script gives it its look (a stump, a boulder).
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetRootComponent());
	if (Cube.Succeeded())
	{
		Body->SetStaticMesh(Cube.Object);
	}
	Body->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	Body->SetRelativeScale3D(FVector(1.2f, 1.2f, 1.2f));

	Interactable = CreateDefaultSubobject<UPTInteractableComponent>(TEXT("Interactable"));
	Interactable->SetupAttachment(GetRootComponent());
	Interactable->SetRelativeLocation(FVector(0.f, 0.f, 90.f));
	Interactable->SetInteractionType(PTTags::Interaction_Open);
}

void APTFieldObstacle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APTFieldObstacle, bCleared);
	DOREPLIFETIME_CONDITION(APTFieldObstacle, RequiredCapability, COND_InitialOnly);
}

EPTInteractionOutcome APTFieldObstacle::ServerInteract(APlayerController& Player, UPTInteractableComponent& InInteractable)
{
	if (bCleared)
	{
		return EPTInteractionOutcome::AlreadyUsed;
	}
	const APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	const UPTZoneSubsystem* Zones = UPTZoneSubsystem::Get(this);
	if (!Team || !Catalog || !Player.GetPawn() || !PTCapabilities::GetAll().HasTagExact(RequiredCapability))
	{
		return EPTInteractionOutcome::NotAvailable;
	}
	// The one question every field capability asks (F12). The team's species are in memory while it plays; one that is
	// not yet is an honest "not now" (the next try finds it).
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
	const FPTCreatureInstance* With = PTCapabilities::FindCreatureWith(Records, RequiredCapability, PS->GetTrainerLevel(),
		[Catalog](int32 SpeciesId) { return Catalog->FindLoadedSpecies(SpeciesId); });
	const FPTZoneRules Rules = Zones ? Zones->GetRulesAt(Player.GetPawn()->GetActorLocation()) : FPTZoneRules();
	const EPTCapabilityCheck Check = PTCapabilities::Check(RequiredCapability, With != nullptr, Rules, /*bHasVip*/ false);
	if (!PTFieldObstacle::Clears(Check))
	{
		UE_LOG(LogPTGameplay, Verbose, TEXT("%s: %s can't clear it (%s)"), *GetName(), *PS->GetPlayerName(), PTCapabilities::LexToString(Check));
		return EPTInteractionOutcome::NotAvailable;
	}
	SetCleared(true);
	GetWorldTimerManager().SetTimer(ReturnTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { SetCleared(false); }),
		FMath::Max(GetDefault<UPTInteractionSettings>()->FieldObstacleReturnSeconds, 1.f), false);
	UE_LOG(LogPTGameplay, Log, TEXT("%s cleared by %s (%s, %s)"), *GetName(), *PS->GetPlayerName(), *RequiredCapability.ToString(), *With->Describe());
	return EPTInteractionOutcome::Done;
}

bool APTFieldObstacle::IsInteractableFor(const APlayerController& Player, const UPTInteractableComponent& InInteractable) const
{
	return !bCleared;
}

FText APTFieldObstacle::GetResultMessage(const UPTInteractableComponent& InInteractable, EPTInteractionOutcome Outcome) const
{
	if (Outcome == EPTInteractionOutcome::NotAvailable)
	{
		return FText::FromStringTable(PTGameplayStringTables::World, PTFieldObstacle::NeedsKey(RequiredCapability));
	}
	return Outcome == EPTInteractionOutcome::Done ? FText::GetEmpty() : IPTInteractionHandler::GetResultMessage(InInteractable, Outcome);
}

void APTFieldObstacle::SetCleared(bool bNewCleared)
{
	bCleared = bNewCleared;
	OnRep_Cleared(); // the server (and a listen server's player) sees it too
	ForceNetUpdate();
}

void APTFieldObstacle::OnRep_Cleared()
{
	// Gone for everyone while cleared: no shape, no block, no prompt.
	Body->SetVisibility(!bCleared);
	Body->SetCollisionEnabled(bCleared ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	Interactable->SetComponentTickEnabled(false);
}
