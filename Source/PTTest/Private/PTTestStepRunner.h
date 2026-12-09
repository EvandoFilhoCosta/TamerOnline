// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "PTTestTypes.h"

/**
 * Runs one scenario step on one machine: a queue of tasks (actions that may take several frames) next to a list of
 * checks. Ticked every frame.
 * - Tasks run in order; a task returns true when it is finished.
 * - Checks are polled in order: a check is polled only once the one before it passed, so a check list reads as
 *   "first this, then that". A check may instead be final (bAtEnd): evaluated once, when the step closes, for facts
 *   that must still hold at the end (a counter that must stay 0).
 * The step is settled when every task finished and every ordered check passed.
 */
class FPTTestStepRunner
{
public:
	/** Returns true when done. Called every frame until then. */
	using FTask = TFunction<bool()>;
	/** Returns true when the fact holds; writes what it saw into OutActual either way. */
	using FPoll = TFunction<bool(FString& OutActual)>;

	void Reset();

	void AddTask(FTask Task) { Tasks.Add(MoveTemp(Task)); }

	/** An ordered check: waits for the previous one, then polls until it passes. */
	void AddCheck(const FString& Name, const FString& Expected, FPoll Poll);

	/** A final check: evaluated once when the step closes. */
	void AddFinalCheck(const FString& Name, const FString& Expected, FPoll Poll);

	void Tick();

	bool IsSettled() const;

	/** Evaluates the final checks and returns every result. Unreached and unpassed checks fail with what was last seen. */
	TArray<FPTTestCheckResult> Finish(const FString& Step, int32 Bot);

private:
	struct FCheck
	{
		FString Name;
		FString Expected;
		FPoll Poll;
		bool bAtEnd = false;
		bool bPassed = false;
		bool bPolled = false;
		FString LastActual;
	};

	TArray<FTask> Tasks;
	int32 TaskCursor = 0;
	TArray<FCheck> Checks;
	int32 CheckCursor = 0;
};
