// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DeveloperSettings.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "PTQuests.generated.h"

class UPTQuestComponent;

/** What a line of the quest list is: the gold main story, a blue side quest, or an achievement (always open). */
UENUM()
enum class EPTQuestKind : uint8
{
	Main,
	Side,
	Achievement,
};

/** What moves a quest forward. */
UENUM()
enum class EPTQuestGoal : uint8
{
	/** A conversation was opened: Target is the DialogueId. */
	Talk,
	/** A wild creature was defeated: Target is the species id as text, or None for any. */
	Defeat,
	/** Something the game names happened: "Starter", "Capture", "Buy", "Level". */
	Event,
	/** Talk to Target (a DialogueId) carrying Count of ItemId: they are taken. */
	Deliver,
	/** Stand in a place: Target is the place's key ("L_Starter", "L_Starter.Town"). */
	Reach,
};

/** One quest or achievement, as data (rule 4; docs/gdd/missoes.md). */
USTRUCT()
struct PTGAMEPLAY_API FPTQuestDef
{
	GENERATED_BODY()

	/** Stable forever: it is what a save keeps. */
	UPROPERTY(config, EditAnywhere, Category = "Quest")
	FName Id;

	UPROPERTY(config, EditAnywhere, Category = "Quest")
	EPTQuestKind Kind = EPTQuestKind::Side;

	UPROPERTY(config, EditAnywhere, Category = "Quest")
	EPTQuestGoal Goal = EPTQuestGoal::Event;

	UPROPERTY(config, EditAnywhere, Category = "Quest")
	FName Target;

	/** Deliver: the item taken. */
	UPROPERTY(config, EditAnywhere, Category = "Quest")
	int32 ItemId = 0;

	UPROPERTY(config, EditAnywhere, Category = "Quest", meta = (ClampMin = "1"))
	int32 Count = 1;

	/** The quest that must be done before this one opens (None: open from the start). */
	UPROPERTY(config, EditAnywhere, Category = "Quest")
	FName Requires;

	UPROPERTY(config, EditAnywhere, Category = "Reward")
	int64 RewardXp = 0;

	UPROPERTY(config, EditAnywhere, Category = "Reward")
	int64 RewardMoney = 0;

	UPROPERTY(config, EditAnywhere, Category = "Reward")
	int32 RewardItemId = 0;

	UPROPERTY(config, EditAnywhere, Category = "Reward")
	int32 RewardItemCount = 0;

	/** The texts are PTDialogue entries "Quest.<Id>.Title" and "Quest.<Id>.Goal". */
	FString TitleKey() const { return FString::Printf(TEXT("Quest.%s.Title"), *Id.ToString()); }
	FString GoalKey() const { return FString::Printf(TEXT("Quest.%s.Goal"), *Id.ToString()); }
};

/** The quests and achievements of the game. Values live in DefaultGame.ini [/Script/PTGameplay.PTQuestSettings]. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Quests"))
class PTGAMEPLAY_API UPTQuestSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere, Category = "Quests")
	TArray<FPTQuestDef> Quests;

	/**
	 * Finished quests pay their rewards. The acceptance battery's server turns it off outside its own quest step: its
	 * other steps count balls, items and money to the unit (like bKillXp).
	 */
	UPROPERTY(config, EditAnywhere, Category = "Quests")
	bool bPayRewards = true;

	/** How often a character with an open Reach quest is looked at (s). */
	UPROPERTY(config, EditAnywhere, Category = "Quests", meta = (ClampMin = "0.2"))
	float ReachCheckSeconds = 1.f;

	const FPTQuestDef* Find(FName Id) const;
	/** What is wrong with the list, one line each (empty = fine). */
	TArray<FString> Validate(TFunctionRef<bool(const FString&)> HasText, TFunctionRef<bool(int32)> HasItem) const;
};

/** How far a character is in one quest (owner only). */
USTRUCT()
struct FPTQuestState : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY()
	FName Id;

	UPROPERTY()
	int32 Count = 0;

	UPROPERTY()
	bool bDone = false;
};

