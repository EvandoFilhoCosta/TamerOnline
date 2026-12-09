// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTQuickItems.h"

FName PTQuickItems::CounterName(int32 Slot)
{
	return FName(*FString::Printf(TEXT("Quick.%d"), Slot));
}

int32 PTQuickItems::Next(int32 Current, TConstArrayView<int32> CarriedUsableIds)
{
	TArray<int32> Choices;
	Choices.Add(0);
	for (const int32 ItemId : CarriedUsableIds)
	{
		if (ItemId > 0)
		{
			Choices.AddUnique(ItemId);
		}
	}
	Choices.Sort();
	const int32 At = Choices.IndexOfByKey(Current);
	return At == INDEX_NONE ? Choices[Choices.Num() > 1 ? 1 : 0] : Choices[(At + 1) % Choices.Num()];
}
