// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "PTGameplayEventSubsystem.generated.h"

// Foundation F11: typed gameplay events (ADR-006). Published on the server; systems (death, quests, achievements, kill
// credit, telemetry) subscribe instead of being called directly by the system that caused the event.

/** An attack resolved against a body: a hit (Damage > 0, or 0 against an immune target) or a miss. */
struct FPTDamagedEvent
{
	/** Null for world damage (traps, GM). */
	TWeakObjectPtr<AActor> Attacker;
	TWeakObjectPtr<AActor> Victim;
	float Damage = 0.f;
	bool bMiss = false;
	/** The move's Type.* tag, if any. */
	FGameplayTag MoveType;
};

/** A body reached 0 health. */
struct FPTDefeatedEvent
{
	TWeakObjectPtr<AActor> Attacker;
	TWeakObjectPtr<AActor> Victim;
};

// Declared now so the data shapes exist from day one; published by their systems later.
/** A creature was captured (M4). */
struct FPTCapturedEvent
{
	TWeakObjectPtr<AActor> Trainer;
	TWeakObjectPtr<AActor> Creature;
};

/** A creature evolved (M4). */
struct FPTEvolvedEvent
{
	TWeakObjectPtr<AActor> Creature;
	FPrimaryAssetId FromSpecies;
	FPrimaryAssetId ToSpecies;
};

/** Loot was taken from a defeated body (M4, with kill credit). */
struct FPTLootedEvent
{
	TWeakObjectPtr<AActor> Looter;
	TWeakObjectPtr<AActor> Source;
};

/** A quest was completed (M6). */
struct FPTQuestCompletedEvent
{
	TWeakObjectPtr<AActor> Trainer;
	FPrimaryAssetId Quest;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FPTOnDamaged, const FPTDamagedEvent&);
DECLARE_MULTICAST_DELEGATE_OneParam(FPTOnDefeated, const FPTDefeatedEvent&);
DECLARE_MULTICAST_DELEGATE_OneParam(FPTOnCaptured, const FPTCapturedEvent&);
DECLARE_MULTICAST_DELEGATE_OneParam(FPTOnEvolved, const FPTEvolvedEvent&);
DECLARE_MULTICAST_DELEGATE_OneParam(FPTOnLooted, const FPTLootedEvent&);
DECLARE_MULTICAST_DELEGATE_OneParam(FPTOnQuestCompleted, const FPTQuestCompletedEvent&);

/**
 * The gameplay event bus of one world. One multicast per event type: subscribe with OnX().AddUObject/AddLambda (keep
 * the handle) and unsubscribe with OnX().Remove(Handle). Publish only on the server.
 */
UCLASS()
class PTGAMEPLAY_API UPTGameplayEventSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UPTGameplayEventSubsystem* Get(const UObject* WorldContext);

	FPTOnDamaged& OnDamaged() { return Damaged; }
	FPTOnDefeated& OnDefeated() { return Defeated; }
	FPTOnCaptured& OnCaptured() { return Captured; }
	FPTOnEvolved& OnEvolved() { return Evolved; }
	FPTOnLooted& OnLooted() { return Looted; }
	FPTOnQuestCompleted& OnQuestCompleted() { return QuestCompleted; }

	void Publish(const FPTDamagedEvent& Event);
	void Publish(const FPTDefeatedEvent& Event);
	void Publish(const FPTCapturedEvent& Event);
	void Publish(const FPTEvolvedEvent& Event);
	void Publish(const FPTLootedEvent& Event);
	void Publish(const FPTQuestCompletedEvent& Event);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Events are decided by the server; a publish anywhere else is a bug. */
	bool CanPublish(const TCHAR* EventName) const;

	FPTOnDamaged Damaged;
	FPTOnDefeated Defeated;
	FPTOnCaptured Captured;
	FPTOnEvolved Evolved;
	FPTOnLooted Looted;
	FPTOnQuestCompleted QuestCompleted;
};
