// Copyright TamerOnline. All Rights Reserved.

#include "World/PTSurf.h"
#include "Net/UnrealNetwork.h"
#include "Characters/PTCreatureCharacter.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTPartner.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "World/PTCapabilities.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"

EPTSurfAnswer PTSurf::Decide(bool bInDeepWater, bool bCanSurf)
{
	if (!bInDeepWater)
	{
		return EPTSurfAnswer::Walk;
	}
	return bCanSurf ? EPTSurfAnswer::Surf : EPTSurfAnswer::TurnBack;
}

APTWaterVolume::APTWaterVolume(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bWaterVolume = true;
	FluidFriction = 0.6f;
}

UPTSurfComponent::UPTSurfComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UPTSurfComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UPTSurfComponent, SurfSpeciesId);
}

void UPTSurfComponent::BeginPlay()
{
	Super::BeginPlay();
	ACharacter* Body = Cast<ACharacter>(GetOwner());
	if (!Body || !Body->HasAuthority())
	{
		return; // the server decides; the clients' movement follows its corrections
	}
	Body->MovementModeChangedDelegate.AddDynamic(this, &ThisClass::HandleMovementModeChanged);
	GetWorld()->GetTimerManager().SetTimer(DryTimer, this, &ThisClass::NoteDryPlace, GetDefault<UPTSurfSettings>()->DryCheckSeconds, /*bLoop*/ true);
}

void UPTSurfComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DryTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void UPTSurfComponent::NoteDryPlace()
{
	const ACharacter* Body = Cast<ACharacter>(GetOwner());
	const UCharacterMovementComponent* Movement = Body ? Body->GetCharacterMovement() : nullptr;
	if (Movement && Movement->IsMovingOnGround() && !Movement->IsInWater())
	{
		LastDry = Body->GetActorLocation();
		bHasDry = true;
	}
}

int32 UPTSurfComponent::FindSurfSpecies() const
{
	const ACharacter* Body = Cast<ACharacter>(GetOwner());
	const APTPlayerState* PS = Body ? Body->GetPlayerState<APTPlayerState>() : nullptr;
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(Body);
	if (!Team || !Catalog)
	{
		return 0;
	}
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
		Catalog->RequestSpecies(Missing, []() {}); // the next try has them
	}
	// The one question every field capability asks (F12): a creature of the team that has it, and what the zone says.
	const FPTCreatureInstance* With = PTCapabilities::FindCreatureWith(Records, PTTags::Capability_Surf, PS->GetTrainerLevel(),
		[Catalog](int32 SpeciesId) { return Catalog->FindLoadedSpecies(SpeciesId); });
	const UPTZoneSubsystem* Zones = UPTZoneSubsystem::Get(Body);
	const FPTZoneRules Rules = Zones ? Zones->GetRulesAt(Body->GetActorLocation()) : FPTZoneRules();
	const bool bAllowed = PTCapabilities::Check(PTTags::Capability_Surf, With != nullptr, Rules, /*bHasVip*/ false) == EPTCapabilityCheck::Allowed;
	return bAllowed && With ? With->SpeciesId : 0;
}

void UPTSurfComponent::HandleMovementModeChanged(ACharacter* Character, EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement)
	{
		return;
	}
	const bool bDeep = Movement->MovementMode == MOVE_Swimming;
	if (!bDeep)
	{
		if (bSurfing)
		{
			bSurfing = false;
			SurfSpeciesId = 0;
			UE_LOG(LogPTGameplay, Log, TEXT("%s is out of the water"), *Character->GetName());
		}
		return;
	}
	const int32 Carrier = FindSurfSpecies();
	switch (PTSurf::Decide(bDeep, Carrier != 0))
	{
	case EPTSurfAnswer::Surf:
		bSurfing = true;
		SurfSpeciesId = Carrier;
		Movement->MaxSwimSpeed = GetDefault<UPTSurfSettings>()->SurfSpeed;
		// The trainer rides its creature on the water: the partner that walked goes back to its ball.
		if (APTPlayerState* PS = Character->GetPlayerState<APTPlayerState>(); PS && PS->GetActivePartner())
		{
			PTPartner::Recall(*PS);
		}
		UE_LOG(LogPTGameplay, Log, TEXT("%s surfs"), *Character->GetName());
		break;
	case EPTSurfAnswer::TurnBack:
		if (bHasDry)
		{
			Movement->StopMovementImmediately();
			Character->TeleportTo(LastDry, Character->GetActorRotation(), /*bIsATest*/ false, /*bNoCheck*/ false);
			Movement->SetMovementMode(MOVE_Walking);
		}
		if (APTPlayerController* Controller = Cast<APTPlayerController>(Character->GetController()))
		{
			Controller->ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::NeedSurf));
		}
		UE_LOG(LogPTGameplay, Log, TEXT("%s turned back from deep water (no Surf)"), *Character->GetName());
		break;
	default:
		break;
	}
}
