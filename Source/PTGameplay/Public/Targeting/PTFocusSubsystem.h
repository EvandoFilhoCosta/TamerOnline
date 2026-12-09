// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Targeting/PTFocusCandidate.h"
#include "PTFocusSubsystem.generated.h"

/**
 * The registry of focus candidates per channel (ADR-008). Candidates add themselves on BeginPlay and leave on
 * EndPlay, so the focus never needs overlap queries. Weak pointers: a destroyed candidate simply drops out.
 */
UCLASS()
class PTGAMEPLAY_API UPTFocusSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Candidate must implement IPTFocusCandidate. */
	void Register(EPTFocusChannel Channel, UObject* Candidate);
	void Unregister(EPTFocusChannel Channel, UObject* Candidate);

	/** The live candidates of a channel (stale entries are pruned first). */
	TArray<IPTFocusCandidate*> GetCandidates(EPTFocusChannel Channel);

private:
	TArray<TWeakObjectPtr<UObject>> Candidates[static_cast<int32>(EPTFocusChannel::Count)];
};
