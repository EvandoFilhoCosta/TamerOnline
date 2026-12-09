// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTMoveProjectileFx.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

APTMoveProjectileFx::APTMoveProjectileFx()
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

void APTMoveProjectileFx::Fly(const FVector& Target, float Seconds)
{
	From = GetActorLocation();
	To = Target;
	Duration = FMath::Max(Seconds, 0.01f);
	StartTime = GetWorld()->GetTimeSeconds();
	// A short timer instead of a tick (CLAUDE.md): 60 steps a second for a flight of a second or less.
	GetWorldTimerManager().SetTimer(Timer, this, &ThisClass::Step, 1.f / 60.f, true);
}

void APTMoveProjectileFx::Step()
{
	const float Alpha = FMath::Clamp(static_cast<float>((GetWorld()->GetTimeSeconds() - StartTime) / Duration), 0.f, 1.f);
	// A cosmetic actor with no collision: placing it directly is fine (rule 2 is about bodies that walk).
	SetActorLocation(FMath::Lerp(From, To, Alpha));
	if (Alpha >= 1.f)
	{
		GetWorldTimerManager().ClearTimer(Timer);
		Destroy();
	}
}
