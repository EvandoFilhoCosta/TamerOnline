// Copyright TamerOnline. All Rights Reserved.

#include "Camera/PTOcclusionFadeComponent.h"
#include "PTFadeable.h"
#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

namespace PTOcclusionFadePrivate
{
	/** The actor itself if it implements IPTFadeable, otherwise its first component that does. */
	UObject* FindFadeable(AActor* Actor)
	{
		if (!Actor)
		{
			return nullptr;
		}
		if (Actor->Implements<UPTFadeable>())
		{
			return Actor;
		}
		return Actor->FindComponentByInterface(UPTFadeable::StaticClass());
	}

	void SetOccluding(UObject* Object, bool bOccluding)
	{
		if (IPTFadeable* Fadeable = Cast<IPTFadeable>(Object))
		{
			Fadeable->SetOccluding(bOccluding);
		}
	}
}

UPTOcclusionFadeComponent::UPTOcclusionFadeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	bAutoActivate = false;
	SetIsReplicatedByDefault(false);

	OccluderObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldStatic));
	OccluderObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldDynamic));
}

void UPTOcclusionFadeComponent::Activate(bool bReset)
{
	Super::Activate(bReset);

	if (UWorld* World = GetWorld(); World && IsActive() && CheckInterval > 0.f)
	{
		World->GetTimerManager().SetTimer(CheckTimer, this, &ThisClass::CheckOcclusion, CheckInterval, true);
	}
}

void UPTOcclusionFadeComponent::Deactivate()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CheckTimer);
	}
	ClearAll();

	Super::Deactivate();
}

void UPTOcclusionFadeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CheckTimer);
	}
	ClearAll();

	Super::EndPlay(EndPlayReason);
}

void UPTOcclusionFadeComponent::CheckOcclusion()
{
	AActor* Owner = GetOwner();
	const UCameraComponent* Camera = Owner ? Owner->FindComponentByClass<UCameraComponent>() : nullptr;
	if (!Camera)
	{
		return;
	}

	FCollisionObjectQueryParams ObjectParams;
	for (const TEnumAsByte<EObjectTypeQuery>& ObjectType : OccluderObjectTypes)
	{
		ObjectParams.AddObjectTypesToQuery(UEngineTypes::ConvertToCollisionChannel(ObjectType));
	}
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(PTOcclusionFade), false, Owner);

	// Object-type sweeps report every overlap along the way, not just the first blocking hit.
	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByObjectType(Hits, Camera->GetComponentLocation(), Owner->GetActorLocation(), FQuat::Identity,
		ObjectParams, FCollisionShape::MakeSphere(SweepRadius), QueryParams);

	TSet<TWeakObjectPtr<UObject>> NowFaded;
	for (const FHitResult& Hit : Hits)
	{
		if (UObject* Fadeable = PTOcclusionFadePrivate::FindFadeable(Hit.GetActor()))
		{
			NowFaded.Add(Fadeable);
		}
	}

	for (const TWeakObjectPtr<UObject>& Previous : Faded)
	{
		if (!NowFaded.Contains(Previous))
		{
			PTOcclusionFadePrivate::SetOccluding(Previous.Get(), false);
		}
	}
	for (const TWeakObjectPtr<UObject>& Current : NowFaded)
	{
		if (!Faded.Contains(Current))
		{
			PTOcclusionFadePrivate::SetOccluding(Current.Get(), true);
		}
	}
	Faded = MoveTemp(NowFaded);
}

void UPTOcclusionFadeComponent::ClearAll()
{
	for (const TWeakObjectPtr<UObject>& Previous : Faded)
	{
		PTOcclusionFadePrivate::SetOccluding(Previous.Get(), false);
	}
	Faded.Reset();
}
