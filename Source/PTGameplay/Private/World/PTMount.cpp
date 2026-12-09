// Copyright TamerOnline. All Rights Reserved.

#include "World/PTMount.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Attributes/PTMovementSet.h"
#include "Characters/PTCharacterBase.h"
#include "Combat/PTCombatLibrary.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTPartner.h"
#include "Creatures/PTSpeciesData.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/PTPlayerState.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "World/PTCapabilities.h"
#include "World/PTSurf.h"

EPTMountCheck PTMount::Decide(bool bBusy, bool bHasRideCreature, bool bRideAllowedHere, bool bCanFly)
{
	if (bBusy)
	{
		return EPTMountCheck::Busy;
	}
	if (!bHasRideCreature)
	{
		return EPTMountCheck::NoCreature;
	}
	if (!bRideAllowedHere)
	{
		return EPTMountCheck::ForbiddenHere;
	}
	return bCanFly ? EPTMountCheck::Fly : EPTMountCheck::Ride;
}

float PTMount::SpeedScale(float RideSpeed, float MoveSpeed)
{
	return RideSpeed > 0.f && MoveSpeed > 0.f ? RideSpeed / MoveSpeed : 1.f;
}

float PTMount::Lift(float Z, float Wanted, float LiftPerMetre)
{
	return FMath::Clamp((Wanted - Z) / 100.f * LiftPerMetre, -1.f, 1.f);
}

UPTMountComponent::UPTMountComponent()
{
	PrimaryComponentTick.bCanEverTick = true; // only while flying (Apply turns it on and off)
	PrimaryComponentTick.bStartWithTickEnabled = false;
	SetIsReplicatedByDefault(true);
}

void UPTMountComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UPTMountComponent, State);
}

void UPTMountComponent::BeginPlay()
{
	Super::BeginPlay();
	if (ACharacter* Body = Cast<ACharacter>(GetOwner()); Body && Body->HasAuthority())
	{
		Body->MovementModeChangedDelegate.AddDynamic(this, &ThisClass::HandleMovementModeChanged);
	}
}

EPTMountCheck UPTMountComponent::ServerToggle()
{
	ACharacter* Body = Cast<ACharacter>(GetOwner());
	if (!Body || !Body->HasAuthority())
	{
		return EPTMountCheck::Busy;
	}
	if (IsMounted())
	{
		ServerDismount();
		return EPTMountCheck::Ride;
	}
	APTPlayerState* PS = Body->GetPlayerState<APTPlayerState>();
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(Body);
	const UCharacterMovementComponent* Movement = Body->GetCharacterMovement();
	const bool bBusy = !Team || !Catalog || !Movement || Movement->IsSwimming() || UPTCombatLibrary::IsDead(Body)
		|| UPTCombatLibrary::IsInCombat(Body);
	const TArray<FPTCreatureInstance> Records = Team ? Team->GetRecords() : TArray<FPTCreatureInstance>();
	if (Catalog)
	{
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
			Catalog->RequestSpecies(Missing, []() {}); // the next press has them
		}
	}
	auto Find = [Catalog](int32 SpeciesId) { return Catalog ? Catalog->FindLoadedSpecies(SpeciesId) : nullptr; };
	// The one question every field capability asks (F12): a creature that has it, then the zone's word.
	const FPTCreatureInstance* Rider = bBusy ? nullptr : PTCapabilities::FindCreatureWith(Records, PTTags::Capability_Ride, PS->GetTrainerLevel(), Find);
	const UPTZoneSubsystem* Zones = UPTZoneSubsystem::Get(Body);
	const FPTZoneRules Rules = Zones ? Zones->GetRulesAt(Body->GetActorLocation()) : FPTZoneRules();
	const bool bRideHere = PTCapabilities::Check(PTTags::Capability_Ride, Rider != nullptr, Rules, /*bHasVip*/ false) == EPTCapabilityCheck::Allowed;
	const UPTSpeciesData* Species = Rider ? Find(Rider->SpeciesId) : nullptr;
	const bool bFlies = Species && Species->Capabilities.HasTag(PTTags::Capability_Fly)
		&& PTCapabilities::Check(PTTags::Capability_Fly, true, Rules, /*bHasVip*/ false) == EPTCapabilityCheck::Allowed;
	const EPTMountCheck Answer = PTMount::Decide(bBusy, Rider != nullptr, bRideHere, bFlies);
	if (Answer != EPTMountCheck::Ride && Answer != EPTMountCheck::Fly)
	{
		return Answer;
	}
	if (PS->GetActivePartner())
	{
		PTPartner::Recall(*PS); // the trainer rides a creature of the ball: the one walking goes back to its own
	}
	State.SpeciesId = Rider->SpeciesId;
	State.bFlying = Answer == EPTMountCheck::Fly;
	State.Speed = Species->RideSpeed;
	Apply();
	UE_LOG(LogPTGameplay, Log, TEXT("%s %s species %d"), *Body->GetName(), State.bFlying ? TEXT("flies on") : TEXT("rides"), State.SpeciesId);
	return Answer;
}

