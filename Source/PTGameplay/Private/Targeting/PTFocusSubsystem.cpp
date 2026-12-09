// Copyright TamerOnline. All Rights Reserved.

#include "Targeting/PTFocusSubsystem.h"

void UPTFocusSubsystem::Register(EPTFocusChannel Channel, UObject* Candidate)
{
	if (Candidate && Cast<IPTFocusCandidate>(Candidate) && Channel < EPTFocusChannel::Count)
	{
		Candidates[static_cast<int32>(Channel)].AddUnique(Candidate);
	}
}

void UPTFocusSubsystem::Unregister(EPTFocusChannel Channel, UObject* Candidate)
{
	if (Channel < EPTFocusChannel::Count)
	{
		Candidates[static_cast<int32>(Channel)].Remove(Candidate);
	}
}

TArray<IPTFocusCandidate*> UPTFocusSubsystem::GetCandidates(EPTFocusChannel Channel)
{
	TArray<IPTFocusCandidate*> Live;
	if (Channel >= EPTFocusChannel::Count)
	{
		return Live;
	}
	TArray<TWeakObjectPtr<UObject>>& List = Candidates[static_cast<int32>(Channel)];
	List.RemoveAll([](const TWeakObjectPtr<UObject>& Entry) { return !Entry.IsValid(); });
	for (const TWeakObjectPtr<UObject>& Entry : List)
	{
		if (IPTFocusCandidate* Candidate = Cast<IPTFocusCandidate>(Entry.Get()))
		{
			Live.Add(Candidate);
		}
	}
	return Live;
}
