// Copyright TamerOnline. All Rights Reserved.

#include "Targeting/PTTargetableComponent.h"
#include "Targeting/PTFocusSubsystem.h"
#include "Combat/PTCombatLibrary.h"
#include "Combat/PTHostility.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTCreatureVisualComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

EPTSelectCheck PTTargeting::CheckSelect(const AActor* Chooser, const AActor* Target, float Range)
{
	if (!Chooser || !IsValid(Target))
	{
		return EPTSelectCheck::Missing;
	}
	if (UPTCombatLibrary::IsDead(Target))
	{
		return EPTSelectCheck::Dead;
	}
	if (FVector::DistSquared(Chooser->GetActorLocation(), Target->GetActorLocation()) > FMath::Square(Range))
	{
		return EPTSelectCheck::OutOfRange;
	}
	return UPTHostility::CanTarget(Chooser, Target) ? EPTSelectCheck::Ok : EPTSelectCheck::NotTargetable;
}

bool PTTargeting::ShouldKeepSelection(EPTSelectCheck CheckAtKeepRange, bool bRelevantToSelector)
{
	return CheckAtKeepRange == EPTSelectCheck::Ok && bRelevantToSelector;
}

const TCHAR* PTTargeting::LexToString(EPTSelectCheck Check)
{
	switch (Check)
	{
	case EPTSelectCheck::Ok: return TEXT("ok");
	case EPTSelectCheck::Missing: return TEXT("no such target");
	case EPTSelectCheck::Dead: return TEXT("target is fainted");
	case EPTSelectCheck::OutOfRange: return TEXT("target out of range");
	case EPTSelectCheck::NotTargetable: return TEXT("target can't be chosen (hostility)");
	}
	return TEXT("?");
}

UPTTargetableComponent::UPTTargetableComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

FVector UPTTargetableComponent::GetFocusLocation() const
{
	return GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
}

float UPTTargetableComponent::GetFocusRange() const
{
	return GetDefault<UPTCreatureSettings>()->TargetSelectRange;
}

bool UPTTargetableComponent::IsFocusableBy(const APlayerController& Player) const
{
	const APawn* Pawn = Player.GetPawn();
	return Pawn && !UPTCombatLibrary::IsDead(GetOwner()) && UPTHostility::CanTarget(Pawn, GetOwner());
}

void UPTTargetableComponent::SetFocusHighlight(bool bHighlighted)
{
	// Local and cosmetic. CPD lives on the component, so it survives the visual's async mesh swap.
	TInlineComponentArray<USkeletalMeshComponent*> Meshes(GetOwner());
	for (USkeletalMeshComponent* Mesh : Meshes)
	{
		Mesh->SetCustomPrimitiveDataFloat(PTCreatureVisuals::HighlightCpdIndex, bHighlighted ? 1.f : 0.f);
	}
}

void UPTTargetableComponent::BeginPlay()
{
	Super::BeginPlay();
	// Focus is local to players' machines; a dedicated server keeps no registry.
	if (GetNetMode() != NM_DedicatedServer)
	{
		if (UPTFocusSubsystem* Focus = UWorld::GetSubsystem<UPTFocusSubsystem>(GetWorld()))
		{
			Focus->Register(EPTFocusChannel::Target, this);
		}
	}
}

void UPTTargetableComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPTFocusSubsystem* Focus = UWorld::GetSubsystem<UPTFocusSubsystem>(GetWorld()))
	{
		Focus->Unregister(EPTFocusChannel::Target, this);
	}
	Super::EndPlay(EndPlayReason);
}
