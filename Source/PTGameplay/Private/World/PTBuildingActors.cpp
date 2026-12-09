// Copyright TamerOnline. All Rights Reserved.

#include "World/PTBuildingActors.h"
#include "Characters/PTCharacterBase.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const TCHAR* CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
}

APTAutoDoor::APTAutoDoor()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Hinge")));
	Panel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Panel"));
	Panel->SetupAttachment(GetRootComponent());
	Panel->SetMobility(EComponentMobility::Movable);
	// Only what is seen: it never blocks a body and never cuts the navmesh.
	Panel->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Panel->SetCanEverAffectNavigation(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(CubePath);
	if (Cube.Succeeded())
	{
		Panel->SetStaticMesh(Cube.Object);
	}
}

bool APTAutoDoor::ShouldOpen(float NearestDistance, float OpenDistance)
{
	return OpenDistance > 0.f && NearestDistance <= OpenDistance;
}

void APTAutoDoor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// The engine cube is 100 cm with its pivot in the middle: the leaf starts at the hinge and stands on the ground.
	Panel->SetRelativeScale3D(FVector(Width / 100.f, 0.08f, Height / 100.f));
	Apply();
}

void APTAutoDoor::BeginPlay()
{
	Super::BeginPlay();
	Panel->SetRelativeScale3D(FVector(Width / 100.f, 0.08f, Height / 100.f));
	Apply();
	if (!IsRunningDedicatedServer())
	{
		GetWorldTimerManager().SetTimer(Timer, this, &ThisClass::Check, 0.15f, true);
	}
}

void APTAutoDoor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(Timer);
	Super::EndPlay(EndPlayReason);
}

void APTAutoDoor::Check()
{
	// Measured from the middle of the doorway.
	const FVector Middle = GetActorLocation() + GetActorForwardVector() * (Width * 0.5f);
	float Nearest = TNumericLimits<float>::Max();
	for (TActorIterator<APTCharacterBase> It(GetWorld()); It; ++It)
	{
		Nearest = FMath::Min(Nearest, FVector::Dist2D(It->GetActorLocation(), Middle));
	}
	const bool bWanted = ShouldOpen(Nearest, OpenDistance);
	if (bWanted != bOpen)
	{
		bOpen = bWanted;
		Apply();
	}
}

void APTAutoDoor::Apply()
{
	const FRotator Swing(0.f, bOpen ? OpenYaw : 0.f, 0.f);
	Panel->SetRelativeRotation(Swing);
	Panel->SetRelativeLocation(Swing.RotateVector(FVector(Width * 0.5f, 0.f, 0.f)) + FVector(0.f, 0.f, Height * 0.5f));
}

APTRoofActor::APTRoofActor()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Mesh->SetCanEverAffectNavigation(false);
}

bool APTRoofActor::IsInside(const FVector& Point, const FVector& Center, const FVector2D& Extent)
{
	return FMath::Abs(Point.X - Center.X) <= Extent.X && FMath::Abs(Point.Y - Center.Y) <= Extent.Y;
}

void APTRoofActor::BeginPlay()
{
	Super::BeginPlay();
	if (!IsRunningDedicatedServer())
	{
		GetWorldTimerManager().SetTimer(Timer, this, &ThisClass::Check, 0.2f, true);
	}
}

void APTRoofActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(Timer);
	Super::EndPlay(EndPlayReason);
}

void APTRoofActor::Check()
{
	const APlayerController* Local = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	const APawn* Body = Local && Local->IsLocalController() ? Local->GetPawn() : nullptr;
	const bool bInside = Body && IsInside(Body->GetActorLocation(), GetActorLocation(), InsideExtent);
	if (IsHidden() != bInside)
	{
		SetActorHiddenInGame(bInside);
	}
}
