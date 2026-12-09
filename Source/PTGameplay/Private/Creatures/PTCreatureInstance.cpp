// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureInstance.h"

bool FPTCreatureInstance::operator==(const FPTCreatureInstance& Other) const
{
	auto SameArray = [](const auto& A, const auto& B, int32 Num)
	{
		for (int32 Index = 0; Index < Num; ++Index)
		{
			if (A[Index] != B[Index])
			{
				return false;
			}
		}
		return true;
	};
	return InstanceId == Other.InstanceId
		&& SpeciesId == Other.SpeciesId
		&& FormId == Other.FormId
		&& SkinId == Other.SkinId
		&& Nickname == Other.Nickname
		&& CurrentHP == Other.CurrentHP
		&& CurrentMP == Other.CurrentMP
		&& bShiny == Other.bShiny
		&& SameArray(Potential, Other.Potential, UE_ARRAY_COUNT(Potential))
		&& SameArray(Enhancement, Other.Enhancement, UE_ARRAY_COUNT(Enhancement))
		&& GrowthStep == Other.GrowthStep
		&& Statuses == Other.Statuses
		&& SameArray(EquippedMoves, Other.EquippedMoves, UE_ARRAY_COUNT(EquippedMoves))
		&& TaughtMoves == Other.TaughtMoves
		&& MoveProgress == Other.MoveProgress
		&& BonusMovePoints == Other.BonusMovePoints
		&& HeldItemId == Other.HeldItemId
		&& MegaStoneId == Other.MegaStoneId
		&& Origin == Other.Origin
		&& OriginalTrainerId == Other.OriginalTrainerId
		&& CaughtAt == Other.CaughtAt
		&& BallType == Other.BallType
		&& Binding == Other.Binding;
}

FString FPTCreatureInstance::Describe() const
{
	return FString::Printf(TEXT("Species %d %s"), SpeciesId, *InstanceId.ToString(EGuidFormats::DigitsWithHyphensInBraces));
}

TArray<int32> FPTCreatureInstance::GetEquippedMoveList() const
{
	TArray<int32> Moves;
	Moves.Reserve(PTCreature::NumMoveSlots);
	for (const uint16 Move : EquippedMoves)
	{
		Moves.Add(Move);
	}
	return Moves;
}

void FPTCreatureInstance::SetEquippedMoveList(TConstArrayView<int32> Moves)
{
	for (int32 Slot = 0; Slot < PTCreature::NumMoveSlots; ++Slot)
	{
		const int32 Move = Moves.IsValidIndex(Slot) ? Moves[Slot] : 0;
		EquippedMoves[Slot] = Move > 0 && Move <= MAX_uint16 ? static_cast<uint16>(Move) : 0;
	}
}
