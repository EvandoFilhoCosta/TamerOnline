// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTDexComponent.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTHostility.h"
#include "Events/PTGameplayEventSubsystem.h"
#include "Framework/PTPlayerState.h"
#include "PTGameplay.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

void FPTDexArray::PostReplicatedAdd(const TArrayView<int32>& /*AddedIndices*/, int32 /*FinalSize*/)
{
	if (Owner)
	{
		Owner->NotifyDexChanged();
	}
}

void FPTDexArray::PostReplicatedChange(const TArrayView<int32>& /*ChangedIndices*/, int32 /*FinalSize*/)
{
	if (Owner)
	{
		Owner->NotifyDexChanged();
	}
}

UPTDexComponent::UPTDexComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	Dex.Owner = this;
}

void UPTDexComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Private data (CLAUDE.md): only the owning player receives its index.
	DOREPLIFETIME_CONDITION(UPTDexComponent, Dex, COND_OwnerOnly);
}

const FPTDexEntry* UPTDexComponent::Find(int32 SpeciesId) const
{
	return Dex.Items.FindByPredicate([SpeciesId](const FPTDexEntry& Entry) { return Entry.SpeciesId == SpeciesId; });
}

bool UPTDexComponent::IsCaught(int32 SpeciesId) const
{
	const FPTDexEntry* Entry = Find(SpeciesId);
	return Entry && Entry->bCaught;
}

bool UPTDexComponent::IsCaughtShiny(int32 SpeciesId) const
{
	const FPTDexEntry* Entry = Find(SpeciesId);
	return Entry && Entry->bCaughtShiny;
}

int32 UPTDexSettings::GetStage(int32 SpeciesId) const
{
	for (const FPTDexStage& Each : Stages)
	{
		if (Each.SpeciesId == SpeciesId)
		{
			return FMath::Max(Each.Stage, 1);
		}
	}
	return 1;
}

int64 UPTDexSettings::PickRegisterXp(const TArray<int64>& ByStage, int32 Stage)
{
	return ByStage.IsEmpty() ? 0 : ByStage[FMath::Clamp(Stage - 1, 0, ByStage.Num() - 1)];
}

int64 UPTDexSettings::GetRegisterXp(int32 SpeciesId) const
{
	return PickRegisterXp(RegisterXpByStage, GetStage(SpeciesId));
}

TArray<FString> UPTDexSettings::FindPlaces(int32 SpeciesId, int32 Max) const
{
	TArray<FString> Found;
	for (const FPTDexPlace& Place : Places)
	{
		if (Found.Num() >= Max)
		{
			break;
		}
		if (Place.SpeciesId == SpeciesId && !Place.PlaceKey.IsEmpty())
		{
			Found.AddUnique(Place.PlaceKey);
		}
	}
	return Found;
}

int32 UPTDexComponent::NumCaught() const
{
	int32 Caught = 0;
	for (const FPTDexEntry& Entry : Dex.Items)
	{
		Caught += Entry.bCaught ? 1 : 0;
	}
	return Caught;
}

void UPTDexComponent::RestoreEntries(const TArray<FPTDexEntry>& Stored)
{
	for (const FPTDexEntry& Entry : Stored)
	{
		MarkSeen(Entry.SpeciesId);
		if (Entry.bCaught)
		{
			MarkCaught(Entry.SpeciesId, Entry.bCaughtShiny);
		}
		if (Entry.bRegistered)
		{
			MarkRegistered(Entry.SpeciesId);
		}
	}
}

TArray<FPTDexEntry> UPTDexComponent::GetEntries() const
{
	TArray<FPTDexEntry> Entries = Dex.Items;
	Entries.Sort([](const FPTDexEntry& A, const FPTDexEntry& B) { return A.SpeciesId < B.SpeciesId; });
	return Entries;
}

bool UPTDexComponent::IsRegistered(int32 SpeciesId) const
{
	const FPTDexEntry* Entry = Find(SpeciesId);
	return Entry && Entry->bRegistered;
}

