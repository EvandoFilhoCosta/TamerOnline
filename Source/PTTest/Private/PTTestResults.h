// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "PTTestTypes.h"

/** Where the battery's processes write, and the JSON they write (read by Tools/test/pt_acceptance_report.py). */
namespace PTTestResults
{
	/** -PTTestOut=<dir> (the runner gives each run its own folder), or Saved/Automation/PTTest. */
	FString GetOutputDir();

	/** Logs each result as a PTTEST line (failures as warnings). */
	void Log(const TArray<FPTTestCheckResult>& Results);

	/** Writes <OutputDir>/<Role>.json: the results plus free-form numbers (Extra). */
	void Write(const FString& Role, const TArray<FPTTestCheckResult>& Results, const TMap<FString, FString>& Extra);

	int32 CountFailures(const TArray<FPTTestCheckResult>& Results);
}
