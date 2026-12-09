// Copyright TamerOnline. All Rights Reserved.

#include "World/PTFishing.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTCombatLibrary.h"
#include "Components/StaticMeshComponent.h"
#include "Creatures/PTPartner.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Interaction/PTInteractableComponent.h"
#include "Items/PTInventoryComponent.h"
#include "Net/UnrealNetwork.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "Spawning/PTEncounter.h"
#include "Spawning/PTSpawnTable.h"
#include "Systems/PTRandomSubsystem.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

EPTFishPress PTFishing::Judge(double Now, double BiteAt, float WindowSeconds)
{
	if (BiteAt < 0.0 || Now < BiteAt)
	{
		return EPTFishPress::TooEarly;
	}
	return Now - BiteAt <= WindowSeconds ? EPTFishPress::Caught : EPTFishPress::TooLate;
}

APTFishingSpot::APTFishingSpot()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true; // few, and the float is seen by whoever is near (as the field obstacles)
	SetNetUpdateFrequency(2.f);
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Marker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Marker"));
	Marker->SetupAttachment(GetRootComponent());
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (Cylinder.Succeeded())
	{
		Marker->SetStaticMesh(Cylinder.Object);
		Marker->SetRelativeScale3D(FVector(1.4f, 1.4f, 0.02f));
	}
	Float = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Float"));
	Float->SetupAttachment(GetRootComponent());
	Float->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Float->SetVisibility(false);
	if (Sphere.Succeeded())
	{
		Float->SetStaticMesh(Sphere.Object);
		Float->SetRelativeScale3D(FVector(0.12f));
	}

	Interactable = CreateDefaultSubobject<UPTInteractableComponent>(TEXT("Interactable"));
	Interactable->SetupAttachment(GetRootComponent());
	Interactable->SetInteractionType(PTTags::Interaction_Fish);
	Interactable->SetRange(GetDefault<UPTFishingSettings>()->Range);
	Interactable->SetRequiresLineOfSight(false); // the water's edge (reeds, a low bank) may hide the surface
}

void APTFishingSpot::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (MarkerMesh)
	{
		Marker->SetStaticMesh(MarkerMesh);
		Marker->SetRelativeScale3D(FVector::OneVector);
	}
	if (FloatMesh)
	{
		Float->SetStaticMesh(FloatMesh);
		Float->SetRelativeScale3D(FVector::OneVector);
	}
}

void APTFishingSpot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APTFishingSpot, LineState);
}

