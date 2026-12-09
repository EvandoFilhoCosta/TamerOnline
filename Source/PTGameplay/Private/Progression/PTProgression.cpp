// Copyright TamerOnline. All Rights Reserved.

#include "Progression/PTProgression.h"
#include "Engine/CurveTable.h"
#include "Curves/RealCurve.h"

const FName PTProgression::XpToNextRow(TEXT("XpToNext"));

int64 PTProgression::XpToNext(const UCurveTable* Curve, int32 Level, int32 MaxLevel)
{
	if (Level >= MaxLevel)
	{
		return 0;
	}
	const FRealCurve* Row = Curve ? Curve->FindCurve(XpToNextRow, TEXT("PTProgression::XpToNext"), /*bWarnIfNotFound*/ false) : nullptr;
	// No curve (a tree without the data): a straight line, so the game still levels.
	const float Need = Row ? Row->Eval(static_cast<float>(FMath::Max(Level, 1))) : 100.f * FMath::Max(Level, 1);
	return FMath::Max<int64>(FMath::RoundToInt64(Need), 1);
}

FPTXpResult PTProgression::AddXp(int32 Level, int64 Xp, int64 Gained, int32 MaxLevel, TFunctionRef<int64(int32)> NeedOf)
{
	FPTXpResult Result;
	Result.Level = FMath::Clamp(Level, 1, FMath::Max(MaxLevel, 1));
	Result.Xp = FMath::Max<int64>(Xp, 0) + FMath::Max<int64>(Gained, 0);
	while (Result.Level < MaxLevel)
	{
		const int64 Need = FMath::Max<int64>(NeedOf(Result.Level), 1);
		if (Result.Xp < Need)
		{
			break;
		}
		Result.Xp -= Need;
		++Result.Level;
		++Result.LevelsGained;
	}
	if (Result.Level >= MaxLevel)
	{
		Result.Xp = 0; // the last level keeps nothing
	}
	return Result;
}

int64 PTProgression::KillXp(float VictimMaxHealth, float PerHealth)
{
	return FMath::Max<int64>(FMath::RoundToInt64(FMath::Max(VictimMaxHealth, 0.f) * FMath::Max(PerHealth, 0.f)), 1);
}

int64 PTProgression::XpAfterFaint(int64 Xp, float LossFraction)
{
	const int64 Kept = FMath::Max<int64>(Xp, 0);
	const int64 Lost = FMath::FloorToInt64(static_cast<double>(Kept) * FMath::Clamp(static_cast<double>(LossFraction), 0.0, 1.0));
	return Kept - FMath::Clamp<int64>(Lost, 0, Kept);
}

int32 PTProgression::MovePointsEarned(int64 OldXp, int64 NewXp, int64 PerPoint)
{
	return PerPoint > 0 && NewXp > OldXp ? static_cast<int32>(NewXp / PerPoint - FMath::Max<int64>(OldXp, 0) / PerPoint) : 0;
}

float PTProgression::Fraction(int64 Xp, int64 Need)
{
	return Need > 0 ? FMath::Clamp(static_cast<float>(static_cast<double>(Xp) / static_cast<double>(Need)), 0.f, 1.f) : 1.f;
}