void UPTMountComponent::ServerDismount()
{
	if (!IsMounted() || !GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	State = FPTMountState();
	Apply();
	UE_LOG(LogPTGameplay, Log, TEXT("%s is on foot"), *GetOwner()->GetName());
}

void UPTMountComponent::OnRep_State()
{
	Apply();
}

void UPTMountComponent::Apply()
{
	ACharacter* Body = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Movement = Body ? Body->GetCharacterMovement() : nullptr;
	if (!Movement)
	{
		return;
	}
	const UPTMountSettings* Settings = GetDefault<UPTMountSettings>();
	const UAbilitySystemComponent* Abilities = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Body);
	const float MoveSpeed = Abilities ? Abilities->GetNumericAttribute(UPTMovementSet::GetMoveSpeedAttribute()) : 0.f;
	if (APTCharacterBase* Character = Cast<APTCharacterBase>(Body))
	{
		Character->SetMoveSpeedScale(IsMounted() ? PTMount::SpeedScale(State.Speed, MoveSpeed) : 1.f);
	}
	Movement->MaxFlySpeed = (State.Speed > 0.f ? State.Speed : Movement->MaxWalkSpeed) * Settings->FlySpeedFactor;
	const bool bAuthorityOrOwner = Body->HasAuthority() || Body->IsLocallyControlled();
	if (bAuthorityOrOwner)
	{
		if (State.bFlying && Movement->MovementMode != MOVE_Flying)
		{
			Movement->SetMovementMode(MOVE_Flying);
		}
		else if (!State.bFlying && Movement->MovementMode == MOVE_Flying)
		{
			Movement->SetMovementMode(MOVE_Falling); // lands where it is (deep water: Surf decides)
		}
	}
	// The server watches every ride (a fight, a faint, a partner let out end it); the owner holds a flyer's height.
	SetComponentTickEnabled((IsMounted() && Body->HasAuthority()) || (State.bFlying && Body->IsLocallyControlled()));
}

float UPTMountComponent::WantedFlyZ() const
{
	const AActor* Body = GetOwner();
	const FVector Here = Body->GetActorLocation();
	float Floor = Here.Z - 5000.f;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PTMountGround), /*bTraceComplex*/ false, Body);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Here, Here - FVector(0.f, 0.f, 5000.f), ECC_Visibility, Params))
	{
		Floor = Hit.ImpactPoint.Z;
	}
	// The water's surface counts as ground: a flyer never dips into deep water (it would swim).
	for (TActorIterator<APTWaterVolume> It(GetWorld()); It; ++It)
	{
		const FBox Box = It->GetComponentsBoundingBox();
		if (Here.X >= Box.Min.X && Here.X <= Box.Max.X && Here.Y >= Box.Min.Y && Here.Y <= Box.Max.Y)
		{
			Floor = FMath::Max(Floor, Box.Max.Z);
		}
	}
	return Floor + GetDefault<UPTMountSettings>()->FlyHeight;
}

void UPTMountComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	ACharacter* Body = Cast<ACharacter>(GetOwner());
	if (!Body || !IsMounted())
	{
		SetComponentTickEnabled(false);
		return;
	}
	const UPTMountSettings* Settings = GetDefault<UPTMountSettings>();
	const float Wanted = State.bFlying ? WantedFlyZ() : 0.f;
	if (State.bFlying && Body->IsLocallyControlled())
	{
		// The owner holds the height as movement input (predicted like walking; never a placement).
		Body->AddMovementInput(FVector::UpVector, PTMount::Lift(Body->GetActorLocation().Z, Wanted, Settings->LiftPerMetre));
	}
	if (Body->HasAuthority())
	{
		const APTPlayerState* PS = Body->GetPlayerState<APTPlayerState>();
		const bool bTooHigh = State.bFlying && Body->GetActorLocation().Z > Wanted + Settings->FlyHeightTolerance;
		if (bTooHigh || UPTCombatLibrary::IsDead(Body) || UPTCombatLibrary::IsInCombat(Body) || (PS && PS->GetActivePartner()))
		{
			ServerDismount();
		}
	}
}

void UPTMountComponent::HandleMovementModeChanged(ACharacter* Character, EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement || !IsMounted())
	{
		return;
	}
	// Deep water ends a ride on the ground (Surf takes over), and a flyer that lost the air is on foot.
	if (Movement->MovementMode == MOVE_Swimming || (State.bFlying && Movement->MovementMode != MOVE_Flying))
	{
		ServerDismount();
	}
}
