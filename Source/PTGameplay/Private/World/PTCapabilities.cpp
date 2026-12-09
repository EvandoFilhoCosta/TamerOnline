// Copyright TamerOnline. All Rights Reserved.

#include "World/PTCapabilities.h"
#include "Components/BoxComponent.h"
#include "Creatures/PTCreatureInstance.h"
#include "Creatures/PTSpeciesData.h"
#include "PTGameplayTags.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

void FPTZoneRules::Append(const FPTZoneRules& Other)
{
	bSanctuary |= Other.bSanctuary;
	if (Region.IsNone())
	{
		Region = Other.Region;
	}
	Forbidden.AppendTags(Other.Forbidden);
	RequiresVip.AppendTags(Other.RequiresVip);
	RequiredToEnter.AppendTags(Other.RequiredToEnter);
}

const FGameplayTagContainer& PTCapabilities::GetAll()
{
	static const FGameplayTagContainer All = FGameplayTagContainer::CreateFromArray(TArray<FGameplayTag>({ PTTags::Capability_Ride.GetTag(),
		PTTags::Capability_Surf.GetTag(), PTTags::Capability_Fly.GetTag(), PTTags::Capability_Cut.GetTag(), PTTags::Capability_RockSmash.GetTag(),
		PTTags::Capability_Headbutt.GetTag(), PTTags::Capability_Dig.GetTag(), PTTags::Capability_Teleport.GetTag(), PTTags::Capability_Dive.GetTag() }));
	return All;
}

bool PTCapabilities::SpeciesHas(const UPTSpeciesData& Species, const FGameplayTag& Capability)
{
	return Capability.IsValid() && Species.Capabilities.HasTagExact(Capability);
}

const FPTCreatureInstance* PTCapabilities::FindCreatureWith(TConstArrayView<FPTCreatureInstance> Team, const FGameplayTag& Capability, int32 TrainerLevel,
	TFunctionRef<const UPTSpeciesData*(int32)> FindSpecies)
{
	for (const FPTCreatureInstance& Record : Team)
	{
		const UPTSpeciesData* Species = FindSpecies(Record.SpeciesId);
		// A creature the trainer's level can't use yet lends it nothing (Vol. 2 ch. 12.2).
		if (Species && TrainerLevel >= Species->MinTrainerLevel && SpeciesHas(*Species, Capability))
		{
			return &Record;
		}
	}
	return nullptr;
}

EPTCapabilityCheck PTCapabilities::Check(const FGameplayTag& Capability, bool bTeamHasIt, const FPTZoneRules& Rules, bool bHasVip)
{
	if (!Capability.IsValid() || !GetAll().HasTagExact(Capability))
	{
		return EPTCapabilityCheck::UnknownCapability;
	}
	if (Rules.Forbidden.HasTagExact(Capability))
	{
		return EPTCapabilityCheck::ForbiddenHere; // said first: the place refuses it whoever asks
	}
	if (!bTeamHasIt)
	{
		return EPTCapabilityCheck::NoCreature;
	}
	return Rules.RequiresVip.HasTagExact(Capability) && !bHasVip ? EPTCapabilityCheck::NeedsVip : EPTCapabilityCheck::Allowed;
}

FGameplayTagContainer PTCapabilities::MissingToEnter(const FPTZoneRules& Rules, const FGameplayTagContainer& TeamCapabilities)
{
	FGameplayTagContainer Missing;
	for (const FGameplayTag& Needed : Rules.RequiredToEnter)
	{
		if (!TeamCapabilities.HasTagExact(Needed))
		{
			Missing.AddTag(Needed);
		}
	}
	return Missing;
}

const TCHAR* PTCapabilities::LexToString(EPTCapabilityCheck Check)
{
	switch (Check)
	{
	case EPTCapabilityCheck::Allowed: return TEXT("allowed");
	case EPTCapabilityCheck::UnknownCapability: return TEXT("unknown capability");
	case EPTCapabilityCheck::NoCreature: return TEXT("no creature of the team has it");
	case EPTCapabilityCheck::ForbiddenHere: return TEXT("forbidden in this zone");
	case EPTCapabilityCheck::NeedsVip: return TEXT("needs VIP in this zone");
	}
	return TEXT("?");
}

APTZoneRulesVolume::APTZoneRulesVolume()
{
	PrimaryActorTick.bCanEverTick = false;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision); // data only: it blocks and overlaps nothing
	Box->SetGenerateOverlapEvents(false);
	Box->SetBoxExtent(FVector(500.f, 500.f, 300.f));
	SetRootComponent(Box);
}

void APTZoneRulesVolume::SetBoxExtent(const FVector& Extent)
{
	Box->SetBoxExtent(Extent);
}

bool APTZoneRulesVolume::Contains(const FVector& Point) const
{
	const FVector Local = Box->GetComponentTransform().InverseTransformPosition(Point);
	const FVector Extent = Box->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z;
}

void APTZoneRulesVolume::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	// Game worlds only: the subsystem doesn't exist in the editor's own world.
	if (UPTZoneSubsystem* Zones = UPTZoneSubsystem::Get(this))
	{
		Zones->Register(this);
	}
}

void APTZoneRulesVolume::Destroyed()
{
	if (UPTZoneSubsystem* Zones = UPTZoneSubsystem::Get(this))
	{
		Zones->Unregister(this);
	}
	Super::Destroyed();
}

void APTZoneRulesVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPTZoneSubsystem* Zones = UPTZoneSubsystem::Get(this))
	{
		Zones->Unregister(this);
	}
	Super::EndPlay(EndPlayReason);
}

UPTZoneSubsystem* UPTZoneSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UPTZoneSubsystem>() : nullptr;
}

bool UPTZoneSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPTZoneSubsystem::Register(APTZoneRulesVolume* Zone)
{
	if (Zone)
	{
		Zones.AddUnique(Zone);
	}
}

void UPTZoneSubsystem::Unregister(APTZoneRulesVolume* Zone)
{
	Zones.Remove(Zone);
}

int32 UPTZoneSubsystem::NumZones() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<APTZoneRulesVolume>& Zone : Zones)
	{
		Count += Zone.IsValid() ? 1 : 0;
	}
	return Count;
}

FPTZoneRules UPTZoneSubsystem::GetRulesAt(const FVector& Location) const
{
	FPTZoneRules Rules;
	for (const TWeakObjectPtr<APTZoneRulesVolume>& Zone : Zones)
	{
		if (Zone.IsValid() && Zone->Contains(Location))
		{
			Rules.Append(Zone->GetRules());
		}
	}
	return Rules;
}
