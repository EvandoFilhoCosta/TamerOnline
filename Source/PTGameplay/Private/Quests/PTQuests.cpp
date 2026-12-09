// Copyright TamerOnline. All Rights Reserved.

#include "Quests/PTQuests.h"
#include "SeasonPass/PTSeasonPass.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTWalletComponent.h"
#include "World/PTCapabilities.h"
#include "PTGameplay.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

void FPTQuestArray::PostReplicatedAdd(const TArrayView<int32>& /*AddedIndices*/, int32 /*FinalSize*/)
{
	if (Owner)
	{
		Owner->NotifyQuestsChanged();
	}
}

void FPTQuestArray::PostReplicatedChange(const TArrayView<int32>& /*ChangedIndices*/, int32 /*FinalSize*/)
{
	if (Owner)
	{
		Owner->NotifyQuestsChanged();
	}
}

const FPTQuestDef* UPTQuestSettings::Find(FName Id) const
{
	return Quests.FindByPredicate([Id](const FPTQuestDef& Quest) { return Quest.Id == Id; });
}

TArray<FString> UPTQuestSettings::Validate(TFunctionRef<bool(const FString&)> HasText, TFunctionRef<bool(int32)> HasItem) const
{
	TArray<FString> Problems;
	TSet<FName> Seen;
	for (const FPTQuestDef& Quest : Quests)
	{
		const FString Name = Quest.Id.ToString();
		if (Quest.Id.IsNone())
		{
			Problems.Add(TEXT("a quest with no id"));
			continue;
		}
		if (Seen.Contains(Quest.Id))
		{
			Problems.Add(FString::Printf(TEXT("%s: the id is used twice"), *Name));
		}
		Seen.Add(Quest.Id);
		if (Quest.Count < 1)
		{
			Problems.Add(FString::Printf(TEXT("%s: asks for less than one"), *Name));
		}
		if (!Quest.Requires.IsNone() && (Quest.Requires == Quest.Id || !Find(Quest.Requires)))
		{
			Problems.Add(FString::Printf(TEXT("%s: requires %s, which is not a quest before it"), *Name, *Quest.Requires.ToString()));
		}
		if (Quest.Kind == EPTQuestKind::Achievement && !Quest.Requires.IsNone())
		{
			Problems.Add(FString::Printf(TEXT("%s: an achievement is open from the start"), *Name));
		}
		if ((Quest.Goal == EPTQuestGoal::Deliver || Quest.Goal == EPTQuestGoal::Reach) && Quest.Target.IsNone())
		{
			Problems.Add(FString::Printf(TEXT("%s: this goal needs a target"), *Name));
		}
		if (Quest.Goal == EPTQuestGoal::Deliver && !HasItem(Quest.ItemId))
		{
			Problems.Add(FString::Printf(TEXT("%s: delivers item %d, which does not exist"), *Name, Quest.ItemId));
		}
		if (Quest.RewardItemCount > 0 && !HasItem(Quest.RewardItemId))
		{
			Problems.Add(FString::Printf(TEXT("%s: pays item %d, which does not exist"), *Name, Quest.RewardItemId));
		}
		if (Quest.RewardXp < 0 || Quest.RewardMoney < 0 || Quest.RewardItemCount < 0)
		{
			Problems.Add(FString::Printf(TEXT("%s: a reward below zero"), *Name));
		}
		for (const FString& Key : { Quest.TitleKey(), Quest.GoalKey() })
		{
			if (!HasText(Key))
			{
				Problems.Add(FString::Printf(TEXT("%s: no text for %s"), *Name, *Key));
			}
		}
	}
	return Problems;
}

FName PTQuests::SaveKey(FName QuestId)
{
	return FName(*FString::Printf(TEXT("quest.%s"), *QuestId.ToString()));
}

bool PTQuests::IsOpen(const FPTQuestDef& Quest, bool bDone, bool bRequiredDone)
{
	return !bDone && (Quest.Requires.IsNone() || bRequiredDone);
}

bool PTQuests::Matches(const FPTQuestDef& Quest, EPTQuestGoal Goal, FName Target)
{
	return Quest.Goal == Goal && (Quest.Target.IsNone() || Quest.Target == Target);
}

int32 PTQuests::Advance(const FPTQuestDef& Quest, int32 Count, int32 Amount, bool& bCompleted)
{
	const int32 Needed = FMath::Max(Quest.Count, 1);
	const int32 NewCount = FMath::Clamp(Count + FMath::Max(Amount, 0), 0, Needed);
	bCompleted = NewCount >= Needed;
	return NewCount;
}

FString PTQuests::PlaceKey(const FString& MapName, bool bSanctuary)
{
	return bSanctuary ? MapName + TEXT(".Town") : MapName;
}

UPTQuestComponent::UPTQuestComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	Quests.Owner = this;
}

void UPTQuestComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Private data (CLAUDE.md): only the owning player receives its quests.
	DOREPLIFETIME_CONDITION(UPTQuestComponent, Quests, COND_OwnerOnly);
}

void UPTQuestComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		// A place is not an event: a character with an open Reach quest is looked at on a slow timer (no tick).
		GetWorld()->GetTimerManager().SetTimer(ReachTimer, this, &ThisClass::CheckReach, GetDefault<UPTQuestSettings>()->ReachCheckSeconds, true);
	}
}

void UPTQuestComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReachTimer);
	}
	Super::EndPlay(EndPlayReason);
}

FPTQuestState* UPTQuestComponent::FindState(FName Id)
{
	return Quests.Items.FindByPredicate([Id](const FPTQuestState& State) { return State.Id == Id; });
}

const FPTQuestState* UPTQuestComponent::FindState(FName Id) const
{
	return Quests.Items.FindByPredicate([Id](const FPTQuestState& State) { return State.Id == Id; });
}

FPTQuestState& UPTQuestComponent::FindOrAddState(FName Id)
{
	if (FPTQuestState* State = FindState(Id))
	{
		return *State;
	}
	FPTQuestState& Added = Quests.Items.AddDefaulted_GetRef();
	Added.Id = Id;
	Quests.MarkItemDirty(Added);
	return Added;
}

bool UPTQuestComponent::IsDone(FName Id) const
{
	const FPTQuestState* State = FindState(Id);
	return State && State->bDone;
}

int32 UPTQuestComponent::GetCount(FName Id) const
{
	const FPTQuestState* State = FindState(Id);
	return State ? State->Count : 0;
}

bool UPTQuestComponent::IsOpen(const FPTQuestDef& Quest) const
{
	return PTQuests::IsOpen(Quest, IsDone(Quest.Id), IsDone(Quest.Requires));
}

TArray<const FPTQuestDef*> UPTQuestComponent::GetOpen(EPTQuestKind Kind) const
{
	TArray<const FPTQuestDef*> Open;
	for (const FPTQuestDef& Quest : GetDefault<UPTQuestSettings>()->Quests)
	{
		if (Quest.Kind == Kind && IsOpen(Quest))
		{
			Open.Add(&Quest);
		}
	}
	return Open;
}

int32 UPTQuestComponent::NumDone(EPTQuestKind Kind) const
{
	int32 Done = 0;
	for (const FPTQuestDef& Quest : GetDefault<UPTQuestSettings>()->Quests)
	{
		Done += Quest.Kind == Kind && IsDone(Quest.Id) ? 1 : 0;
	}
	return Done;
}

int32 UPTQuestComponent::Notify(EPTQuestGoal Goal, FName Target, int32 Amount)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || Amount <= 0)
	{
		return 0;
	}
	// The quests open now: one that this very happening completes does not open the next for the same happening.
	TArray<const FPTQuestDef*> Moving;
	for (const FPTQuestDef& Quest : GetDefault<UPTQuestSettings>()->Quests)
	{
		if (PTQuests::Matches(Quest, Goal, Target) && IsOpen(Quest))
		{
			Moving.Add(&Quest);
		}
	}
	TArray<const FPTQuestDef*> Finished;
	for (const FPTQuestDef* Quest : Moving)
	{
		FPTQuestState& State = FindOrAddState(Quest->Id);
		bool bCompleted = false;
		State.Count = PTQuests::Advance(*Quest, State.Count, Amount, bCompleted);
		if (bCompleted)
		{
			Complete(*Quest, State);
			Finished.Add(Quest);
		}
		Quests.MarkItemDirty(State);
	}
	// Paid only now: a reward (experience, a level) may move another quest and grow the list.
	for (const FPTQuestDef* Quest : Finished)
	{
		Pay(*Quest);
	}
	if (Moving.Num() > 0)
	{
		OnQuestsChanged.Broadcast();
	}
	return Moving.Num();
}

void UPTQuestComponent::NotifyTalk(FName DialogueId)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	Notify(EPTQuestGoal::Talk, DialogueId);

	// A delivery: all or nothing, from the bag and its backpacks only (never the depot or the mail).
	APTPlayerState* Player = Cast<APTPlayerState>(GetOwner());
	UPTInventoryComponent* Inventory = Player ? Player->GetInventory() : nullptr;
	TArray<const FPTQuestDef*> Finished;
	for (const FPTQuestDef& Quest : GetDefault<UPTQuestSettings>()->Quests)
	{
		if (!Inventory || Quest.Goal != EPTQuestGoal::Deliver || Quest.Target != DialogueId || !IsOpen(Quest))
		{
			continue;
		}
		TArray<TPair<FGuid, int32>> Carried;
		int32 Have = 0;
		for (const FPTItemInstance& Item : Inventory->GetItems())
		{
			if (Item.ItemId == Quest.ItemId && (Item.Location.Kind == EPTContainerKind::Bag || Item.Location.Kind == EPTContainerKind::Backpack))
			{
				Carried.Emplace(Item.InstanceId, Item.Count);
				Have += Item.Count;
			}
		}
		if (Have < Quest.Count)
		{
			continue;
		}
		int32 Left = Quest.Count;
		for (const TPair<FGuid, int32>& Stack : Carried)
		{
			const int32 Take = FMath::Min(Left, Stack.Value);
			if (Take > 0)
			{
				Inventory->RemoveItem(Stack.Key, Take);
				Left -= Take;
			}
		}
		UE_LOG(LogPTGameplay, Log, TEXT("Quest: %s delivered %d of item %d for %s"), *Player->GetPlayerName(), Quest.Count, Quest.ItemId, *Quest.Id.ToString());
		FPTQuestState& State = FindOrAddState(Quest.Id);
		State.Count = Quest.Count;
		Complete(Quest, State);
		Quests.MarkItemDirty(State);
		Finished.Add(&Quest);
	}
	for (const FPTQuestDef* Quest : Finished)
	{
		Pay(*Quest);
	}
	if (Finished.Num() > 0)
	{
		OnQuestsChanged.Broadcast();
	}
}

