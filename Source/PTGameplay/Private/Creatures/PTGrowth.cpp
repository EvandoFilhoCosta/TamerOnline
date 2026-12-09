// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTGrowth.h"

int32 PTGrowth::BandOf(int32 Step, int32 StepsPerBand)
{
	return StepsPerBand > 0 && Step > 0 ? (Step - 1) / StepsPerBand : 0;
}

int32 PTGrowth::CostOfNextStep(int32 CurrentStep, const UPTGrowthSettings& Settings)
{
	if (CurrentStep < 0 || CurrentStep >= Settings.MaxSteps || Settings.StepsPerBand <= 0)
	{
		return 0;
	}
	const int32 StepInBand = CurrentStep % Settings.StepsPerBand;
	return Settings.CubesPerStep.IsValidIndex(StepInBand) ? FMath::Max(Settings.CubesPerStep[StepInBand], 0) : 0;
}

int32 PTGrowth::CubeItemId(int32 ElementIndex, int32 Tier, int32 FirstCubeItemId)
{
	return FirstCubeItemId + ElementIndex * 10 + Tier;
}

bool PTGrowth::CubeOfItem(int32 ItemId, int32 FirstCubeItemId, int32 NumElements, int32 NumTiers, int32& OutElement, int32& OutTier)
{
	const int32 Offset = ItemId - FirstCubeItemId;
	if (Offset < 0 || NumElements <= 0 || NumTiers <= 0)
	{
		return false;
	}
	OutElement = Offset / 10;
	OutTier = Offset % 10;
	return OutElement < NumElements && OutTier < NumTiers;
}

FSoftObjectPath PTGrowth::CubeIconPath(int32 ItemId, const UPTGrowthSettings& Settings)
{
	int32 Element = 0;
	int32 Tier = 0;
	if (Settings.CubeIconFolder.IsEmpty()
		|| !CubeOfItem(ItemId, Settings.FirstCubeItemId, Settings.ElementOrder.Num(), Settings.TierNames.Num(), Element, Tier))
	{
		return FSoftObjectPath();
	}
	const FString Name = FString::Printf(TEXT("T_PT_Cube_%s_%s"), *Settings.ElementOrder[Element].ToString(), *Settings.TierNames[Tier].ToString());
	return FSoftObjectPath(FString::Printf(TEXT("%s/%s.%s"), *Settings.CubeIconFolder, *Name, *Name));
}

int32 PTGrowth::ElementIndex(const FGameplayTagContainer& Types, const TArray<FName>& ElementOrder)
{
	if (Types.IsEmpty())
	{
		return INDEX_NONE;
	}
	const FString Tag = Types.First().ToString();
	return ElementOrder.IndexOfByKey(FName(*Tag.RightChop(Tag.StartsWith(TEXT("Type.")) ? 5 : 0)));
}

float PTGrowth::StatMultiplier(int32 Step, float BonusPerStep)
{
	return 1.f + FMath::Max(Step, 0) * FMath::Max(BonusPerStep, 0.f);
}

EPTGrowthCheck PTGrowth::Check(bool bOwnsCreature, int32 CurrentStep, int32 MaxSteps, int32 CubesHeld, int32 Cost)
{
	if (!bOwnsCreature)
	{
		return EPTGrowthCheck::NotYours;
	}
	if (CurrentStep >= MaxSteps)
	{
		return EPTGrowthCheck::AtMaximum;
	}
	return Cost > 0 && CubesHeld >= Cost ? EPTGrowthCheck::Ok : EPTGrowthCheck::NotEnoughCubes;
}

bool PTGrowth::CanEvolve(int32 Step, int32 TargetStage, const TArray<int32>& EvolveSteps, bool bNeeded)
{
	if (!bNeeded || TargetStage <= 1)
	{
		return true;
	}
	const int32 Index = TargetStage - 2;
	return EvolveSteps.IsValidIndex(Index) && Step >= EvolveSteps[Index];
}

bool PTGrowth::UnlocksMove(int32 Step, int32 MoveOrder, const TArray<int32>& MoveUnlockSteps)
{
	return MoveUnlockSteps.IsValidIndex(MoveOrder) && Step >= MoveUnlockSteps[MoveOrder];
}
