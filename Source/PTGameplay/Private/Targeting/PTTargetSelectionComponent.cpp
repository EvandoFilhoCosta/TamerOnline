// Copyright TamerOnline. All Rights Reserved.

#include "Targeting/PTTargetSelectionComponent.h"
#include "Materials/MaterialInterface.h"
#include "EngineUtils.h"
#include "Combat/PTCombatSettings.h"
#include "Creatures/PTPartner.h"
#include "Targeting/PTFocusComponent.h"
#include "Targeting/PTSelectionRing.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTCombatLibrary.h"
#include "Creatures/PTCreatureSettings.h"
#include "Framework/PTPlayerController.h"
#include "PTGameplay.h"
#include "CommonInputSubsystem.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

UPTTargetSelectionComponent::UPTTargetSelectionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UPTTargetSelectionComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// The owner is a player controller: only its own connection receives this.
	DOREPLIFETIME(ThisClass, Selected);
}

void UPTTargetSelectionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPTFocusComponent* FocusComponent = Focus.Get())
	{
		FocusComponent->OnFocusChanged.Remove(FocusChangedHandle);
	}
	if (Ring)
	{
		Ring->Destroy();
		Ring = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

APlayerController* UPTTargetSelectionComponent::GetController() const
{
	return Cast<APlayerController>(GetOwner());
}

// --- Server --------------------------------------------------------------------------------------------------------

EPTSelectCheck UPTTargetSelectionComponent::ServerTrySelect(AActor* Target)
{
	const APlayerController* PC = GetController();
	APawn* Trainer = PC ? PC->GetPawn() : nullptr;
	if (!Trainer || UPTCombatLibrary::IsDead(Trainer))
	{
		return EPTSelectCheck::Missing;
	}
	const EPTSelectCheck Check = PTTargeting::CheckSelect(Trainer, Target, GetDefault<UPTCreatureSettings>()->TargetSelectRange);
	if (Check != EPTSelectCheck::Ok)
	{
		return Check;
	}
	SetSelected(Target);
	// The creature looks at who chose it. Whether that provokes it is the controller's call (an explicit pick, ADR-013).
	if (APTCreatureCharacter* Creature = Cast<APTCreatureCharacter>(Target))
	{
		Creature->FaceToward(Trainer);
	}
	GetWorld()->GetTimerManager().SetTimer(CheckTimer, this, &ThisClass::ServerCheckSelection,
		GetDefault<UPTCreatureSettings>()->TargetCheckInterval, true);
	return Check;
}

void UPTTargetSelectionComponent::ServerClear()
{
	GetWorld()->GetTimerManager().ClearTimer(CheckTimer);
	SetSelected(nullptr);
}

void UPTTargetSelectionComponent::ServerCheckSelection()
{
	const APlayerController* PC = GetController();
	const APawn* Trainer = PC ? PC->GetPawn() : nullptr;
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	const float KeepRange = Settings->TargetSelectRange * Settings->TargetKeepRangeFactor;
	// Relevant to the selector: measured from its body, like every relevancy in the project (ADR-010).
	const bool bRelevant = Selected && Trainer && Selected->IsNetRelevantFor(PC, Trainer, Trainer->GetActorLocation());
	if (!Selected || !Trainer || !PTTargeting::ShouldKeepSelection(PTTargeting::CheckSelect(Trainer, Selected, KeepRange), bRelevant))
	{
		ServerClear(); // fainted, gone, too far (about a screen away) or no longer relevant: the owner picks again
	}
}

void UPTTargetSelectionComponent::SetSelected(AActor* Target)
{
	if (Selected == Target)
	{
		return;
	}
	Selected = Target;
	OnRep_Selected(); // the server runs it too (a listen server's own ring; the battery's checks)
}

void UPTTargetSelectionComponent::OnRep_Selected()
{
	OnSelectedChanged.Broadcast(Selected);
	const APlayerController* PC = GetController();
	if (PC && PC->IsLocalController())
	{
		// A target that stops being relevant is destroyed on this client without an OnRep: watch it locally, so the
		// ring and the mark never stay on something that is gone.
		if (Selected && !PC->HasAuthority())
		{
			GetWorld()->GetTimerManager().SetTimer(LocalCheckTimer, this, &ThisClass::LocalCheckSelection,
				GetDefault<UPTCreatureSettings>()->TargetCheckInterval, true);
		}
		else
		{
			GetWorld()->GetTimerManager().ClearTimer(LocalCheckTimer);
		}
		UpdateRing();
	}
}

// --- Local ---------------------------------------------------------------------------------------------------------

void UPTTargetSelectionComponent::LocalCheckSelection()
{
	if (IsValid(Selected) && !Selected->IsActorBeingDestroyed())
	{
		return;
	}
	// Gone on this client (out of relevancy, despawned): drop the mark now and tell the server.
	GetWorld()->GetTimerManager().ClearTimer(LocalCheckTimer);
	Selected = nullptr;
	OnSelectedChanged.Broadcast(nullptr);
	UpdateRing();
	if (APTPlayerController* PC = Cast<APTPlayerController>(GetOwner()))
	{
		PC->SendSelectTarget(nullptr);
	}
}

void UPTTargetSelectionComponent::RequestSelect(AActor* Target, bool bProvoke)
{
	APTPlayerController* PC = Cast<APTPlayerController>(GetOwner());
	if (!PC || !PC->IsLocalController() || (Target == Selected && !(bProvoke && Target)))
	{
		return;
	}
	PC->SendSelectTarget(Target, bProvoke);
}

void UPTTargetSelectionComponent::StartLocal(UPTFocusComponent* InFocus)
{
	if (APTPlayerController* RingOwner = Cast<APTPlayerController>(GetOwner()); RingOwner && !OrderHandle.IsValid())
	{
		OrderHandle = RingOwner->OnPartnerOrderChanged.AddUObject(this, &ThisClass::UpdateRing);
	}
	if (GetWorld() && !AuxRingTimer.IsValid())
	{
		GetWorld()->GetTimerManager().SetTimer(AuxRingTimer, this, &ThisClass::UpdateAuxRings, 0.2f, true);
	}
	if (!InFocus || Focus.Get() == InFocus)
	{
		return;
	}
	Focus = InFocus;
	FocusChangedHandle = InFocus->OnFocusChanged.AddUObject(this, &ThisClass::OnFocusChanged);
}

void UPTTargetSelectionComponent::OnFocusChanged(EPTFocusChannel /*Channel*/, UObject* /*Old*/, UObject* /*New*/)
{
	// Nothing is selected by itself any more (2026-10-10): walking past a creature must not mark it. The focus only
	// says which one a command would pick (SelectFocusedIfNone).
}

bool UPTTargetSelectionComponent::ShouldPickFocused(bool bUsesPointer, bool bHasLivingSelection, bool bHasFocusCandidate)
{
	return !bUsesPointer && !bHasLivingSelection && bHasFocusCandidate;
}

bool UPTTargetSelectionComponent::SelectFocusedIfNone()
{
	// With a mouse the player clicks; without one, a command picks the nearest valid target in front (CLAUDE.md:
	// targeting works without a cursor). Picked on purpose, by an attack command: the creature answers.
	const UPTFocusComponent* FocusComponent = Focus.Get();
	const IPTFocusCandidate* Candidate = FocusComponent ? FocusComponent->GetFocus<IPTFocusCandidate>(EPTFocusChannel::Target) : nullptr;
	if (!ShouldPickFocused(UsesPointer(), Selected && !UPTCombatLibrary::IsDead(Selected), Candidate != nullptr))
	{
		return false;
	}
	RequestSelect(Candidate->GetFocusActor(), /*bProvoke*/ true);
	return true;
}

bool UPTTargetSelectionComponent::UsesPointer() const
{
	const APlayerController* PC = GetController();
	const UCommonInputSubsystem* Input = PC ? UCommonInputSubsystem::Get(PC->GetLocalPlayer()) : nullptr;
	return !Input || Input->GetCurrentInputType() == ECommonInputType::MouseAndKeyboard;
}

void UPTTargetSelectionComponent::UpdateRing()
{
	// The ring beats while the owner's creature is attacking the selected target by itself.
	const APTPlayerController* RingOwner = Cast<APTPlayerController>(GetOwner());
	const bool bEngaged = Selected && RingOwner && RingOwner->GetPartnerOrder() == EPTPartnerOrder::Attack;
	if (Ring)
	{
		Ring->ShowOn(Selected);
		Ring->SetEngaged(bEngaged);
		return;
	}
	if (!Selected || RingClass.IsNull() || bLoadingRing)
	{
		return;
	}
	bLoadingRing = true;
	UAssetManager::GetStreamableManager().RequestAsyncLoad(RingClass.ToSoftObjectPath(), FStreamableDelegate::CreateWeakLambda(this, [this]()
	{
		bLoadingRing = false;
		UClass* Class = RingClass.Get();
		if (!Class || !GetWorld())
		{
			return;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Ring = GetWorld()->SpawnActor<APTSelectionRing>(Class, FTransform::Identity, Params);
		if (Ring)
		{
			Ring->ShowOn(Selected);
			UpdateRing();
		}
	}));
}

AActor* UPTTargetSelectionComponent::PickFocusRingTarget(bool bUsesPointer, AActor* FocusCandidate, AActor* SelectedNow)
{
	return !bUsesPointer && FocusCandidate && FocusCandidate != SelectedNow ? FocusCandidate : nullptr;
}

void UPTTargetSelectionComponent::UpdateAuxRings()
{
	const APTPlayerController* PC = Cast<APTPlayerController>(GetOwner());
	UClass* Class = RingClass.Get();
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	if (!PC || !PC->IsLocalController() || !GetWorld())
	{
		return;
	}
	// The ring's class comes with the first selection; ask for it (and the two looks) once, so the rings exist before it.
	if (!Class || !Settings->FocusRingMaterial.Get())
	{
		if (!bAuxRingsAsked && !RingClass.IsNull() && !Settings->FocusRingMaterial.IsNull())
		{
			bAuxRingsAsked = true;
			UAssetManager::GetStreamableManager().RequestAsyncLoad({ RingClass.ToSoftObjectPath(), Settings->FocusRingMaterial.ToSoftObjectPath() });
		}
		return;
	}
	const auto Make = [this, Class](UMaterialInterface* Material)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		APTSelectionRing* Made = GetWorld()->SpawnActor<APTSelectionRing>(Class, FTransform::Identity, Params);
		if (Made)
		{
			Made->SetRingMaterial(Material);
			Made->ShowOn(nullptr);
		}
		return Made;
	};
	if (!FocusRing)
	{
		FocusRing = Make(Settings->FocusRingMaterial.Get());
	}
	const UPTFocusComponent* FocusComponent = Focus.Get();
	const IPTFocusCandidate* Candidate = FocusComponent ? FocusComponent->GetFocus<IPTFocusCandidate>(EPTFocusChannel::Target) : nullptr;
	AActor* FocusTarget = PickFocusRingTarget(UsesPointer(), Candidate ? Candidate->GetFocusActor() : nullptr, Selected);
	if (FocusRing && FocusRing->GetAttachParentActor() != FocusTarget)
	{
		FocusRing->ShowOn(FocusTarget);
	}
}