void UPTQuestComponent::Complete(const FPTQuestDef& Quest, FPTQuestState& State)
{
	State.bDone = true;
	if (APTPlayerState* Player = Cast<APTPlayerState>(GetOwner()))
	{
		// What a save keeps of a finished quest: a character flag.
		Player->SetCharacterFlag(PTQuests::SaveKey(Quest.Id));
	}
}

void UPTQuestComponent::Pay(const FPTQuestDef& Quest)
{
	APTPlayerState* Player = Cast<APTPlayerState>(GetOwner());
	if (!Player || !GetDefault<UPTQuestSettings>()->bPayRewards)
	{
		return;
	}
	const FString Reason = FString::Printf(TEXT("quest %s"), *Quest.Id.ToString());
	if (Quest.RewardXp > 0)
	{
		Player->AddTrainerXp(Quest.RewardXp, *Reason);
	}
	if (Quest.RewardMoney > 0 && Player->GetWallet())
	{
		Player->GetWallet()->Add(Quest.RewardMoney, *Reason);
	}
	int32 Mailed = 0;
	if (Quest.RewardItemCount > 0 && Player->GetInventory())
	{
		Player->GetInventory()->GrantItem(Quest.RewardItemId, Quest.RewardItemCount, FName(*Reason), &Mailed);
	}
	Player->GetSeasonPass()->Notify(TEXT("Quest"), Quest.Id);
	UE_LOG(LogPTGameplay, Log, TEXT("Quest: %s finished %s (xp %lld, money %lld, item %d x%d, %d to the mail)"), *Player->GetPlayerName(), *Quest.Id.ToString(),
		Quest.RewardXp, Quest.RewardMoney, Quest.RewardItemId, Quest.RewardItemCount, Mailed);
}

bool UPTQuestComponent::HasOpenReach() const
{
	for (const FPTQuestDef& Quest : GetDefault<UPTQuestSettings>()->Quests)
	{
		if (Quest.Goal == EPTQuestGoal::Reach && IsOpen(Quest))
		{
			return true;
		}
	}
	return false;
}

void UPTQuestComponent::CheckReach()
{
	const APTPlayerState* Player = Cast<APTPlayerState>(GetOwner());
	const APawn* Body = Player ? Player->GetPawn() : nullptr;
	const UWorld* World = GetWorld();
	if (!Body || !World || !HasOpenReach())
	{
		return;
	}
	const UPTZoneSubsystem* Zones = World->GetSubsystem<UPTZoneSubsystem>();
	const FString MapName = FPackageName::GetShortName(UWorld::RemovePIEPrefix(World->GetOutermost()->GetName()));
	Notify(EPTQuestGoal::Reach, FName(*PTQuests::PlaceKey(MapName, Zones && Zones->GetRulesAt(Body->GetActorLocation()).bSanctuary)));
}

void UPTQuestComponent::Restore(const TSet<FName>& Flags, const TMap<FName, int32>& Counters)
{
	for (const FPTQuestDef& Quest : GetDefault<UPTQuestSettings>()->Quests)
	{
		const FName Key = PTQuests::SaveKey(Quest.Id);
		const int32* Count = Counters.Find(Key);
		if (Flags.Contains(Key) || Count)
		{
			FPTQuestState& State = FindOrAddState(Quest.Id);
			State.bDone = Flags.Contains(Key);
			State.Count = State.bDone ? FMath::Max(Quest.Count, 1) : FMath::Clamp(*Count, 0, FMath::Max(Quest.Count, 1) - 1);
			Quests.MarkItemDirty(State);
		}
	}
	OnQuestsChanged.Broadcast();
}

void UPTQuestComponent::CaptureCounters(TMap<FName, int32>& OutCounters) const
{
	for (const FPTQuestState& State : Quests.Items)
	{
		if (!State.bDone && State.Count > 0)
		{
			OutCounters.Add(PTQuests::SaveKey(State.Id), State.Count);
		}
	}
}
