// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DeveloperSettings.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "PTSeasonPass.generated.h"

USTRUCT()
struct PTGAMEPLAY_API FPTPassXpRule
{
	GENERATED_BODY()

	UPROPERTY(config, EditAnywhere)
	FName Source;

	UPROPERTY(config, EditAnywhere)
	int32 Xp = 0;

	/** Zero means unlimited. Counts are kept for the whole season. */
	UPROPERTY(config, EditAnywhere)
	int32 Limit = 0;
};

USTRUCT()
struct PTGAMEPLAY_API FPTPassReward
{
	GENERATED_BODY()

	UPROPERTY(config, EditAnywhere)
	int32 Level = 1;

	UPROPERTY(config, EditAnywhere)
	int32 ItemId = 0;

	UPROPERTY(config, EditAnywhere)
	int32 Count = 1;
};

USTRUCT()
struct PTGAMEPLAY_API FPTSeasonPassDef
{
	GENERATED_BODY()

	UPROPERTY(config, EditAnywhere)
	FName SeasonId;

	UPROPERTY(config, EditAnywhere)
	FString NameKey;

	UPROPERTY(config, EditAnywhere)
	FDateTime StartsAtUtc;

	UPROPERTY(config, EditAnywhere)
	FDateTime EndsAtUtc;

	UPROPERTY(config, EditAnywhere)
	TArray<int32> LevelXpThresholds;

	UPROPERTY(config, EditAnywhere)
	TArray<FPTPassXpRule> XpRules;

	/** One item reward per free level; level is its stable reward id. */
	UPROPERTY(config, EditAnywhere)
	TArray<FPTPassReward> Rewards;
};

UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Season Pass"))
class PTGAMEPLAY_API UPTSeasonPassSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere)
	TArray<FPTSeasonPassDef> Seasons;

	const FPTSeasonPassDef* Find(FName Id) const;
	const FPTSeasonPassDef* Active(FDateTime Now) const;
};

namespace PTSeasonPass
{
	PTGAMEPLAY_API bool InWindow(const FPTSeasonPassDef& Season, FDateTime Now);
	PTGAMEPLAY_API int32 Level(const FPTSeasonPassDef& Season, int32 Xp);
	PTGAMEPLAY_API int32 AddXp(const FPTSeasonPassDef& Season, int32 Xp, int32 Amount);
	PTGAMEPLAY_API bool CanClaim(const FPTSeasonPassDef& Season, int32 Xp, int32 Level,
		bool bClaimed, FDateTime Now);
	PTGAMEPLAY_API FName Key(FName Season, const FString& Suffix);
	/** A server-lifetime id plus actor path: two sessions never reuse a defeat id. */
	PTGAMEPLAY_API FName DefeatId(const AActor& Victim);
}

USTRUCT()
struct FPTPassCounter : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY()
	FName Key;

	UPROPERTY()
	int32 Value = 0;
};

USTRUCT()
struct FPTPassCounters : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FPTPassCounter> Items;

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& Params)
	{
		return FastArrayDeltaSerialize<FPTPassCounter, FPTPassCounters>(Items, Params, *this);
	}
};

template<>
struct TStructOpsTypeTraits<FPTPassCounters> : public TStructOpsTypeTraitsBase2<FPTPassCounters>
{
	enum { WithNetDeltaSerializer = true };
};

/** Server event sink. No client amount, level or premium entitlement is accepted. */
UCLASS(ClassGroup = (TamerOnline))
class PTGAMEPLAY_API UPTSeasonPassComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTSeasonPassComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	bool Notify(FName Source, FName EventId);
	bool Claim(FName SeasonId, int32 Level);
	int32 Read(FName Key) const;
	int32 Xp(FName Season) const;
	bool Claimed(FName Season, int32 Level) const;
	FDateTime NowUtc() const;
	void CaptureCounters(TMap<FName, int32>& Out) const;
	void Restore(const TMap<FName, int32>& Saved);

protected:
	virtual void BeginPlay() override;

private:
	void Write(FName Key, int32 Value);
	TMap<FName, int32> ServerCounters;
	bool bGrantInProgress = false;

	UPROPERTY(Replicated)
	int64 ClockUnix = 0;

	UPROPERTY(Replicated)
	double ClockWorldSeconds = 0.0;

	UPROPERTY(Replicated)
	FPTPassCounters Counters;
};
