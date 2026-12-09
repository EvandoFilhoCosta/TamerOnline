// Copyright TamerOnline. All Rights Reserved.

#include "World/PTRideLook.h"

#include "Animation/AnimSequenceBase.h"
#include "Animation/Skeleton.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Creatures/PTCreatureVisualComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/RotatingMovementComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/PackageName.h"
#include "PTGameplay.h"
#include "TimerManager.h"
#include "World/PTMount.h"
#include "World/PTSurf.h"

namespace PTRideLookPrivate
{
	/** The look's own capsule (cm): the creature's feet are at its bottom. */
	constexpr float LookHalfHeight = 10.f;
}

float PTRideLook::CreatureBaseZ(EPTRideMode Mode, float HalfHeight, float CreatureHeight, float SurfSink)
{
	return Mode == EPTRideMode::Surf ? -CreatureHeight * SurfSink : -HalfHeight;
}

float PTRideLook::TrainerFeetZ(EPTRideMode Mode, float HalfHeight, float CreatureHeight, float TrainerScale, const UPTRideLookSettings& Settings)
{
	const float Back = CreatureBaseZ(Mode, HalfHeight, CreatureHeight, Settings.SurfSink) + CreatureHeight * Settings.SeatShare;
	return Back - Settings.SeatDrop * TrainerScale;
}

APTRideLook::APTRideLook(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	SetCanBeDamaged(false);
	GetCapsuleComponent()->InitCapsuleSize(10.f, PTRideLookPrivate::LookHalfHeight);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// It never moves by itself: attached to its trainer.
	GetCharacterMovement()->SetAutoActivate(false);
	GetCharacterMovement()->PrimaryComponentTick.bStartWithTickEnabled = false;
	Visual = CreateDefaultSubobject<UPTCreatureVisualComponent>(TEXT("Visual"));
}

void APTRideLook::ShowSpecies(int32 SpeciesId)
{
	Visual->ShowSpecies(SpeciesId);
}

float APTRideLook::GetDrawnHeight() const
{
	return Visual->HasVisual() ? GetMesh()->Bounds.BoxExtent.Z * 2.f : 0.f;
}

FVector APTRideLook::GetVelocity() const
{
	// The creature's legs (or wings) go at its trainer's pace.
	const AActor* Trainer = GetAttachParentActor();
	return Trainer ? Trainer->GetVelocity() : FVector::ZeroVector;
}

UPTRideLookComponent::UPTRideLookComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UPTRideLookComponent::BeginPlay()
{
	Super::BeginPlay();
	if (IsNetMode(NM_DedicatedServer))
	{
		return; // nothing to draw
	}
	GetWorld()->GetTimerManager().SetTimer(CheckTimer, this, &ThisClass::Refresh, GetDefault<UPTRideLookSettings>()->CheckSeconds, /*bLoop*/ true);
}

void UPTRideLookComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CheckTimer);
	}
	Clear();
	Super::EndPlay(EndPlayReason);
}

void UPTRideLookComponent::Refresh()
{
	const AActor* Owner = GetOwner();
	const UPTMountComponent* Mount = Owner ? Owner->FindComponentByClass<UPTMountComponent>() : nullptr;
	const UPTSurfComponent* Surf = Owner ? Owner->FindComponentByClass<UPTSurfComponent>() : nullptr;
	EPTRideMode Mode = EPTRideMode::None;
	int32 Species = 0;
	if (Mount && Mount->IsMounted())
	{
		Mode = Mount->IsFlying() ? EPTRideMode::Fly : EPTRideMode::Ride;
		Species = Mount->GetMountSpecies();
	}
	else if (Surf && Surf->GetSurfSpecies() != 0)
	{
		Mode = EPTRideMode::Surf;
		Species = Surf->GetSurfSpecies();
	}
	if (Mode != ShownMode || Species != ShownSpecies)
	{
		Show(Mode, Species);
	}
	else if (!bPlaced)
	{
		PlacePieces(); // the creature's look finished loading
	}
}

