// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/WorldSubsystem.h"
#include "PTDungeon.generated.h"

class APTCreatureCharacter;
class APTPlayerController;
struct FPTDefeatedEvent;

/** The creatures that come at once in one room of a dungeon. */
USTRUCT()
struct PTGAMEPLAY_API FPTDungeonWave
{
	GENERATED_BODY()

	UPROPERTY(config, EditAnywhere, Category = "Dungeon")
	TArray<int32> Species;
};

/** One difficulty of a dungeon: how strong its creatures are and what clearing it pays. */
USTRUCT()
struct PTGAMEPLAY_API FPTDungeonTier
{
	GENERATED_BODY()

	/** The PTWorld String Table entry of its name ("Dungeon.Tier.Easy"). */
	UPROPERTY(config, EditAnywhere, Category = "Dungeon")
	FString NameKey;

	UPROPERTY(config, EditAnywhere, Category = "Dungeon", meta = (ClampMin = "1"))
	int32 Level = 1;

	UPROPERTY(config, EditAnywhere, Category = "Reward")
	int64 RewardXp = 0;

	UPROPERTY(config, EditAnywhere, Category = "Reward")
	int32 RewardItemId = 0;

	UPROPERTY(config, EditAnywhere, Category = "Reward")
	int32 RewardItemCount = 0;

	UPROPERTY(config, EditAnywhere, Category = "Reward", meta = (ClampMin = "0"))
	int32 CubeCount = 0;

	UPROPERTY(config, EditAnywhere, Category = "Reward", meta = (ClampMin = "0", ClampMax = "1"))
	float CubeExtraChance = 0.f;

	UPROPERTY(config, EditAnywhere, Category = "Reward", meta = (ClampMin = "0", ClampMax = "1"))
	float StoneChance = 0.f;

	/** What winning a run at this difficulty costs of the character's energy (ADR-033). Losing costs nothing. */
	UPROPERTY(config, EditAnywhere, Category = "Dungeon", meta = (ClampMin = "0"))
	int32 EnergyCost = 0;
};

/** One dungeon, as data (rule 4; docs/gdd/masmorras.md). */
USTRUCT()
struct PTGAMEPLAY_API FPTDungeonDef
{
	GENERATED_BODY()

	/** Stable forever. */
	UPROPERTY(config, EditAnywhere, Category = "Dungeon")
	FName Id;

	/** The PTWorld String Table entry of its name ("Name.Dungeon_Test"). */
	UPROPERTY(config, EditAnywhere, Category = "Dungeon")
	FString NameKey;

	/** Cube element leaf name; empty dungeons give no cubes. */
	UPROPERTY(config, EditAnywhere, Category = "Reward")
	FString Element;

	/**
	 * The DungeonId of the keeper that opens this dungeon; none = a keeper of its own Id. Several dungeons may share an
	 * entrance: the keeper then asks which one first (the test keeper opens one per element).
	 */
	UPROPERTY(config, EditAnywhere, Category = "Dungeon")
	FName Entrance;

	FName GetEntrance() const { return Entrance.IsNone() ? Id : Entrance; }

	/** Its creatures are as strong as a partner of a trainer of this level (the trainer level layer, F6). */
	UPROPERTY(config, EditAnywhere, Category = "Dungeon", meta = (ClampMin = "1"))
	int32 Level = 1;

	/** One after the other; the last one is the boss's. */
	UPROPERTY(config, EditAnywhere, Category = "Dungeon")
	TArray<FPTDungeonWave> Waves;

	UPROPERTY(config, EditAnywhere, Category = "Reward")
	int64 RewardXp = 0;

	UPROPERTY(config, EditAnywhere, Category = "Reward")
	int32 RewardItemId = 0;

	UPROPERTY(config, EditAnywhere, Category = "Reward")
	int32 RewardItemCount = 0;

	/**
	 * The difficulties the entrance offers (the owner, 2026-10-13: Easy, Medium, Hard, Extreme), each with its own level
	 * and reward. Empty = one difficulty, the Level and Reward above.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Dungeon")
	TArray<FPTDungeonTier> Tiers;

	int32 NumTiers() const { return FMath::Max(Tiers.Num(), 1); }
	/** The difficulty at Index (the dungeon's own numbers when it lists none). False for an index it does not have. */
	bool GetTier(int32 Index, FPTDungeonTier& OutTier) const;
};

