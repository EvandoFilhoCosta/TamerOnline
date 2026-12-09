// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PTSessionNotice.generated.h"

/**
 * What the server said when it sent this player away (a kick: the account logged in elsewhere, the character is in use).
 * The controller that heard it dies with the connection, so the text waits here, on the game instance, for the screen
 * the player lands on (the login screen shows it once and clears it).
 */
UCLASS()
class PTGAMEPLAY_API UPTSessionNotice : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UPTSessionNotice* Get(const UObject* WorldContext);

	void Set(const FText& InText) { Text = InText; }
	/** The waiting text (empty when there is none); it is cleared by the read. */
	FText Take();
	bool HasNotice() const { return !Text.IsEmpty(); }

private:
	FText Text;
};
