// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTKillCredit.h"
#include "Combat/PTHostility.h"
#include "Events/PTGameplayEventSubsystem.h"
#include "PTGameplay.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"

void FPTContributionLedger::Add(const UObject* Side, int32 GroupId, float Damage, double Time)
{
	if (!Side || Damage <= 0.f)
	{
		return;
	}
	FEntry* Entry = Entries.FindByPredicate([Side](const FEntry& Other) { return Other.Side.Get() == Side; });
	if (!Entry)
	{
		Entry = &Entries.AddDefaulted_GetRef();
		Entry->Side = Side;
		Entry->FirstHitTime = Time;
	}
	Entry->GroupId = GroupId; // the group a side is in now (it may have joined a party during the fight)
	Entry->Damage += Damage;
}

float FPTContributionLedger::GetDamage(const UObject* Side) const
{
	const FEntry* Entry = Side ? Entries.FindByPredicate([Side](const FEntry& Other) { return Other.Side.Get() == Side; }) : nullptr;
	return Entry ? Entry->Damage : 0.f;
}

float FPTContributionLedger::GetShare(const FEntry& Entry) const
{
	if (Entry.GroupId == 0)
	{
		return Entry.Damage;
	}
	float Share = 0.f;
	for (const FEntry& Other : Entries)
	{
		Share += Other.GroupId == Entry.GroupId && Other.Side.IsValid() ? Other.Damage : 0.f;
	}
	return Share;
}

float FPTContributionLedger::GetTotal() const
{
	float Total = 0.f;
	for (const FEntry& Entry : Entries)
	{
		Total += Entry.Damage;
	}
	return Total;
}

const UObject* FPTContributionLedger::GetOwner() const
{
	const FEntry* Best = nullptr;
	float BestShare = 0.f;
	for (const FEntry& Entry : Entries)
	{
		if (!Entry.Side.IsValid())
		{
			continue; // left the game: its damage no longer claims anything
		}
		const float Share = GetShare(Entry);
		// The biggest group share; inside it the biggest own damage; then who hit first.
		const bool bBetter = !Best || Share > BestShare
			|| (Share == BestShare && (Entry.Damage > Best->Damage || (Entry.Damage == Best->Damage && Entry.FirstHitTime < Best->FirstHitTime)));
		if (bBetter)
		{
			Best = &Entry;
			BestShare = Share;
		}
	}
	return Best ? Best->Side.Get() : nullptr;
}

bool FPTContributionLedger::IsOwnerOrGroup(const UObject* Side) const
{
	const UObject* Owner = GetOwner();
	if (!Owner || !Side)
	{
		return false;
	}
	if (Owner == Side)
	{
		return true;
	}
	const FEntry* OwnerEntry = Entries.FindByPredicate([Owner](const FEntry& Other) { return Other.Side.Get() == Owner; });
	const FEntry* SideEntry = Entries.FindByPredicate([Side](const FEntry& Other) { return Other.Side.Get() == Side; });
	return OwnerEntry && SideEntry && OwnerEntry->GroupId != 0 && OwnerEntry->GroupId == SideEntry->GroupId;
}

UPTKillCreditSubsystem* UPTKillCreditSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UPTKillCreditSubsystem>() : nullptr;
}

bool UPTKillCreditSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPTKillCreditSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	// The server decides; clients never keep credit.
	if (InWorld.GetNetMode() == NM_Client)
	{
		return;
	}
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		DamagedHandle = Events->OnDamaged().AddUObject(this, &ThisClass::HandleDamaged);
	}
}

void UPTKillCreditSubsystem::Deinitialize()
{
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		Events->OnDamaged().Remove(DamagedHandle);
	}
	Ledgers.Reset();
	Super::Deinitialize();
}

void UPTKillCreditSubsystem::HandleDamaged(const FPTDamagedEvent& Event)
{
	if (!Event.bMiss)
	{
		Record(Event.Victim.Get(), Event.Attacker.Get(), Event.Damage);
	}
}

void UPTKillCreditSubsystem::Record(const AActor* Victim, const AActor* Attacker, float Damage)
{
	const UWorld* World = GetWorld();
	if (!Victim || !Attacker || Damage <= 0.f || !World || World->GetNetMode() == NM_Client)
	{
		return;
	}
	// The attacker's side (F9's own notion): a trainer and its creatures share one PlayerState; a wild creature has none.
	const FPTHostilityInfo Info = UPTHostility::GetInfo(Attacker);
	if (!Info.Side)
	{
		return;
	}
	// Bodies that are gone drop out as the map is touched.
	for (auto It = Ledgers.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
	}
	Ledgers.FindOrAdd(Victim).Add(Info.Side, Info.GroupId, Damage, World->GetTimeSeconds());
}

const FPTContributionLedger* UPTKillCreditSubsystem::FindLedger(const AActor* Victim) const
{
	return Victim ? Ledgers.Find(Victim) : nullptr;
}

APlayerState* UPTKillCreditSubsystem::GetOwner(const AActor* Victim) const
{
	const FPTContributionLedger* Ledger = FindLedger(Victim);
	return Ledger ? const_cast<APlayerState*>(Cast<APlayerState>(Ledger->GetOwner())) : nullptr;
}

void UPTKillCreditSubsystem::Forget(const AActor* Victim)
{
	if (Victim)
	{
		Ledgers.Remove(Victim);
	}
}
