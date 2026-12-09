// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Attributes/PTDefenseSet.h"
#include "Attributes/PTManaSet.h"
#include "Attributes/PTOffenseSet.h"
#include "Attributes/PTMovementSet.h"
#include "Attributes/PTVitalSet.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

/** A standalone game world for one test (the pattern of the engine's GameplayEffectTests). Destroyed with the object. */
struct FPTTestWorld
{
	FPTTestWorld()
		: InitialFrameCounter(GFrameCounter)
	{
		World = UWorld::CreateWorld(EWorldType::Game, false);
		FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
		Context.SetCurrentWorld(World);
		FURL URL;
		World->InitializeActorsForPlay(URL);
		World->BeginPlay();
	}

	~FPTTestWorld()
	{
		World->EndPlay(EEndPlayReason::Quit);
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
		GFrameCounter = InitialFrameCounter;
	}

	/** A plain actor with an ASC and every attribute set (a creature's, ADR-011) (authority, not networked). */
	UAbilitySystemComponent* SpawnAbilityActor()
	{
		AActor* Actor = World->SpawnActor<AActor>();
		UAbilitySystemComponent* ASC = NewObject<UAbilitySystemComponent>(Actor, TEXT("AbilitySystem"));
		ASC->RegisterComponent();
		ASC->AddSpawnedAttribute(NewObject<UPTVitalSet>(Actor));
		ASC->AddSpawnedAttribute(NewObject<UPTManaSet>(Actor));
		ASC->AddSpawnedAttribute(NewObject<UPTDefenseSet>(Actor));
		ASC->AddSpawnedAttribute(NewObject<UPTOffenseSet>(Actor));
		ASC->AddSpawnedAttribute(NewObject<UPTMovementSet>(Actor));
		ASC->InitAbilityActorInfo(Actor, Actor);
		return ASC;
	}

	/** A plain actor with a trainer's attribute sets only: vital, defense, movement (ADR-011). */
	UAbilitySystemComponent* SpawnTrainerAbilityActor()
	{
		AActor* Actor = World->SpawnActor<AActor>();
		UAbilitySystemComponent* ASC = NewObject<UAbilitySystemComponent>(Actor, TEXT("AbilitySystem"));
		ASC->RegisterComponent();
		ASC->AddSpawnedAttribute(NewObject<UPTVitalSet>(Actor));
		ASC->AddSpawnedAttribute(NewObject<UPTDefenseSet>(Actor));
		ASC->AddSpawnedAttribute(NewObject<UPTMovementSet>(Actor));
		ASC->InitAbilityActorInfo(Actor, Actor);
		return ASC;
	}

	/** Advances the world (timers: effect durations, periods) in 0.1 s steps, like the engine's GE tests. */
	void TickWorld(float Seconds)
	{
		constexpr float Step = 0.1f;
		while (Seconds > UE_KINDA_SMALL_NUMBER)
		{
			const float Delta = FMath::Min(Seconds, Step);
			World->Tick(ELevelTick::LEVELTICK_All, Delta);
			Seconds -= Delta;
			++GFrameCounter; // the timer manager ticks once per frame
		}
	}

	UWorld* World = nullptr;
	uint64 InitialFrameCounter = 0;
};

#endif // WITH_DEV_AUTOMATION_TESTS
