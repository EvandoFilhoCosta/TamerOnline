// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTMoveShapes.h"
#include "World/PTSpatialGrid.h"
#include "Characters/PTCharacterBase.h"
#include "Combat/PTCombatLibrary.h"
#include "Combat/PTHostility.h"
#include "Creatures/PTMoveData.h"
#include "Engine/World.h"
#include "EngineUtils.h"

FPTMoveArea PTMoveShapes::Make(const UPTMoveData& Move, const FVector& CasterLocation, const FVector& CasterForward, const FVector* Target)
{
	FPTMoveArea Area;
	Area.Shape = Move.Shape;
	Area.Range = Move.Range;
	Area.Size = Move.ShapeSize;
	Area.Origin = CasterLocation;
	const FVector ToTarget = Target ? (*Target - CasterLocation) : FVector::ZeroVector;
	Area.Forward = ToTarget.GetSafeNormal2D(UE_KINDA_SMALL_NUMBER, CasterForward.GetSafeNormal2D(UE_KINDA_SMALL_NUMBER, FVector::ForwardVector));
	if (Move.Shape == EPTMoveShape::Area && Target && Move.Range > 0.f)
	{
		// On the target, or as far toward it as the move reaches.
		Area.Origin = CasterLocation + Area.Forward * FMath::Min(ToTarget.Size2D(), Move.Range);
		Area.Origin.Z = Target->Z;
	}
	return Area;
}

bool PTMoveShapes::Contains(const FPTMoveArea& Area, const FVector& Point, float BodyRadius)
{
	const FVector2D Local(Point.X - Area.Origin.X, Point.Y - Area.Origin.Y);
	const FVector2D Forward(Area.Forward.X, Area.Forward.Y);
	const float Distance = Local.Size();
	switch (Area.Shape)
	{
	case EPTMoveShape::Area:
		return Distance <= Area.Size + BodyRadius;
	case EPTMoveShape::Line:
	{
		const float Along = FVector2D::DotProduct(Local, Forward);
		const float Across = FMath::Abs(FVector2D::CrossProduct(Forward, Local));
		return Along >= -BodyRadius && Along <= Area.Range + BodyRadius && Across <= Area.Size * 0.5f + BodyRadius;
	}
	case EPTMoveShape::Cone:
	{
		if (Distance <= BodyRadius)
		{
			return true; // standing on the caster's spot
		}
		if (Distance > Area.Range + BodyRadius)
		{
			return false;
		}
		// The body's width widens the angle it can be caught at.
		const float Angle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector2D::DotProduct(Local, Forward) / Distance, -1.f, 1.f)));
		const float Slack = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(BodyRadius / Distance, 0.f, 1.f)));
		return Angle <= Area.Size * 0.5f + Slack;
	}
	default:
		return false;
	}
}

TArray<AActor*> PTMoveShapes::CollectVictims(const UWorld& World, const AActor& Attacker, const FPTMoveArea& Area)
{
	// Only the bodies near the area (the bodies' grid, night item 21); the exact shape is checked below.
	const float Reach = Area.Shape == EPTMoveShape::Area ? Area.Size
		: Area.Shape == EPTMoveShape::Line ? FMath::Sqrt(FMath::Square(Area.Range) + FMath::Square(Area.Size * 0.5f)) : Area.Range;
	TArray<APTCharacterBase*> Near;
	if (UPTBodyGridSubsystem* Grid = UPTBodyGridSubsystem::Get(&World))
	{
		Grid->Query(Area.Origin, Reach, Near);
	}
	else
	{
		for (TActorIterator<APTCharacterBase> It(&World); It; ++It)
		{
			Near.Add(*It);
		}
	}
	TArray<AActor*> Victims;
	for (APTCharacterBase* Body : Near)
	{
		if (Body == &Attacker || UPTCombatLibrary::IsDead(Body) || !Contains(Area, Body->GetActorLocation(), Body->GetSimpleCollisionRadius()))
		{
			continue;
		}
		if (UPTHostility::CanTarget(&Attacker, Body) && UPTHostility::CanDamage(&Attacker, Body))
		{
			Victims.Add(Body);
		}
	}
	return Victims;
}

bool PTMoveShapes::NeedsTarget(const UPTMoveData& Move)
{
	return Move.Shape != EPTMoveShape::Self && !(Move.Shape == EPTMoveShape::Area && Move.Range <= 0.f);
}

float PTMoveShapes::GetReach(const UPTMoveData& Move)
{
	return Move.Shape == EPTMoveShape::Area ? Move.Range + Move.ShapeSize * 0.7f : Move.Range;
}

float PTMoveShapes::PackSizeAndRange(float Size, float Range)
{
	const int32 SizeUnits = FMath::Clamp(FMath::RoundToInt32(Size), 0, MaxPackedUnit);
	const int32 RangeUnits = FMath::Clamp(FMath::RoundToInt32(Range), 0, MaxPackedUnit);
	return static_cast<float>(SizeUnits * (MaxPackedUnit + 1) + RangeUnits); // under 2^24: every value is exact
}

void PTMoveShapes::UnpackSizeAndRange(float Packed, float& OutSize, float& OutRange)
{
	const int32 Units = FMath::Max(FMath::RoundToInt32(Packed), 0);
	OutSize = static_cast<float>(Units / (MaxPackedUnit + 1));
	OutRange = static_cast<float>(Units % (MaxPackedUnit + 1));
}

float PTMoveShapes::MissRefundSeconds(float Cooldown, float MissRefund, float Remaining)
{
	return FMath::Clamp(Cooldown * FMath::Clamp(MissRefund, 0.f, 1.f), 0.f, FMath::Max(Remaining, 0.f));
}
