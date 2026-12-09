// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "Subsystems/WorldSubsystem.h"
#include "PTRandomSubsystem.generated.h"

/** One roll that mattered: what for, for whom, the odds, the number drawn and what came out. */
struct FPTRollRecord
{
	FName Reason;
	FString Subject;
	/** Chance rolls: the probability asked (0-1). Range and weighted rolls: 0. */
	float Chance = 0.f;
	/** The number drawn in [0, 1). */
	float Value = 0.f;
	/** Chance rolls: it happened. Range rolls: the number picked. Weighted rolls: the index picked (INDEX_NONE = none). */
	bool bSuccess = false;
	int32 Result = 0;
	double Time = 0.0;
};

namespace PTRandom
{
	/** Does a draw of Value in [0, 1) succeed at Chance (pure)? 0 never, 1 always. */
	PTGAMEPLAY_API bool Succeeds(float Chance, float Value);

	/** The integer in Min..Max (both included) a draw of Value in [0, 1) picks (pure). */
	PTGAMEPLAY_API int32 RangeValue(int32 Min, int32 Max, float Value);

	/** The index a draw of Value in [0, 1) picks among Weights (pure); weights at or below 0 are never picked. INDEX_NONE if none can be. */
	PTGAMEPLAY_API int32 PickIndex(TConstArrayView<float> Weights, float Value);
}

/**
 * Randomness that matters (foundation F15): rolled on the server, and every roll is logged with its reason, its
 * subject, the odds and the number drawn, so a rare drop or a capture can be explained afterwards. Drops, capture,
 * rolled potential, eggs and enhancement go through here. Per-hit combat rolls (accuracy, variance) keep their own
 * stream: they are not rewards. The log goes to LogPTGameplay and to a ring of the last rolls (the tests and the staff
 * tools read it); the economy log table of Vol. 4 comes with the backend.
 */
UCLASS()
class PTGAMEPLAY_API UPTRandomSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UPTRandomSubsystem* Get(const UObject* WorldContext);

	/** Server: true with probability Chance (0-1). */
	bool RollChance(FName Reason, float Chance, const FString& Subject);

	/** Server: an integer in Min..Max, both included. */
	int32 RollRange(FName Reason, int32 Min, int32 Max, const FString& Subject);

	/** Server: an index into Weights by weight, or INDEX_NONE if no weight is above 0. */
	int32 RollWeighted(FName Reason, TConstArrayView<float> Weights, const FString& Subject);

	/** The last rolls, oldest first (up to MaxRecords). */
	const TArray<FPTRollRecord>& GetRecentRolls() const { return Records; }

	/** Tests: the same seed gives the same rolls. */
	void SetSeed(int32 Seed) { Stream.Initialize(Seed); }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

private:
	static constexpr int32 MaxRecords = 256;

	/** A draw in [0, 1), or -1 on a client (a bug: rolls that matter are the server's). */
	float Draw(FName Reason);
	void Keep(const FPTRollRecord& Record);

	FRandomStream Stream;
	TArray<FPTRollRecord> Records;
};