/** The dungeons of the game. Values live in DefaultGame.ini [/Script/PTGameplay.PTDungeonSettings]. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Dungeons"))
class PTGAMEPLAY_API UPTDungeonSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere, Category = "Dungeons")
	TArray<FPTDungeonDef> Dungeons;

	/** Evolution stone item ids a won run may pick from. */
	UPROPERTY(config, EditAnywhere, Category = "Dungeons")
	TArray<int32> StoneItemIds;

	/** The most energy a character holds (ADR-033 section 4). */
	UPROPERTY(config, EditAnywhere, Category = "Energy", meta = (ClampMin = "1"))
	int32 MaxEnergy = 100;

	/** One point of energy comes back every this many minutes, playing or not. */
	UPROPERTY(config, EditAnywhere, Category = "Energy", meta = (ClampMin = "1"))
	int32 EnergyMinutesPerPoint = 12;

	/** A wave appears in a ring this far from the middle of the room (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Run", meta = (ClampMin = "100"))
	float SpawnRadius = 700.f;

	/** The next wave comes this long after the last creature of the one before fainted (s). */
	UPROPERTY(config, EditAnywhere, Category = "Run", meta = (ClampMin = "0"))
	float NextWaveDelay = 2.5f;

	/** Going this far from the middle of the room ends the run as a loss (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Run", meta = (ClampMin = "0"))
	float LeashDistance = 4000.f;

	/** How often a run is looked at (the next creature of the team, a loss) (s). */
	UPROPERTY(config, EditAnywhere, Category = "Run", meta = (ClampMin = "0.2"))
	float CheckSeconds = 1.f;

	/**
	 * Rooms in a row (2026-10-14): each wave waits in the next room, this far on from the one before along the way in
	 * (cm). The player walks there; the wave comes when its body is within RoomEnterRadius of the room's middle.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Run", meta = (ClampMin = "0"))
	float RoomSpacing = 1400.f;

	UPROPERTY(config, EditAnywhere, Category = "Run", meta = (ClampMin = "50"))
	float RoomEnterRadius = 500.f;

	/** The last wave's first creature is the possessed boss: this many levels above the difficulty's. */
	UPROPERTY(config, EditAnywhere, Category = "Run", meta = (ClampMin = "0"))
	int32 BossExtraLevels = 2;

	/** The colour of the mark on the next room (cosmetic, local). */
	UPROPERTY(config, EditAnywhere, Category = "Run")
	FLinearColor RoomMarkerColor = FLinearColor(1.f, 0.8f, 0.3f, 1.f);

	const FPTDungeonDef* Find(FName Id) const;
	/** The ids of the dungeons a keeper of this DungeonId opens, in the list's order. */
	TArray<FName> FindAtEntrance(FName EntranceId) const;
	/** What is wrong with the list, one line each (empty = fine). */
	TArray<FString> Validate(TFunctionRef<bool(const FString&)> HasName, TFunctionRef<bool(int32)> HasSpecies, TFunctionRef<bool(int32)> HasItem) const;
};

/** The server's answer to "let me in". */
enum class EPTDungeonCheck : uint8
{
	Ok,
	/** No such dungeon, or one with nothing in it. */
	UnknownDungeon,
	/** No creature of the team can fight. */
	NoCreature,
	/** This character is in a dungeon run (or a trainer fight) already. */
	Busy,
	/** A difficulty the dungeon does not have. */
	UnknownTier,
};

/** What the player is told (ClientDungeonNotice). */
enum class EPTDungeonNotice : uint8
{
	/** A wave came: Wave of Waves. */
	Wave,
	Won,
	Lost,
	NoCreature,
	/** Not enough energy for the difficulty: Wave is its cost, Waves what the character has. */
	NoEnergy,
	/** A room is cleared: walk on to the next one (Wave of Waves is the next room). */
	NextRoom,
};

/** Dungeon runs (docs/gdd/masmorras.md): the pure rules. */
/**
 * A character's dungeon energy (ADR-033 section 4), pure: what was left at a moment (in whole minutes since 1970) and
 * what it is now. Nothing ticks: the amount is worked out when someone asks.
 */
namespace PTEnergy
{
	/** What Stored at StoredAtMinute is at NowMinute. A character that never spent any (StoredAtMinute 0) is full. */
	PTGAMEPLAY_API int32 Current(int32 Stored, int32 StoredAtMinute, int32 NowMinute, int32 Max, int32 MinutesPerPoint);
	/**
	 * Takes Cost at NowMinute. False (and nothing changes) when there is not enough. The minutes already waited toward
	 * the next point are kept.
	 */
	PTGAMEPLAY_API bool Spend(int32& Stored, int32& StoredAtMinute, int32 Cost, int32 NowMinute, int32 Max, int32 MinutesPerPoint);
	/** The minute of now (UTC). */
	PTGAMEPLAY_API int32 NowMinute();
}

namespace PTDungeon
{
	PTGAMEPLAY_API EPTDungeonCheck Check(const FPTDungeonDef* Dungeon, bool bHasAbleCreature, bool bBusy, int32 Tier = 0);

	/** Where creature Index of Count stands when a wave appears: on a ring around the middle, evenly spaced (pure). */
	PTGAMEPLAY_API FVector SpawnPoint(const FVector& Middle, int32 Index, int32 Count, float Radius, float StartDegrees = 0.f);

