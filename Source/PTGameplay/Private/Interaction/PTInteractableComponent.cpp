// Copyright TamerOnline. All Rights Reserved.

#include "Interaction/PTInteractableComponent.h"
#include "HAL/IConsoleManager.h"
#include "Interaction/PTInteractionChecks.h"
#include "Interaction/PTInteractionHandler.h"
#include "Interaction/PTInteractionSettings.h"
#include "Targeting/PTFocusSubsystem.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"

FText IPTInteractionHandler::GetResultMessage(const UPTInteractableComponent& Interactable, EPTInteractionOutcome Outcome) const
{
	switch (Outcome)
	{
	case EPTInteractionOutcome::AlreadyUsed:  return FText::FromStringTable(PTGameplayStringTables::World, TEXT("Result.AlreadyUsed"));
	case EPTInteractionOutcome::NotAvailable: return FText::FromStringTable(PTGameplayStringTables::World, TEXT("Result.NotAvailable"));
	default:                                  return FText::GetEmpty();
	}
}

bool PTInteraction::HasLineOfSight(const UWorld* World, const FVector& From, const FVector& To, const AActor* Viewer, const AActor* Target)
{
	if (!World)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PTInteractionLineOfSight), /*bTraceComplex*/ false);
	Params.AddIgnoredActor(Viewer);
	Params.AddIgnoredActor(Target);
	return !World->LineTraceTestByChannel(From, To, ECC_Visibility, Params);
}

UPTInteractableComponent::UPTInteractableComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	InteractionType = PTTags::Interaction_Open;
}

IPTInteractionHandler* UPTInteractableComponent::GetHandler() const
{
	return Cast<IPTInteractionHandler>(GetOwner());
}

float UPTInteractableComponent::GetEffectiveRange() const
{
	return Range > 0.f ? Range : GetDefault<UPTInteractionSettings>()->DefaultRange;
}

FText UPTInteractableComponent::GetPromptText() const
{
	if (!PromptText.IsEmpty())
	{
		return PromptText;
	}
	// "Interaction.Read" -> "Interact.Read"
	FString Leaf = InteractionType.GetTagName().ToString();
	Leaf.RemoveFromStart(TEXT("Interaction."));
	return FText::FromStringTable(PTGameplayStringTables::World, TEXT("Interact.") + (Leaf.IsEmpty() ? FString(TEXT("Default")) : Leaf));
}

bool UPTInteractableComponent::IsFocusableBy(const APlayerController& Player) const
{
	const IPTInteractionHandler* Handler = GetHandler();
	return bEnabled && Handler && Handler->IsInteractableFor(Player, *this);
}

void UPTInteractableComponent::BeginPlay()
{
	Super::BeginPlay();

	// Focus is local to players' machines; a dedicated server keeps no registry.
	if (GetNetMode() != NM_DedicatedServer)
	{
		if (UPTFocusSubsystem* Focus = UWorld::GetSubsystem<UPTFocusSubsystem>(GetWorld()))
		{
			Focus->Register(EPTFocusChannel::Interact, this);
		}
	}
	if (!GetHandler())
	{
		UE_LOG(LogPTGameplay, Warning, TEXT("%s: owner %s doesn't implement IPTInteractionHandler; it can't be used"),
			*GetName(), *GetNameSafe(GetOwner()));
	}
}

void UPTInteractableComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPTFocusSubsystem* Focus = UWorld::GetSubsystem<UPTFocusSubsystem>(GetWorld()))
	{
		Focus->Unregister(EPTFocusChannel::Interact, this);
	}
	Super::EndPlay(EndPlayReason);
}

bool PTInteraction::UseOutline(const UWorld* World)
{
#if PLATFORM_DESKTOP
	if (!World || World->GetFeatureLevel() < ERHIFeatureLevel::SM5 || GetDefault<UPTInteractionSettings>()->OutlineMaterial.IsNull())
	{
		return false; // the mobile preview, or nothing to draw it with
	}
	static const IConsoleVariable* Quality = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.PostProcessQuality"));
	return !Quality || Quality->GetInt() >= GetDefault<UPTInteractionSettings>()->OutlineMinQuality;
#else
	return false;
#endif
}

void UPTInteractableComponent::SetFocusHighlight(bool bHighlighted)
{
	ApplyHighlight(bHighlighted, PTInteraction::UseOutline(GetWorld()));
}

void UPTInteractableComponent::ApplyHighlight(bool bHighlighted, bool bOutline)
{
	bHighlightedLocally = bHighlighted;
	// Every mesh of the owner. Outline: Custom Depth/Stencil, drawn by the post-process material (ADR-020). Rim: a CPD
	// float its material turns into a yellow rim (ADR-014). No dynamic material either way.
	TArray<UPrimitiveComponent*> Primitives;
	if (AActor* Owner = GetOwner())
	{
		Owner->GetComponents(Primitives);
	}
	const int32 Stencil = GetDefault<UPTInteractionSettings>()->OutlineStencilValue;
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		Primitive->SetCustomPrimitiveDataFloat(PTInteraction::HighlightCpdIndex, bHighlighted && !bOutline ? 1.f : 0.f);
		Primitive->SetRenderCustomDepth(bHighlighted && bOutline);
		Primitive->SetCustomDepthStencilValue(Stencil);
	}
}
