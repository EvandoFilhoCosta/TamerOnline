// Copyright TamerOnline. All Rights Reserved.

#include "World/PTSignificance.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTCombatLibrary.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

TArray<bool> PTSignificance::PickNearest(TConstArrayView<float> Distances, int32 Max, float MaxDistance)
{
	TArray<int32> Order;
	for (int32 Index = 0; Index < Distances.Num(); ++Index)
	{
		if (Distances[Index] <= MaxDistance)
		{
			Order.Add(Index);
		}
	}
	Order.Sort([&Distances](int32 A, int32 B) { return Distances[A] < Distances[B]; });
	TArray<bool> Keep;
	Keep.Init(false, Distances.Num());
	for (int32 Rank = 0; Rank < FMath::Min(Order.Num(), FMath::Max(Max, 0)); ++Rank)
	{
		Keep[Order[Rank]] = true;
	}
	return Keep;
}

float PTSignificance::MovementInterval(float NearestPlayerDistance, float FarDistance, float FarInterval)
{
	return NearestPlayerDistance > FarDistance ? FMath::Max(FarInterval, 0.f) : 0.f;
}

bool UPTSignificanceSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPTSignificanceSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(Timer, FTimerDelegate::CreateUObject(this, &ThisClass::Refresh),
		GetDefault<UPTSignificanceSettings>()->Interval, /*bLoop*/ true);
}

void UPTSignificanceSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::Deinitialize();
}

void UPTSignificanceSubsystem::Refresh()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const UPTSignificanceSettings* Settings = GetDefault<UPTSignificanceSettings>();
	const bool bAuthority = World->GetNetMode() != NM_Client;
	const bool bDraws = World->GetNetMode() != NM_DedicatedServer;
	// Who looks: every player on the server (movement); the local players on a machine that draws (bars).
	TArray<FVector> Players;
	TArray<FVector> Viewers;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Controller = It->Get();
		const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
		if (!Pawn)
		{
			continue;
		}
		Players.Add(Pawn->GetActorLocation());
		if (Controller->IsLocalController())
		{
			Viewers.Add(Pawn->GetActorLocation());
		}
	}
	auto Nearest = [](const TArray<FVector>& From, const FVector& At)
	{
		float Best = TNumericLimits<float>::Max();
		for (const FVector& Each : From)
		{
			Best = FMath::Min(Best, static_cast<float>(FVector::Dist2D(Each, At)));
		}
		return Best;
	};
	TArray<APTCreatureCharacter*> Wild;
	TArray<float> ViewDistances;
	for (TActorIterator<APTCreatureCharacter> It(World); It; ++It)
	{
		APTCreatureCharacter* Creature = *It;
		if (Creature->IsPartner() || UPTCombatLibrary::IsDead(Creature))
		{
			continue; // a partner keeps everything; a fainted body has no bar and does not move
		}
		if (bAuthority && !Players.IsEmpty())
		{
			if (UCharacterMovementComponent* Movement = Creature->GetCharacterMovement())
			{
				Movement->SetComponentTickInterval(PTSignificance::MovementInterval(Nearest(Players, Creature->GetActorLocation()),
					Settings->FarMovementDistance, Settings->FarMovementTickInterval));
			}
		}
		if (bDraws && !Viewers.IsEmpty())
		{
			Wild.Add(Creature);
			ViewDistances.Add(Nearest(Viewers, Creature->GetActorLocation()));
		}
	}
	const TArray<bool> Keep = PTSignificance::PickNearest(ViewDistances, Settings->MaxVitalBars, Settings->VitalBarDistance);
	for (int32 Index = 0; Index < Wild.Num(); ++Index)
	{
		if (UWidgetComponent* Bar = Wild[Index]->GetVitalBar(); Bar && Bar->IsVisible() != Keep[Index])
		{
			Bar->SetVisibility(Keep[Index]);
		}
	}
}
