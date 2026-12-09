// Copyright TamerOnline. All Rights Reserved.

#include "World/PTSpatialGrid.h"
#include "Characters/PTCharacterBase.h"
#include "Engine/World.h"

FIntPoint FPTSpatialGrid::CellOf(const FVector& Location, float InCellSize)
{
	return FIntPoint(FMath::FloorToInt(Location.X / InCellSize), FMath::FloorToInt(Location.Y / InCellSize));
}

void FPTSpatialGrid::Add(int32 Item, const FVector& Location)
{
	Cells.FindOrAdd(CellOf(Location, CellSize)).Add(Item);
}

void FPTSpatialGrid::Query(const FVector& Center, float Radius, TArray<int32>& Out) const
{
	const float Reach = FMath::Max(Radius, 0.f);
	const FIntPoint Min = CellOf(Center - FVector(Reach, Reach, 0.f), CellSize);
	const FIntPoint Max = CellOf(Center + FVector(Reach, Reach, 0.f), CellSize);
	for (int32 X = Min.X; X <= Max.X; ++X)
	{
		for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
		{
			if (const TArray<int32>* Items = Cells.Find(FIntPoint(X, Y)))
			{
				Out.Append(*Items);
			}
		}
	}
}

UPTBodyGridSubsystem* UPTBodyGridSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UPTBodyGridSubsystem>() : nullptr;
}

void UPTBodyGridSubsystem::Register(APTCharacterBase* Body)
{
	if (Body)
	{
		Bodies.AddUnique(Body);
		bDirty = true;
	}
}

void UPTBodyGridSubsystem::Unregister(APTCharacterBase* Body)
{
	Bodies.Remove(Body);
	bDirty = true;
}

void UPTBodyGridSubsystem::Rebuild()
{
	Bodies.RemoveAll([](const TWeakObjectPtr<APTCharacterBase>& Each) { return !Each.IsValid(); });
	Grid = FPTSpatialGrid(GetDefault<UPTSpatialGridSettings>()->CellSize);
	for (int32 Index = 0; Index < Bodies.Num(); ++Index)
	{
		Grid.Add(Index, Bodies[Index]->GetActorLocation());
	}
	BuiltAt = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	bDirty = false;
}

void UPTBodyGridSubsystem::Query(const FVector& Center, float Radius, TArray<APTCharacterBase*>& Out)
{
	const UPTSpatialGridSettings* Settings = GetDefault<UPTSpatialGridSettings>();
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	if (bDirty || BuiltAt < 0.0 || Now - BuiltAt > Settings->MaxAgeSeconds)
	{
		Rebuild();
	}
	TArray<int32> Found;
	Grid.Query(Center, Radius + Settings->QueryPadding, Found);
	for (const int32 Index : Found)
	{
		if (Bodies.IsValidIndex(Index) && Bodies[Index].IsValid())
		{
			Out.Add(Bodies[Index].Get());
		}
	}
}
