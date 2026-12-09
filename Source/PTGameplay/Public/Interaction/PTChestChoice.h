// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PTChestChoice.generated.h"

/** One chest of a choice group (docs/gdd/interacao.md §6): what it holds. Its place in the group is its order. */
USTRUCT()
struct PTGAMEPLAY_API FPTChestChoice
{
	GENERATED_BODY()

	/** The group the chest belongs to; stable forever (it is what a character keeps). */
	UPROPERTY(config, EditAnywhere, Category = "Chest")
	FName Group;

	/** Its name: a PTWorld String Table key ("Chest.<Group>.<n>"). */
	UPROPERTY(config, EditAnywhere, Category = "Chest")
	FString NameKey;

	UPROPERTY(config, EditAnywhere, Category = "Chest")
	int32 ItemId = 0;

	UPROPERTY(config, EditAnywhere, Category = "Chest", meta = (ClampMin = "0"))
	int32 ItemCount = 0;

	UPROPERTY(config, EditAnywhere, Category = "Chest", meta = (ClampMin = "0"))
	int64 Money = 0;

	UPROPERTY(config, EditAnywhere, Category = "Chest", meta = (ClampMin = "0"))
	int64 Xp = 0;
};

/** The choice chests ("take one of three"). Values live in DefaultGame.ini [/Script/PTGameplay.PTChestSettings]. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Chests"))
class PTGAMEPLAY_API UPTChestSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** One line per chest; the chests of a group in their order (the first is option 0). */
	UPROPERTY(config, EditAnywhere, Category = "Chests")
	TArray<FPTChestChoice> Choices;

	/** The chests of Group, in order. */
	TArray<const FPTChestChoice*> GetGroup(FName Group) const;
};

enum class EPTChestCheck : uint8
{
	Ok,
	/** Not near a chest of that group (a Reject). */
	NotNear,
	/** No such chest in the group (a Reject). */
	NoOption,
	/** This character already took one (honest: a second click; the server only shows it again). */
	AlreadyChosen,
};

/** The pure rules of choice chests (the controller and the tests share them). */
namespace PTChests
{
	/** The character's record of a group: present once it took one. */
	PTGAMEPLAY_API FName GroupRecord(FName Group);
	/** The record of which chest it took. */
	PTGAMEPLAY_API FName OptionRecord(FName Group, int32 Option);
	PTGAMEPLAY_API EPTChestCheck Check(bool bNear, bool bAlreadyChosen, int32 Option, int32 NumOptions);
	/** Which chest of the group the records say was taken (INDEX_NONE: none). */
	PTGAMEPLAY_API int32 FindChosen(FName Group, int32 NumOptions, TFunctionRef<bool(FName)> HasRecord);
}
