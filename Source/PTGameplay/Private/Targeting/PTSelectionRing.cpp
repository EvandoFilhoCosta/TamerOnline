// Copyright TamerOnline. All Rights Reserved.

#include "Targeting/PTSelectionRing.h"
#include "TimerManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"

APTSelectionRing::APTSelectionRing()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	SetCanBeDamaged(false);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCastShadow(false);
	Mesh->SetCanEverAffectNavigation(false);
	RootComponent = Mesh;
}

void APTSelectionRing::ShowOn(AActor* Target)
{
	if (!Target)
	{
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		SetActorHiddenInGame(true);
		return;
	}
	float Radius = 50.f;
	float HalfHeight = 0.f;
	if (const ACharacter* Character = Cast<ACharacter>(Target))
	{
		Character->GetCapsuleComponent()->GetScaledCapsuleSize(Radius, HalfHeight);
	}
	AttachToActor(Target, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	// At the feet, just above the floor so it doesn't flicker into it; never turns with the target.
	SetActorRelativeLocation(FVector(0.f, 0.f, -HalfHeight + 2.f));
	Mesh->SetUsingAbsoluteRotation(true);
	BaseScale = 2.f * Radius * SizeFactor / MeshDiameter;
	SetActorScale3D(FVector(BaseScale));
	SetActorHiddenInGame(false);
}

float APTSelectionRing::PulseScale(float Time, float BeatsPerSecond, float Amplitude)
{
	// A raised cosine: 1 at the start of each beat, 1 + Amplitude in its middle.
	return 1.f + Amplitude * 0.5f * (1.f - FMath::Cos(2.f * UE_PI * BeatsPerSecond * Time));
}

void APTSelectionRing::SetEngaged(bool bInEngaged)
{
	if (bEngaged == bInEngaged)
	{
		return;
	}
	bEngaged = bInEngaged;
	if (bEngaged)
	{
		EngagedSince = GetWorld()->GetTimeSeconds();
		GetWorldTimerManager().SetTimer(BeatTimer, this, &ThisClass::Beat, 0.033f, true);
	}
	else
	{
		GetWorldTimerManager().ClearTimer(BeatTimer);
		SetActorScale3D(FVector(BaseScale));
	}
}

void APTSelectionRing::Beat()
{
	SetActorScale3D(FVector(BaseScale * PulseScale(static_cast<float>(GetWorld()->GetTimeSeconds() - EngagedSince), EngagedBeatsPerSecond, EngagedAmplitude)));
}

void APTSelectionRing::SetRingMaterial(UMaterialInterface* Material)
{
	if (Mesh && Material)
	{
		Mesh->SetMaterial(0, Material);
	}
}
