// Copyright TamerOnline. All Rights Reserved.

#include "PTTestResults.h"
#include "PTTest.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace PTTestResults
{
	FString GetOutputDir()
	{
		FString Dir;
		if (!FParse::Value(FCommandLine::Get(), TEXT("PTTestOut="), Dir) || Dir.IsEmpty())
		{
			Dir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation"), TEXT("PTTest"));
		}
		return FPaths::ConvertRelativePathToFull(Dir);
	}

	void Log(const TArray<FPTTestCheckResult>& Results)
	{
		for (const FPTTestCheckResult& Result : Results)
		{
			if (Result.bPassed)
			{
				UE_LOG(LogPTTest, Display, TEXT("%s"), *Result.ToLogLine());
			}
			else
			{
				UE_LOG(LogPTTest, Warning, TEXT("%s"), *Result.ToLogLine());
			}
		}
	}

	int32 CountFailures(const TArray<FPTTestCheckResult>& Results)
	{
		return Results.FilterByPredicate([](const FPTTestCheckResult& Result) { return !Result.bPassed; }).Num();
	}

	void Write(const FString& Role, const TArray<FPTTestCheckResult>& Results, const TMap<FString, FString>& Extra)
	{
		TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
		Root->SetStringField(TEXT("role"), Role);
		Root->SetNumberField(TEXT("checks"), Results.Num());
		Root->SetNumberField(TEXT("failed"), CountFailures(Results));

		TArray<TSharedPtr<FJsonValue>> Items;
		for (const FPTTestCheckResult& Result : Results)
		{
			TSharedRef<FJsonObject> Item = MakeShared<FJsonObject>();
			Item->SetStringField(TEXT("step"), Result.Step);
			Item->SetNumberField(TEXT("bot"), Result.Bot);
			Item->SetStringField(TEXT("check"), Result.Check);
			Item->SetBoolField(TEXT("passed"), Result.bPassed);
			Item->SetStringField(TEXT("expected"), Result.Expected);
			Item->SetStringField(TEXT("actual"), Result.Actual);
			Items.Add(MakeShared<FJsonValueObject>(Item));
		}
		Root->SetArrayField(TEXT("results"), Items);

		TSharedRef<FJsonObject> ExtraObject = MakeShared<FJsonObject>();
		for (const TPair<FString, FString>& Pair : Extra)
		{
			ExtraObject->SetStringField(Pair.Key, Pair.Value);
		}
		Root->SetObjectField(TEXT("extra"), ExtraObject);

		FString Text;
		const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Text);
		FJsonSerializer::Serialize(Root, Writer);

		const FString Path = FPaths::Combine(GetOutputDir(), Role + TEXT(".json"));
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), /*Tree*/ true);
		if (FFileHelper::SaveStringToFile(Text, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			UE_LOG(LogPTTest, Display, TEXT("Results written to %s"), *Path);
		}
		else
		{
			UE_LOG(LogPTTest, Error, TEXT("Could not write %s"), *Path);
		}
	}
}