void UPTRideLookComponent::Show(EPTRideMode Mode, int32 SpeciesId)
{
	Clear();
	ShownMode = Mode;
	ShownSpecies = SpeciesId;
	ACharacter* Trainer = Cast<ACharacter>(GetOwner());
	if (Mode == EPTRideMode::None || !Trainer)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.Owner = Trainer;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags |= RF_Transient;
	APTRideLook* Spawned = GetWorld()->SpawnActor<APTRideLook>(APTRideLook::StaticClass(), Trainer->GetActorTransform(), Params);
	if (!Spawned)
	{
		return;
	}
	Spawned->AttachToComponent(Trainer->GetRootComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	Spawned->SetActorHiddenInGame(true); // until its look loaded and it stands where it belongs
	Spawned->ShowSpecies(SpeciesId);
	Look = Spawned;
	LoadPose();
	PlacePieces();
	UE_LOG(LogPTGameplay, Verbose, TEXT("%s: ride look %d (species %d)"), *GetNameSafe(Trainer), static_cast<int32>(Mode), SpeciesId);
}

void UPTRideLookComponent::PlacePieces()
{
	ACharacter* Trainer = Cast<ACharacter>(GetOwner());
	APTRideLook* Creature = Look.Get();
	const float Height = Creature ? Creature->GetDrawnHeight() : 0.f;
	if (!Trainer || !Creature || Height <= 0.f)
	{
		return; // still loading: the next check places it
	}
	const UPTRideLookSettings* Settings = GetDefault<UPTRideLookSettings>();
	const float HalfHeight = Trainer->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float CreatureBase = PTRideLook::CreatureBaseZ(ShownMode, HalfHeight, Height, Settings->SurfSink);
	Creature->SetActorRelativeLocation(FVector(0.f, 0.f, CreatureBase + PTRideLookPrivate::LookHalfHeight));
	Creature->SetActorHiddenInGame(false);
	if (USkeletalMeshComponent* Body = Trainer->GetMesh())
	{
		if (!bHasBaseOffset)
		{
			BaseMeshOffset = Body->GetRelativeLocation();
			BaseMeshRotation = Body->GetRelativeRotation();
			bHasBaseOffset = true;
		}
		const float Feet = PTRideLook::TrainerFeetZ(ShownMode, HalfHeight, Height, Body->GetRelativeScale3D().Z, *Settings);
		const FVector Offset(BaseMeshOffset.X, BaseMeshOffset.Y, Feet);
		Body->SetRelativeLocation(Offset);
		// Network smoothing puts a simulated body's mesh back at the cached offset: cache the raised one.
		Trainer->CacheInitialMeshOffset(Offset, BaseMeshRotation);
	}
	bPlaced = true;
}

void UPTRideLookComponent::LoadPose()
{
	const ACharacter* Trainer = Cast<ACharacter>(GetOwner());
	const USkeletalMesh* BodyMesh = Trainer && Trainer->GetMesh() ? Trainer->GetMesh()->GetSkeletalMeshAsset() : nullptr;
	const USkeleton* Skeleton = BodyMesh ? BodyMesh->GetSkeleton() : nullptr;
	if (!Skeleton)
	{
		return;
	}
	// The riding pose lives beside the body's skeleton, named after it (Tools/unreal/trainer_ride_pose.py); none = it stands.
	const FString PoseName = FString::Printf(TEXT("%s_%s"), *GetDefault<UPTRideLookSettings>()->RidePoseName.ToString(), *Skeleton->GetName());
	const FString Folder = FPackageName::GetLongPackagePath(Skeleton->GetPackage()->GetName());
	const FSoftObjectPath Path(FString::Printf(TEXT("%s/%s.%s"), *Folder, *PoseName, *PoseName));
	if (!FPackageName::DoesPackageExist(Path.GetLongPackageName()))
	{
		UE_LOG(LogPTGameplay, Log, TEXT("%s: no riding pose %s (Tools/unreal/trainer_ride_pose.py); the trainer stands"), *GetNameSafe(Trainer), *Path.ToString());
		return;
	}
	PoseHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Path, FStreamableDelegate::CreateWeakLambda(this, [this, Path]()
	{
		ACharacter* Rider = Cast<ACharacter>(GetOwner());
		UAnimSequenceBase* Pose = Cast<UAnimSequenceBase>(Path.ResolveObject());
		if (!Rider || !Pose || ShownMode == EPTRideMode::None)
		{
			return;
		}
		// The whole body takes the pose (a body's animation blueprint may only let a montage move its upper half): the
		// blueprint comes back when the ride ends.
		USkeletalMeshComponent* Body = Rider->GetMesh();
		if (!Body)
		{
			return;
		}
		RiderAnimClass = Body->GetAnimClass();
		Body->PlayAnimation(Pose, /*bLooping*/ true);
		bPosePlaying = true;
		UE_LOG(LogPTGameplay, Log, TEXT("%s: riding pose %s plays"), *GetNameSafe(Rider), *GetNameSafe(Pose));
	}));
}

