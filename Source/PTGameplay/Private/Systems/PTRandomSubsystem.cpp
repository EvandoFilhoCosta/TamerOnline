// Copyright TamerOnline. All Rights Reserved.

#include "Systems/PTRandomSubsystem.h"
#include "PTGameplay.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

bool PTRandom::Succeeds(float Chance, float Value)
{
	return Value < FMath::Clamp(Chance, 0.f, 1.f);
}

int32 PTRandom::RangeValue(int32 Min, int32 Max, float Value)
{
	const int32 Low = FMath::Min(Min, Max);
	const int32 High = FMath::Max(Min, Max);
	return FMath::Min(Low + FMath::FloorToInt(FMath::Clamp(Value, 0.f, 1.f) * (High - Low + 1)), High);
}

int32 PTRandom::PickIndex(TConstArrayView<float> Weights, float Value)
{
	float Total = 0.f;
	for (const float Weight : Weights)
	{
		Total += FMath::Max(Weight, 0.f);
	}
	if (Total <= 0.f)
	{
		return INDEX_NONE;
	}
	float Left = FMath::Clamp(Value, 0.f, 1.f) * Total;
	int32 Last = INDEX_NONE;
	for (int32 Index = 0; Index < Weights.Num(); ++Index)
	{
		if (Weights[Index] <= 0.f)
		{
			continue;
		}
		Last = Index;
		if (Left < Weights[Index])
		{
			return Index;
		}
		Left -= Weights[Index];
	}
	return Last; // rounding at the very top of the range
}

UPTRandomSubsystem* UPTRandomSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UPTRandomSubsystem>() : nullptr;
}

bool UPTRandomSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPTRandomSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Stream.GenerateNewSeed();
}

float UPTRandomSubsystem::Draw(FName Reason)
{
	const UWorld* World = GetWorld();
	if (!ensureMsgf(World && World->GetNetMode() != NM_Client, TEXT("Roll %s asked on a client"), *Reason.ToString()))
	{
		return -1.f;
	}
	return Stream.FRand();
}

void UPTRandomSubsystem::Keep(const FPTRollRecord& Record)
{
	if (Records.Num() >= MaxRecords)
	{
		Records.RemoveAt(0);
	}
	Records.Add(Record);
}

bool UPTRandomSubsystem::RollChance(FName Reason, float Chance, const FString& Subject)
{
	const float Value = Draw(Reason);
	if (Value < 0.f)
	{
		return false;
	}
	FPTRollRecord Record;
	Record.Reason = Reason;
	Record.Subject = Subject;
	Record.Chance = FMath::Clamp(Chance, 0.f, 1.f);
	Record.Value = Value;
	Record.bSuccess = PTRandom::Succeeds(Chance, Value);
	Record.Result = Record.bSuccess ? 1 : 0;
	Record.Time = GetWorld()->GetTimeSeconds();
	Keep(Record);
	UE_LOG(LogPTGameplay, Log, TEXT("Roll %s [%s]: chance %.4f, drew %.4f -> %s"), *Reason.ToString(), *Subject, Record.Chance, Value,
		Record.bSuccess ? TEXT("yes") : TEXT("no"));
	return Record.bSuccess;
}

int32 UPTRandomSubsystem::RollRange(FName Reason, int32 Min, int32 Max, const FString& Subject)
{
	const float Value = Draw(Reason);
	const int32 Low = FMath::Min(Min, Max);
	const int32 High = FMath::Max(Min, Max);
	if (Value < 0.f)
	{
		return Low;
	}
	FPTRollRecord Record;
	Record.Reason = Reason;
	Record.Subject = Subject;
	Record.Value = Value;
	Record.Result = PTRandom::RangeValue(Low, High, Value);
	Record.bSuccess = true;
	Record.Time = GetWorld()->GetTimeSeconds();
	Keep(Record);
	UE_LOG(LogPTGameplay, Log, TEXT("Roll %s [%s]: %d..%d, drew %.4f -> %d"), *Reason.ToString(), *Subject, Low, High, Value, Record.Result);
	return Record.Result;
}

int32 UPTRandomSubsystem::RollWeighted(FName Reason, TConstArrayView<float> Weights, const FString& Subject)
{
	const float Value = Draw(Reason);
	if (Value < 0.f)
	{
		return INDEX_NONE;
	}
	FPTRollRecord Record;
	Record.Reason = Reason;
	Record.Subject = Subject;
	Record.Value = Value;
	Record.Result = PTRandom::PickIndex(Weights, Value);
	Record.bSuccess = Record.Result != INDEX_NONE;
	Record.Time = GetWorld()->GetTimeSeconds();
	Keep(Record);
	UE_LOG(LogPTGameplay, Log, TEXT("Roll %s [%s]: %d weights, drew %.4f -> index %d"), *Reason.ToString(), *Subject, Weights.Num(), Value, Record.Result);
	return Record.Result;
}
