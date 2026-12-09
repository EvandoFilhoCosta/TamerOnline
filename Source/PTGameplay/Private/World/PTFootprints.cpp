// Copyright TamerOnline. All Rights Reserved.

#include "World/PTFootprints.h"
#include "Combat/PTCombatLibrary.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "TimerManager.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"

bool PTFootprints::ShouldPrint(float DistanceSinceLast, float StepDistance, bool bSoftGround, bool bMovingOnGround)
{
	return bSoftGround && bMovingOnGround && DistanceSinceLast >= StepDistance;
}

float PTFootprints::SideOffset(int32 PrintIndex, float Width)
{
	return (PrintIndex % 2 == 0 ? -0.5f : 0.5f) * Width;
}

UPTFootprintComponent::UPTFootprintComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UPTFootprintComponent::BeginPlay()
{
	Super::BeginPlay();
	UWorld* World = GetWorld();
	const UPTFootprintSettings* Settings = GetDefault<UPTFootprintSettings>();
	if (!World || World->GetNetMode() == NM_DedicatedServer || Settings->SoftSurfaces.IsEmpty() || Settings->DecalMaterial.IsNull())
	{
		return; // nothing to draw here
	}
	// The print's material, then the timer (never a load that waits on a gameplay path).
	UAssetManager::GetStreamableManager().RequestAsyncLoad(Settings->DecalMaterial.ToSoftObjectPath(), FStreamableDelegate::CreateWeakLambda(this, [this]()
	{
		const UPTFootprintSettings* Loaded = GetDefault<UPTFootprintSettings>();
		Material = Loaded->DecalMaterial.Get();
		if (Material && GetWorld())
		{
			GetWorld()->GetTimerManager().SetTimer(Timer, this, &ThisClass::Check, Loaded->CheckSeconds, /*bLoop*/ true, FMath::FRand() * Loaded->CheckSeconds);
		}
	}));
}

void UPTFootprintComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::EndPlay(EndPlayReason);
}

void UPTFootprintComponent::Check()
{
	const ACharacter* Body = Cast<ACharacter>(GetOwner());
	const UCharacterMovementComponent* Movement = Body ? Body->GetCharacterMovement() : nullptr;
	UWorld* World = GetWorld();
	if (!Body || !Movement || !World || Body->IsHidden() || UPTCombatLibrary::IsDead(Body))
	{
		return;
	}
	const FVector Here = Body->GetActorLocation();
	const bool bMoving = Movement->IsMovingOnGround() && Body->GetVelocity().SizeSquared2D() > FMath::Square(40.f);
	const float Walked = bHasLast ? static_cast<float>(FVector::Dist2D(Here, LastPrint)) : TNumericLimits<float>::Max();
	const UPTFootprintSettings* Settings = GetDefault<UPTFootprintSettings>();
	if (!bMoving || Walked < Settings->StepDistance)
	{
		return; // the cheap tests first: most checks stop here
	}
	const float HalfHeight = Body->GetCapsuleComponent() ? Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
	FCollisionQueryParams Params(TEXT("PTFootprint"), /*bTraceComplex*/ true, Body);
	Params.bReturnFaceIndex = true;
	FHitResult Hit;
	const bool bHit = World->LineTraceSingleByChannel(Hit, Here, Here - FVector(0.0, 0.0, HalfHeight + 60.0), ECC_Visibility, Params);
	int32 Section = 0;
	const UMaterialInterface* Ground = bHit && Hit.GetComponent() ? Hit.GetComponent()->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex, Section) : nullptr;
	const FString GroundName = Ground ? Ground->GetName() : FString();
	const bool bSoft = !GroundName.IsEmpty() && Settings->SoftSurfaces.ContainsByPredicate([&GroundName](const FString& Word) { return GroundName.Contains(Word); });
	if (!PTFootprints::ShouldPrint(Walked, Settings->StepDistance, bSoft, bMoving))
	{
		LastPrint = Here; // off the sand: start counting again when it is back on it
		bHasLast = true;
		return;
	}
	const FVector Forward = Body->GetVelocity().GetSafeNormal2D();
	const FVector Side = FVector::CrossProduct(FVector::UpVector, Forward);
	const FVector At = Hit.ImpactPoint + Side * PTFootprints::SideOffset(Printed, Settings->PrintSize.Y * 1.4f);
	// A decal projects along its X: down onto the ground, turned to the walk.
	const FRotator Turn = FRotator(-90.f, Forward.Rotation().Yaw, 0.f);
	UDecalComponent* Print = UGameplayStatics::SpawnDecalAtLocation(World, Material, FVector(20.f, Settings->PrintSize.Y * 0.5f, Settings->PrintSize.X * 0.5f), At, Turn, Settings->LifeSeconds);
	if (Print)
	{
		// A print is small on screen from the camera above: never culled by its screen size (the default fades it away).
		Print->SetFadeScreenSize(0.f);
		Print->SetFadeOut(Settings->LifeSeconds * 0.6f, Settings->LifeSeconds * 0.4f, /*DestroyOwnerAfterFade*/ false);
		Prints.Add(Print);
	}
	Prints.RemoveAll([](const TWeakObjectPtr<UDecalComponent>& Each) { return !Each.IsValid(); });
	while (Prints.Num() > Settings->MaxPrintsPerBody)
	{
		if (UDecalComponent* Oldest = Prints[0].Get())
		{
			Oldest->DestroyComponent();
		}
		Prints.RemoveAt(0);
	}
	++Printed;
	LastPrint = Here;
	bHasLast = true;
}
