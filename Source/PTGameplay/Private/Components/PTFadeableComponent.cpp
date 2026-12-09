// Copyright TamerOnline. All Rights Reserved.

#include "Components/PTFadeableComponent.h"
#include "Components/MeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

UPTFadeableComponent::UPTFadeableComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

void UPTFadeableComponent::SetOccluding(bool bOccluding)
{
	const UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	TargetFade = bOccluding ? MaxFade : 0.f;
	if (FMath::IsNearlyEqual(CurrentFade, TargetFade))
	{
		return;
	}

	EnsureMaterials();
	if (!World->GetTimerManager().IsTimerActive(FadeTimer))
	{
		World->GetTimerManager().SetTimer(FadeTimer, this, &ThisClass::StepFade, 1.f / FadeUpdateRate, true);
	}
}

void UPTFadeableComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FadeTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void UPTFadeableComponent::EnsureMaterials()
{
	if (bMaterialsCreated)
	{
		return;
	}
	bMaterialsCreated = true;

	// Dynamic instances only on first use: most props are never between the camera and the player.
	TArray<UMeshComponent*> Meshes;
	GetOwner()->GetComponents<UMeshComponent>(Meshes);
	for (UMeshComponent* Mesh : Meshes)
	{
		for (int32 Index = 0; Index < Mesh->GetNumMaterials(); ++Index)
		{
			if (UMaterialInstanceDynamic* MID = Mesh->CreateAndSetMaterialInstanceDynamic(Index))
			{
				FadeMaterials.Add(MID);
			}
		}
	}
}

void UPTFadeableComponent::StepFade()
{
	CurrentFade = FMath::FInterpConstantTo(CurrentFade, TargetFade, 1.f / FadeUpdateRate, FadeSpeed);
	ApplyFade(CurrentFade);

	if (FMath::IsNearlyEqual(CurrentFade, TargetFade))
	{
		GetWorld()->GetTimerManager().ClearTimer(FadeTimer);
	}
}

void UPTFadeableComponent::ApplyFade(float Value)
{
	for (UMaterialInstanceDynamic* MID : FadeMaterials)
	{
		if (MID)
		{
			MID->SetScalarParameterValue(FadeParameterName, Value);
		}
	}
}
