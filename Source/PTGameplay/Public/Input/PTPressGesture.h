// Copyright TamerOnline. All Rights Reserved.
#pragma once

/** One press produces a tap OR a hold; canceled and duplicate releases produce neither. */
struct FPTPressGesture
{
	void Begin() { bActive = true; bHeld = false; }
	bool Hold()
	{
		if (!bActive || bHeld) { return false; }
		bHeld = true;
		return true;
	}
	bool Release()
	{
		const bool bTap = bActive && !bHeld;
		Cancel();
		return bTap;
	}
	void Cancel() { bActive = false; bHeld = false; }

private:
	bool bActive = false;
	bool bHeld = false;
};