void UPTRideLookComponent::StopPose()
{
	if (PoseHandle.IsValid())
	{
		PoseHandle->CancelHandle();
		PoseHandle.Reset();
	}
	ACharacter* Trainer = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Body = Trainer ? Trainer->GetMesh() : nullptr;
	if (Body && bPosePlaying)
	{
		Body->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		if (RiderAnimClass)
		{
			Body->SetAnimInstanceClass(RiderAnimClass);
		}
	}
	bPosePlaying = false;
	RiderAnimClass = nullptr;
}

void UPTRideLookComponent::Clear()
{
	StopPose();
	if (APTRideLook* Creature = Look.Get())
	{
		Creature->Destroy();
	}
	Look.Reset();
	if (ACharacter* Trainer = Cast<ACharacter>(GetOwner()); Trainer && bHasBaseOffset)
	{
		if (USkeletalMeshComponent* Body = Trainer->GetMesh())
		{
			Body->SetRelativeLocation(BaseMeshOffset);
			Trainer->CacheInitialMeshOffset(BaseMeshOffset, BaseMeshRotation);
		}
	}
	bHasBaseOffset = false;
	bPlaced = false;
	ShownMode = EPTRideMode::None;
	ShownSpecies = 0;
}

APTAmbientFlyers::APTAmbientFlyers(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Ring"));
	RootComponent->SetMobility(EComponentMobility::Movable);
	Turning = CreateDefaultSubobject<URotatingMovementComponent>(TEXT("Turning"));
	Turning->RotationRate = FRotator::ZeroRotator; // set from Speed and Radius at BeginPlay
}

FVector APTAmbientFlyers::GetVelocity() const
{
	// What the birds' wings read (APTRideLook asks its parent): their speed round the ring.
	return FVector(Speed, 0.f, 0.f);
}

void APTAmbientFlyers::BeginPlay()
{
	Super::BeginPlay();
	if (IsNetMode(NM_DedicatedServer) || SpeciesIds.IsEmpty())
	{
		Turning->Deactivate();
		return;
	}
	Turning->RotationRate = FRotator(0.f, FMath::RadiansToDegrees(Speed / FMath::Max(Radius, 1.f)), 0.f);
	// The same flight every run and on every machine: the spread comes from the actor's name.
	FRandomStream Stream(static_cast<int32>(GetTypeHash(GetFName())));
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FActorSpawnParameters Params;
		Params.Owner = this;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Params.ObjectFlags |= RF_Transient;
		APTRideLook* Bird = GetWorld()->SpawnActor<APTRideLook>(APTRideLook::StaticClass(), GetActorTransform(), Params);
		if (!Bird)
		{
			continue;
		}
		Bird->AttachToComponent(RootComponent, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		const float Angle = 2.f * PI * Index / Count + Stream.FRandRange(-0.3f, 0.3f);
		const float Reach = Radius + Stream.FRandRange(-Spread, Spread);
		// On the ring, flying along it (the ring turns towards +yaw: the tangent is 90 degrees ahead).
		Bird->SetActorRelativeLocation(FVector(Reach * FMath::Cos(Angle), Reach * FMath::Sin(Angle), Stream.FRandRange(-Spread, Spread) * 0.5f));
		Bird->SetActorRelativeRotation(FRotator(0.f, FMath::RadiansToDegrees(Angle) + 90.f, 0.f));
		Bird->ShowSpecies(SpeciesIds[Index % SpeciesIds.Num()]);
		Birds.Add(Bird);
	}
}

void APTAmbientFlyers::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (const TWeakObjectPtr<APTRideLook>& Bird : Birds)
	{
		if (APTRideLook* Each = Bird.Get())
		{
			Each->Destroy();
		}
	}
	Birds.Reset();
	Super::EndPlay(EndPlayReason);
}