bool UPTDexComponent::MarkRegistered(int32 SpeciesId)
{
	if (!ensureMsgf(GetOwner() && GetOwner()->HasAuthority(), TEXT("MarkRegistered is server only")))
	{
		return false;
	}
	FPTDexEntry* Entry = Dex.Items.FindByPredicate([SpeciesId](const FPTDexEntry& Each) { return Each.SpeciesId == SpeciesId; });
	if (!Entry || Entry->bRegistered)
	{
		return false; // never seen, or registered already
	}
	Entry->bRegistered = true;
	Dex.MarkItemDirty(*Entry);
	OnDexChanged.Broadcast();
	return true;
}

bool UPTDexComponent::MarkSeen(int32 SpeciesId)
{
	if (!ensureMsgf(GetOwner() && GetOwner()->HasAuthority(), TEXT("MarkSeen is server only")) || SpeciesId <= 0 || SpeciesId > MAX_uint16 || Find(SpeciesId))
	{
		return false;
	}
	FPTDexEntry& Entry = Dex.Items.AddDefaulted_GetRef();
	Entry.SpeciesId = static_cast<uint16>(SpeciesId);
	Dex.MarkItemDirty(Entry);
	OnDexChanged.Broadcast();
	UE_LOG(LogPTGameplay, Log, TEXT("Dex: %s saw species %d for the first time"), *GetNameSafe(GetOwner()), SpeciesId);
	return true;
}

bool UPTDexComponent::MarkCaught(int32 SpeciesId, bool bShiny)
{
	if (!ensureMsgf(GetOwner() && GetOwner()->HasAuthority(), TEXT("MarkCaught is server only")) || SpeciesId <= 0 || SpeciesId > MAX_uint16)
	{
		return false;
	}
	FPTDexEntry* Entry = Dex.Items.FindByPredicate([SpeciesId](const FPTDexEntry& Item) { return Item.SpeciesId == SpeciesId; });
	if (Entry && Entry->bCaught && (Entry->bCaughtShiny || !bShiny))
	{
		return false; // nothing new
	}
	if (!Entry)
	{
		Entry = &Dex.Items.AddDefaulted_GetRef();
		Entry->SpeciesId = static_cast<uint16>(SpeciesId);
	}
	const bool bFirst = !Entry->bCaught;
	Entry->bCaught = true;
	Entry->bCaughtShiny |= bShiny;
	Dex.MarkItemDirty(*Entry);
	OnDexChanged.Broadcast();
	UE_LOG(LogPTGameplay, Log, TEXT("Dex: %s registered species %d%s%s"), *GetNameSafe(GetOwner()), SpeciesId, bFirst ? TEXT(" for the first time") : TEXT(""),
		bShiny ? TEXT(" (shiny)") : TEXT(""));
	return true;
}

bool UPTDexSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPTDexSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() == NM_Client)
	{
		return;
	}
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		DamagedHandle = Events->OnDamaged().AddUObject(this, &ThisClass::HandleDamaged);
	}
}

void UPTDexSubsystem::Deinitialize()
{
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		Events->OnDamaged().Remove(DamagedHandle);
	}
	Super::Deinitialize();
}

void UPTDexSubsystem::HandleDamaged(const FPTDamagedEvent& Event)
{
	// A fight between a player's side (the trainer or its creature) and a wild creature, whoever hit whom.
	const auto Meet = [](const AActor* PlayerSide, const AActor* Other)
	{
		const APTCreatureCharacter* Wild = Cast<APTCreatureCharacter>(Other);
		if (!PlayerSide || !Wild || Wild->IsPartner())
		{
			return;
		}
		const APTPlayerState* Player = Cast<APTPlayerState>(UPTHostility::GetInfo(PlayerSide).Side);
		if (UPTDexComponent* Dex = Player ? Player->GetDex() : nullptr)
		{
			if (!Dex->IsSeen(Wild->GetSpeciesId()))
			{
				Dex->MarkSeen(Wild->GetSpeciesId());
			}
		}
	};
	Meet(Event.Attacker.Get(), Event.Victim.Get());
	Meet(Event.Victim.Get(), Event.Attacker.Get());
}