	/** The run is lost: nobody left able to fight, or the player went away (pure). */
	PTGAMEPLAY_API bool HasLost(bool bHasAbleCreature, float DistanceFromMiddle, float LeashDistance);
	/** The middle of room Room (from 0): the first room, then Spacing further along Direction each (pure). */
	PTGAMEPLAY_API FVector RoomMiddle(const FVector& First, const FVector& Direction, int32 Room, float Spacing);
	/** The level of a wave's creature: the difficulty's, and the boss (first of the last wave) BossExtraLevels above. */
	PTGAMEPLAY_API int32 CreatureLevel(int32 TierLevel, int32 Wave, int32 Waves, int32 IndexInWave, int32 BossExtraLevels);
	/** The first creature of the last wave is the possessed boss. */
	PTGAMEPLAY_API bool IsBoss(int32 Wave, int32 Waves, int32 IndexInWave);

	PTGAMEPLAY_API const TCHAR* LexToString(EPTDungeonCheck Check);
}

/**
 * Server: the dungeon runs that are going (docs/gdd/masmorras.md). A run belongs to one character: the player steers
 * its creature (direct control: the trainer is hidden), the waves come one after the other as encounter creatures
 * (EPTCreatureVariant::TrainerTeam: only that character's side fights them), the last wave beaten pays the reward. A
 * creature that faints is replaced by the next one of the team; with none left the run is lost and nothing is paid.
 * A run may be repeated.
 */
UCLASS()
class PTGAMEPLAY_API UPTDungeonSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UPTDungeonSubsystem* Get(const UObject* WorldContext);

	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/**
	 * Player asked for a run of DungeonId at difficulty Tier with its room around Middle: the trainer is taken there
	 * (and back to where it stood when the run ends). An honest refusal is told to the player. A player in a party
	 * takes in every member in the same region who can go (an able creature, the energy, not busy); each one is told
	 * why not otherwise, and each one pays its own energy at the win (the owner, 19/10).
	 */
	EPTDungeonCheck TryStart(APTPlayerController& Player, const FVector& Middle, FName DungeonId, int32 Tier = 0);

	bool IsRunning(const APTPlayerController* Player) const;
	/** The wave Player is at (from 1), or 0. */
	int32 GetWave(const APTPlayerController* Player) const;
	/** The creatures of the current wave still standing against Player. */
	TArray<APTCreatureCharacter*> GetAlive(const APTPlayerController* Player) const;
	/** Server: ends Player's run with nothing paid (it left, a staff command); a member who is not the leader only leaves it. */
	void Abandon(APTPlayerController& Player);
	/** The players of Player's run: its leader first, then the party members who came in. */
	TArray<APTPlayerController*> GetRunners(const APTPlayerController* Player) const;

private:
	/** A party member who came in with the leader, and where it stood. */
	struct FRunMember
	{
		TWeakObjectPtr<APTPlayerController> Player;
		FVector Return = FVector::ZeroVector;
	};

	struct FRun
	{
		FGuid EventId = FGuid::NewGuid();
		/** The leader: the one who asked (or the next member when it is out). */
		TWeakObjectPtr<APTPlayerController> Player;
		TArray<FRunMember> Members;
		FVector Middle = FVector::ZeroVector;
		FPTDungeonDef Dungeon;
		FPTDungeonTier Tier;
		int32 TierIndex = 0;
		/** Where the trainer stood when it went in: it comes back there. */
		FVector Return = FVector::ZeroVector;
		int32 Wave = 0; // the index of the wave that is out, or that comes next while bBetweenWaves
		bool bBetweenWaves = true;
		/** The way in (from where the trainer stood to the first room) and the room of the wave that is out or next. */
		FVector Direction = FVector::ForwardVector;
		FVector Room = FVector::ZeroVector;
		/** The next wave waits for the player to walk into its room, and not before this time. */
		bool bWaitingForPlayer = false;
		double ReadyAt = 0.0;
		TArray<TWeakObjectPtr<APTCreatureCharacter>> Alive;
	};

	FRun* FindRun(const APTPlayerController* Player);
	static TArray<APTPlayerController*> Everyone(const FRun& Run);
	/** Is Player still able to stay in the run whose current room is Room? */
	bool StaysIn(const APTPlayerController* Player, const FVector& Room) const;
	void SpawnWave(TWeakObjectPtr<APTPlayerController> Player);
	void HandleDefeated(const FPTDefeatedEvent& Event);
	void CheckRuns();
	/** Ends the run of Player (a member who loses only leaves it). */
	void Finish(const APTPlayerController* Player, bool bWon);
	void FinishRun(int32 Index, bool bWon);
	/** One player out of the room: back where it stood; on a win, its own reward and its own energy. */
	void EndFor(APTPlayerController* Owner, const FVector& Return, const FPTDungeonDef& Dungeon, const FPTDungeonTier& Tier, int32 TierIndex, bool bWon);

	TArray<FRun> Runs;
	FDelegateHandle DefeatedHandle;
	FTimerHandle CheckTimer;
};
