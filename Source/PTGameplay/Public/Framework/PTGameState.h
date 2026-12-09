// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "PTGameState.generated.h"

/** Public world state, replicated to everyone. Empty for now; world clock, events and the like land here later. */
UCLASS()
class PTGAMEPLAY_API APTGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	APTGameState();
};
