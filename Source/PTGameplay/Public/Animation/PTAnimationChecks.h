// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class UAnimMontage;
class UAnimSequenceBase;

namespace PTAnimation
{
	/**
	 * Logs a warning if a montage that must play in place (emotes, death, placeholders) has root motion. Such a montage
	 * moves the body on the clients that play it and is then snapped back by the server (the Stage 2 emote bug).
	 * Returns true if it has root motion.
	 */
	PTGAMEPLAY_API bool WarnIfRootMotion(const UAnimMontage* Montage, const UObject* Context, const TCHAR* Usage);

	/** The same check for a clip (archetype slots, idle breaks). */
	PTGAMEPLAY_API bool WarnIfRootMotion(const UAnimSequenceBase* Animation, const UObject* Context, const TCHAR* Usage);
}
