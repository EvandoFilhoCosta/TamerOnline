// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/WorldSubsystem.h"
#include "PTTrainerBattle.generated.h"

class APTCreatureCharacter;
class APTPlayerController;
class APTPlayerState;
struct FPTCreatureInstance;
struct FPTDefeatedEvent;

/** One NPC trainer, as data (rule 4; docs/gdd/treinadores.md). */
USTRUCT()
struct PTGAMEPLAY_API FPTTrainerDef
{
	GENERATED_BODY()

	/** Stable forever: a character's save keeps "trainer.<Id>" once it won. */
	UPROPERTY(config, EditAnywhere, Category = "Trainer")
	FName Id;

	/** The PTWorld String Table entry of its name ("Name.Npc_Rival"). */
	UPROPERTY(config, EditAnywhere, Category = "Trainer")
	FString NameKey;

	/** Its creatures are as strong as a partner of a trainer of this level (the trainer level layer, F6). */
	UPROPERTY(config, EditAnywhere, Category = "Trainer", meta = (ClampMin = "1"))
	int32 Level = 1;

	/** The species it sends out, one after the other. */
	UPROPERTY(config, EditAnywhere, Category = "Trainer")
	TArray<int32> Team;

	/** The rival: its first creature is the one it took after the character's choice (the "rival_<species>" flag). */
	UPROPERTY(config, EditAnywhere, Category = "Trainer")
	bool bLeadsWithRivalCreature = false;

	UPROPERTY(config, EditAnywhere, Category = "Reward")
	int64 RewardXp = 0;

	/** Some trainers also give an item (0 = none). */
	UPROPERTY(config, EditAnywhere, Category = "Reward")
	int32 RewardItemId = 0;

	UPROPERTY(config, EditAnywhere, Category = "Reward")
	int32 RewardItemCount = 0;
};

/** The NPC trainers of the game. Values live in DefaultGame.ini [/Script/PTGameplay.PTTrainerSettings]. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Trainers"))
class PTGAMEPLAY_API UPTTrainerSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere, Category = "Trainers")
	TArray<FPTTrainerDef> Trainers;

	/** A creature of the trainer appears this far from it, toward the challenger (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Fight", meta = (ClampMin = "0"))
	float SpawnDistance = 300.f;

	/** The next creature comes this long after the one before fainted (s). */
	UPROPERTY(config, EditAnywhere, Category = "Fight", meta = (ClampMin = "0"))
	float NextCreatureDelay = 1.5f;

	/** A fainted creature of the trainer leaves after this long (s): nothing to loot, nothing to catch. */
	UPROPERTY(config, EditAnywhere, Category = "Fight", meta = (ClampMin = "0"))
	float BodySeconds = 2.f;

	/** Walking this far from the trainer ends the fight as a loss (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Fight", meta = (ClampMin = "0"))
	float LeashDistance = 3000.f;

	/** How often a running fight is looked at for a loss (s). */
	UPROPERTY(config, EditAnywhere, Category = "Fight", meta = (ClampMin = "0.2"))
	float CheckSeconds = 1.f;

	const FPTTrainerDef* Find(FName Id) const;
	/** What is wrong with the list, one line each (empty = fine). */
	TArray<FString> Validate(TFunctionRef<bool(const FString&)> HasName, TFunctionRef<bool(int32)> HasSpecies, TFunctionRef<bool(int32)> HasItem) const;
};

/** The server's answer to "fight me". */
enum class EPTTrainerBattleCheck : uint8
{
	Ok,
	/** No such trainer, or one with nobody to send out: a data error or a made-up request. */
	UnknownTrainer,
	/** Once per character. */
	AlreadyBeaten,
	/** No creature of the team can fight. */
	NoCreature,
	/** This character is in a trainer fight already. */
	AlreadyFighting,
};

/** What the player is told (ClientTrainerNotice). */
enum class EPTTrainerNotice : uint8
{
	Started,
	Won,
	Lost,
	AlreadyBeaten,
	NoCreature,
};

/** Trainer fights (docs/gdd/treinadores.md): the pure rules, so the server and the tests agree. */
namespace PTTrainerBattle
{
	/** The node of a trainer's conversation shown to a character that already beat it ("after"). */
	PTGAMEPLAY_API extern const FName AfterNode;

	/** The once-per-character record of a win (APTPlayerState records). */
	PTGAMEPLAY_API FName RecordName(FName TrainerId);

	/** Who the trainer sends out: the rival's own creature first when it has one, then its list. */
	PTGAMEPLAY_API TArray<int32> MakeTeam(const FPTTrainerDef& Trainer, int32 RivalSpeciesId);

	PTGAMEPLAY_API EPTTrainerBattleCheck Check(const FPTTrainerDef* Trainer, int32 TeamSize, bool bAlreadyBeaten, bool bHasAbleCreature, bool bAlreadyFighting);

	/**
	 * Can any creature of the team fight? The one that is out counts by its body (its record is only written when it
	 * goes back to the ball); the others by their record.
	 */
	PTGAMEPLAY_API bool HasAbleCreature(const TArray<FPTCreatureInstance>& Team, const FGuid& OutInstanceId, bool bOutCreatureAlive);

	/** The challenger lost: fainted, nobody left to fight, or walked away. */
	PTGAMEPLAY_API bool HasLost(bool bTrainerBodyAlive, bool bHasAbleCreature, float DistanceToTrainer, float LeashDistance);

	PTGAMEPLAY_API const TCHAR* LexToString(EPTTrainerBattleCheck Check);
}

/**
 * Server: the trainer fights that are running (docs/gdd/treinadores.md). Each character has its own: the trainer's
 * creatures are spawned one at a time as EPTCreatureVariant::TrainerTeam bodies that only that character's side can
 * hurt or be hurt by (UPTHostility). Winning writes the record and pays; losing only ends it.
 */
UCLASS()
class PTGAMEPLAY_API UPTTrainerBattleSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UPTTrainerBattleSubsystem* Get(const UObject* WorldContext);

	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/**
	 * Player asked Npc for a fight with TrainerId (the caller checked the distance). An honest refusal (already won,
	 * no creature) is told to the player, never a Reject.
	 */
	EPTTrainerBattleCheck TryStart(APTPlayerController& Player, AActor& Npc, FName TrainerId);

	bool IsFighting(const APTPlayerController* Player) const;
	/** The trainer's creature that is out for Player, or null (between two creatures, or no fight). */
	APTCreatureCharacter* GetCurrentCreature(const APTPlayerController* Player) const;

private:
	struct FEncounter
	{
		TWeakObjectPtr<APTPlayerController> Player;
		TWeakObjectPtr<AActor> Npc;
		FPTTrainerDef Trainer;
		TArray<int32> Team;
		int32 Next = 0;
		TWeakObjectPtr<APTCreatureCharacter> Current;
	};

	FEncounter* FindEncounter(const APTPlayerController* Player);
	void SpawnNext(TWeakObjectPtr<APTPlayerController> Player);
	void HandleDefeated(const FPTDefeatedEvent& Event);
	void CheckEncounters();
	void Win(FEncounter& Encounter);
	void End(const APTPlayerController* Player);

	TArray<FEncounter> Encounters;
	FDelegateHandle DefeatedHandle;
	FTimerHandle CheckTimer;
};
