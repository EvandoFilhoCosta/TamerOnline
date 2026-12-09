// Copyright TamerOnline. All Rights Reserved.

#include "Interaction/PTChestChoice.h"

TArray<const FPTChestChoice*> UPTChestSettings::GetGroup(FName Group) const
{
	TArray<const FPTChestChoice*> Found;
	for (const FPTChestChoice& Choice : Choices)
	{
		if (!Group.IsNone() && Choice.Group == Group)
		{
			Found.Add(&Choice);
		}
	}
	return Found;
}

namespace PTChests
{
	FName GroupRecord(FName Group)
	{
		return FName(*FString::Printf(TEXT("choice.%s"), *Group.ToString()));
	}

	FName OptionRecord(FName Group, int32 Option)
	{
		return FName(*FString::Printf(TEXT("choice.%s.%d"), *Group.ToString(), Option));
	}

	EPTChestCheck Check(bool bNear, bool bAlreadyChosen, int32 Option, int32 NumOptions)
	{
		if (!bNear)
		{
			return EPTChestCheck::NotNear;
		}
		if (Option < 0 || Option >= NumOptions)
		{
			return EPTChestCheck::NoOption;
		}
		return bAlreadyChosen ? EPTChestCheck::AlreadyChosen : EPTChestCheck::Ok;
	}

	int32 FindChosen(FName Group, int32 NumOptions, TFunctionRef<bool(FName)> HasRecord)
	{
		if (!HasRecord(GroupRecord(Group)))
		{
			return INDEX_NONE;
		}
		for (int32 Option = 0; Option < NumOptions; ++Option)
		{
			if (HasRecord(OptionRecord(Group, Option)))
			{
				return Option;
			}
		}
		return INDEX_NONE;
	}
}
