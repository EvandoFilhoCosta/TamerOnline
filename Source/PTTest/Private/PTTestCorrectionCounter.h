// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Misc/OutputDevice.h"

/**
 * Counts character movement corrections per body name, from the engine's own p.NetShowCorrections log lines
 * ("*** Server: Error for <Body> at Time=.. is <cm> LocDiff.." on the server, "*** Client: Error for .." on the owning
 * client, both under LogNetPlayerMovement). Those lines are what PIE draws as corrections.
 *
 * A line with an error of 0 is an echo: an adjustment for a move the client had already corrected (it was in flight).
 * Only lines with an error are "real" corrections. On the server every line is one flagged move, and several flagged
 * moves can lead to a single adjustment, so the server count is a diagnostic, not a correction count.
 * Turns p.NetShowCorrections on while it is registered.
 */
class FPTTestCorrectionCounter : public FOutputDevice
{
public:
	/** Registers with GLog and turns the cvar on. */
	void Start();
	/** Unregisters. Safe to call twice. */
	void Stop();
	~FPTTestCorrectionCounter();

	/** Every correction line seen so far for this body (object name), echoes included. */
	int32 GetLineCount(const FString& BodyName) const;
	/** The errors (cm) of the real corrections seen so far for this body, in order. Echoes are not in it. */
	TArray<float> GetRealErrors(const FString& BodyName) const;
	/** The frame rate (1 / frame time) when each real correction was logged, in the same order. */
	TArray<float> GetRealFps(const FString& BodyName) const;

	// FOutputDevice
	virtual void Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category) override;
	virtual bool CanBeUsedOnAnyThread() const override { return true; }
	virtual bool CanBeUsedOnMultipleThreads() const override { return true; }

private:
	struct FBodyCorrections
	{
		int32 Lines = 0;
		TArray<float> RealErrors;
		TArray<float> RealFps;
	};

	mutable FCriticalSection Lock;
	TMap<FString, FBodyCorrections> Bodies;
	bool bRegistered = false;
};