EPTInteractionOutcome APTFishingSpot::ServerInteract(APlayerController& Player, UPTInteractableComponent& InInteractable)
{
	APTPlayerController* Controller = Cast<APTPlayerController>(&Player);
	const UPTFishingSettings* Settings = GetDefault<UPTFishingSettings>();
	if (!Controller)
	{
		return EPTInteractionOutcome::NotAvailable;
	}
	// The same button again, during the player's own session: the reel.
	if (Fisher.Get() == Controller)
	{
		const EPTFishPress Press = PTFishing::Judge(GetWorld()->GetTimeSeconds(), BiteAt, Settings->ReactSeconds + Settings->LatencyGraceSeconds);
		if (Press != EPTFishPress::Caught)
		{
			EndSession(static_cast<uint8>(EPTPartnerNotice::FishEscaped));
			return EPTInteractionOutcome::Done;
		}
		const FVector Land = GetLandPoint() + FVector(0.f, 0.f, 100.f);
		const FRotator Facing = (Player.GetPawn() ? (Player.GetPawn()->GetActorLocation() - Land) : FVector::ForwardVector).GetSafeNormal2D().Rotation();
		EndSession(static_cast<uint8>(EPTPartnerNotice::FishCaught));
		UE_LOG(LogPTGameplay, Log, TEXT("%s: %s reeled in"), *GetName(), *GetNameSafe(Player.PlayerState));
		PTEncounter::Spawn(this, Table, Land, Facing, TEXT("Fishing"), [](APTCreatureCharacter*) {});
		return EPTInteractionOutcome::Done;
	}
	if (Fisher.IsValid())
	{
		Controller->ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::FishSpotTaken));
		return EPTInteractionOutcome::Done;
	}
	const APTPlayerState* PS = Controller->GetPlayerState<APTPlayerState>();
	if (!PS || !PS->GetInventory() || PS->GetInventory()->CountOf(Settings->RodItemId) <= 0)
	{
		Controller->ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::NeedRod));
		return EPTInteractionOutcome::Done;
	}
	if (UPTCombatLibrary::IsInCombat(Controller->GetPawn()) || UPTCombatLibrary::IsDead(Controller->GetPawn()))
	{
		Controller->ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::RideBusy));
		return EPTInteractionOutcome::Done;
	}
	UPTRandomSubsystem* Random = UPTRandomSubsystem::Get(this);
	const int32 WaitMs = Random ? Random->RollRange(TEXT("Fishing.Bite"), FMath::Min(Settings->BiteMinMs, Settings->BiteMaxMs),
		FMath::Max(Settings->BiteMinMs, Settings->BiteMaxMs), GetName()) : Settings->BiteMaxMs;
	Fisher = Controller;
	BiteAt = -1.0;
	SetLineState(1);
	GetWorldTimerManager().SetTimer(BiteTimer, this, &ThisClass::Bite, FMath::Max(WaitMs, 1) / 1000.f, false);
	Controller->ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::FishCast));
	UE_LOG(LogPTGameplay, Log, TEXT("%s: %s casts (bite in %d ms)"), *GetName(), *PS->GetPlayerName(), WaitMs);
	return EPTInteractionOutcome::Done;
}

void APTFishingSpot::Bite()
{
	APTPlayerController* Controller = Cast<APTPlayerController>(Fisher.Get());
	const APawn* Trainer = Controller ? Controller->GetPawn() : nullptr;
	// Walked away (or gone): the line is pulled in quietly.
	if (!Trainer || FVector::Dist2D(Trainer->GetActorLocation(), GetActorLocation()) > GetDefault<UPTFishingSettings>()->Range * 1.5f)
	{
		EndSession(0);
		return;
	}
	BiteAt = GetWorld()->GetTimeSeconds();
	SetLineState(2);
	Controller->ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::FishBite));
	const UPTFishingSettings* Settings = GetDefault<UPTFishingSettings>();
	GetWorldTimerManager().SetTimer(GoneTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		EndSession(static_cast<uint8>(EPTPartnerNotice::FishEscaped));
	}), Settings->ReactSeconds + Settings->LatencyGraceSeconds, false);
}

void APTFishingSpot::EndSession(uint8 Notice)
{
	if (APTPlayerController* Controller = Cast<APTPlayerController>(Fisher.Get()); Controller && Notice != 0)
	{
		Controller->ClientPartnerNotice(Notice);
	}
	GetWorldTimerManager().ClearTimer(BiteTimer);
	GetWorldTimerManager().ClearTimer(GoneTimer);
	Fisher.Reset();
	BiteAt = -1.0;
	SetLineState(0);
}

FText APTFishingSpot::GetResultMessage(const UPTInteractableComponent& InInteractable, EPTInteractionOutcome Outcome) const
{
	// Every step is told by its own notice.
	return Outcome == EPTInteractionOutcome::Done ? FText::GetEmpty() : IPTInteractionHandler::GetResultMessage(InInteractable, Outcome);
}

void APTFishingSpot::SetLineState(uint8 NewState)
{
	LineState = NewState;
	OnRep_LineState();
	ForceNetUpdate();
}

void APTFishingSpot::OnRep_LineState()
{
	// Seen by everyone near: the float on the water while the line waits, under it when something bites.
	Float->SetVisibility(LineState != 0);
	Float->SetRelativeLocation(FVector(0.f, 0.f, LineState == 2 ? -6.f : 2.f));
}