USTRUCT()
struct FPTQuestArray : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FPTQuestState> Items;

	UPROPERTY(NotReplicated)
	TObjectPtr<UPTQuestComponent> Owner;

	void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);
	void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParams)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FPTQuestState, FPTQuestArray>(Items, DeltaParams, *this);
	}
};

template<>
struct TStructOpsTypeTraits<FPTQuestArray> : public TStructOpsTypeTraitsBase2<FPTQuestArray>
{
	enum { WithNetDeltaSerializer = true };
};

/** The pure rules of quests (the component and the tests share them). */
namespace PTQuests
{
	/** The prefix of what a save keeps: the flag "quest.<Id>" for a done quest, the counter "quest.<Id>" for a count. */
	PTGAMEPLAY_API FName SaveKey(FName QuestId);
	/** Open: not done, and what it requires is done. */
	PTGAMEPLAY_API bool IsOpen(const FPTQuestDef& Quest, bool bDone, bool bRequiredDone);
	/** Does this happening count for the quest? A quest with no Target takes any. */
	PTGAMEPLAY_API bool Matches(const FPTQuestDef& Quest, EPTQuestGoal Goal, FName Target);
	/** The new count after Amount more, never above what the quest asks; bCompleted when it got there. */
	PTGAMEPLAY_API int32 Advance(const FPTQuestDef& Quest, int32 Count, int32 Amount, bool& bCompleted);
	/** The place key the Reach goal and the HUD share: "<Map>", "<Map>.Town" inside a safe area. */
	PTGAMEPLAY_API FString PlaceKey(const FString& MapName, bool bSanctuary);
}

/**
 * A character's quests and achievements (M8, docs/gdd/missoes.md). On the PlayerState, replicated to the owner only;
 * the server is the only writer. Nothing calls it with "the quest advanced": the game says what happened (Notify) and
 * every open quest that asked for that moves. A finished quest pays at once: experience, money, and items through
 * GrantItem (what does not fit goes to the mail, like loot).
 */
UCLASS(ClassGroup = (TamerOnline))
class PTGAMEPLAY_API UPTQuestComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTQuestComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server: something happened to this character. Returns how many quests moved. */
	int32 Notify(EPTQuestGoal Goal, FName Target, int32 Amount = 1);
	/** Server: a conversation was opened. Talk quests move; a Deliver quest for it takes its items if they are there. */
	void NotifyTalk(FName DialogueId);

	/** Server, at join only: what the save kept (done quests as flags, counts as counters). */
	void Restore(const TSet<FName>& Flags, const TMap<FName, int32>& Counters);
	/** Server: the counts a save keeps (a finished quest is a character flag, set when it finishes). */
	void CaptureCounters(TMap<FName, int32>& OutCounters) const;

	bool IsDone(FName Id) const;
	int32 GetCount(FName Id) const;
	bool IsOpen(const FPTQuestDef& Quest) const;
	/** Owner and server: the open quests of a kind, in the order of the list. */
	TArray<const FPTQuestDef*> GetOpen(EPTQuestKind Kind) const;
	int32 NumDone(EPTQuestKind Kind) const;
	const TArray<FPTQuestState>& GetStates() const { return Quests.Items; }

	/** Owner and server: a count or a done mark changed. */
	FSimpleMulticastDelegate OnQuestsChanged;
	void NotifyQuestsChanged() { OnQuestsChanged.Broadcast(); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	FPTQuestState* FindState(FName Id);
	const FPTQuestState* FindState(FName Id) const;
	FPTQuestState& FindOrAddState(FName Id);
	/** Marks it done (and its flag). The reward is Pay, called when no state is being walked. */
	void Complete(const FPTQuestDef& Quest, FPTQuestState& State);
	void Pay(const FPTQuestDef& Quest);
	void CheckReach();
	bool HasOpenReach() const;

	UPROPERTY(Replicated)
	FPTQuestArray Quests;

	FTimerHandle ReachTimer;
};
