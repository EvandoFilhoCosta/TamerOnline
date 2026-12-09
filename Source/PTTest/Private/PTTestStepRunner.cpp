// Copyright TamerOnline. All Rights Reserved.

#include "PTTestStepRunner.h"

void FPTTestStepRunner::Reset()
{
	Tasks.Reset();
	TaskCursor = 0;
	Checks.Reset();
	CheckCursor = 0;
}

void FPTTestStepRunner::AddCheck(const FString& Name, const FString& Expected, FPoll Poll)
{
	FCheck& Check = Checks.AddDefaulted_GetRef();
	Check.Name = Name;
	Check.Expected = Expected;
	Check.Poll = MoveTemp(Poll);
}

void FPTTestStepRunner::AddFinalCheck(const FString& Name, const FString& Expected, FPoll Poll)
{
	FCheck& Check = Checks.AddDefaulted_GetRef();
	Check.Name = Name;
	Check.Expected = Expected;
	Check.Poll = MoveTemp(Poll);
	Check.bAtEnd = true;
}

void FPTTestStepRunner::Tick()
{
	if (Tasks.IsValidIndex(TaskCursor) && Tasks[TaskCursor]())
	{
		++TaskCursor;
	}

	// Ordered checks: skip the final ones, stop at the first that doesn't hold yet.
	while (Checks.IsValidIndex(CheckCursor))
	{
		FCheck& Check = Checks[CheckCursor];
		if (Check.bAtEnd)
		{
			++CheckCursor;
			continue;
		}
		Check.bPolled = true;
		if (!Check.Poll(Check.LastActual))
		{
			break;
		}
		Check.bPassed = true;
		++CheckCursor;
	}
}

bool FPTTestStepRunner::IsSettled() const
{
	return TaskCursor >= Tasks.Num() && CheckCursor >= Checks.Num();
}

TArray<FPTTestCheckResult> FPTTestStepRunner::Finish(const FString& Step, int32 Bot)
{
	if (TaskCursor < Tasks.Num())
	{
		// An action that never finished is a failure of its own: its checks may still pass by accident.
		FCheck& Unfinished = Checks.AddDefaulted_GetRef();
		Unfinished.Name = TEXT("actions finished");
		Unfinished.Expected = FString::Printf(TEXT("%d/%d"), Tasks.Num(), Tasks.Num());
		Unfinished.LastActual = FString::Printf(TEXT("%d/%d (timed out)"), TaskCursor, Tasks.Num());
		Unfinished.bPolled = true;
	}

	TArray<FPTTestCheckResult> Results;
	for (FCheck& Check : Checks)
	{
		if (Check.bAtEnd && Check.Poll)
		{
			Check.bPolled = true;
			Check.bPassed = Check.Poll(Check.LastActual);
		}
		FPTTestCheckResult& Result = Results.AddDefaulted_GetRef();
		Result.Step = Step;
		Result.Bot = Bot;
		Result.Check = Check.Name;
		Result.bPassed = Check.bPassed;
		Result.Expected = Check.Expected;
		Result.Actual = Check.bPolled ? Check.LastActual : FString(TEXT("(not reached: an earlier check failed)"));
	}
	return Results;
}
