// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PTCitizenship.generated.h"

/** One city whose citizenship is sold (ids stable forever). */
USTRUCT()
struct FPTCitizenshipCity
{
	GENERATED_BODY()

	UPROPERTY(config, EditAnywhere, Category = "Citizenship")
	FName CityId;

	/** What one purchase costs (bought again every time, even for a city held before: the owner, 20/10). */
	UPROPERTY(config, EditAnywhere, Category = "Citizenship", meta = (ClampMin = "0"))
	int64 Price = 0;
};

/**
 * Respawn citizenship (ADR-035 decision 10, the owner's answer of 20/10): an NPC of each city sells it; with it a
 * fainted trainer comes back at that city's Center. [/Script/PTGameplay.PTCitizenshipSettings]. PROVISIONAL prices.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Citizenship"))
class PTGAMEPLAY_API UPTCitizenshipSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere, Category = "Citizenship")
	TArray<FPTCitizenshipCity> Cities;

	/** Whether a heal at a Center also moves the respawn there (the owner, 20/10: no, only citizenship does). */
	UPROPERTY(config, EditAnywhere, Category = "Citizenship")
	bool bHealSetsRespawn = false;

	const FPTCitizenshipCity* Find(FName CityId) const { return Cities.FindByPredicate([CityId](const FPTCitizenshipCity& City) { return City.CityId == CityId; }); }
};

enum class EPTCitizenshipCheck : uint8
{
	Ok,
	UnknownCity,
	NotEnoughMoney,
};

namespace PTCitizenship
{
	/** Pure (PT.Gameplay.World.Citizenship). A price of 0 is free. */
	PTGAMEPLAY_API EPTCitizenshipCheck Check(const FPTCitizenshipCity* City, bool bHasCenter, int64 Balance);
}
