// Copyright TamerOnline. All Rights Reserved.

#include "World/PTViewOcclusion.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

void PTViewOcclusion::Diff(const TSet<int32>& Before, const TArray<int32>& Now, TArray<int32>& OutFade, TArray<int32>& OutRestore)
{
	OutFade.Reset();
	OutRestore.Reset();
	for (const int32 Index : Now)
	{
		if (!Before.Contains(Index))
		{
			OutFade.Add(Index);
		}
	}
	for (const int32 Index : Before)
	{
		if (!Now.Contains(Index))
		{
			OutRestore.Add(Index);
		}
	}
}

bool UPTViewOcclusionSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPTViewOcclusionSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() != NM_DedicatedServer)
	{
		InWorld.GetTimerManager().SetTimer(Timer, this, &ThisClass::Refresh, GetDefault<UPTViewOcclusionSettings>()->Interval, /*bLoop*/ true);
	}
}

void UPTViewOcclusionSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::Deinitialize();
}

void UPTViewOcclusionSubsystem::Refresh()
{
	UWorld* World = GetWorld();
	const UPTViewOcclusionSettings* Settings = GetDefault<UPTViewOcclusionSettings>();
	if (!World)
	{
		return;
	}
	if (!bGathered)
	{
		bGathered = true;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			TArray<UInstancedStaticMeshComponent*> Found;
			It->GetComponents(Found);
			for (UInstancedStaticMeshComponent* Component : Found)
			{
				if (Component->ComponentHasTag(Settings->CanopyTag) && Component->NumCustomDataFloats > 0)
				{
					Canopies.Add(Component);
				}
			}
		}
		if (Canopies.IsEmpty())
		{
			World->GetTimerManager().ClearTimer(Timer); // a map with no canopies: nothing to do here
			return;
		}
	}
	const APlayerController* Local = World->GetFirstPlayerController();
	const AActor* Viewed = Local ? Local->GetViewTarget() : nullptr;
	if (!Viewed)
	{
		return;
	}
	const FVector At = Viewed->GetActorLocation();
	TArray<int32> Fade;
	TArray<int32> Restore;
	for (const TWeakObjectPtr<UInstancedStaticMeshComponent>& Weak : Canopies)
	{
		UInstancedStaticMeshComponent* Component = Weak.Get();
		if (!Component)
		{
			continue;
		}
		const TArray<int32> Near = Component->GetInstancesOverlappingSphere(At, Settings->Radius, /*bSphereInWorldSpace*/ true);
		TSet<int32>& Before = Faded.FindOrAdd(Component);
		PTViewOcclusion::Diff(Before, Near, Fade, Restore);
		for (const int32 Index : Fade)
		{
			Component->SetCustomDataValue(Index, 0, 1.f, /*bMarkRenderStateDirty*/ false);
			Before.Add(Index);
		}
		for (const int32 Index : Restore)
		{
			Component->SetCustomDataValue(Index, 0, 0.f, false);
			Before.Remove(Index);
		}
		if (!Fade.IsEmpty() || !Restore.IsEmpty())
		{
			Component->MarkRenderStateDirty();
		}
	}
}
