// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class UTexture2D;
struct FKey;

/**
 * The button icons per device (night item 11, Tools/ui/make_button_icons.py -> /Game/TamerOnline/UI/Buttons): which icon a
 * key has (pure) and the texture, loaded asynchronously and kept. A key with no icon (or one not loaded yet) is drawn
 * as its letter by the caller.
 */
namespace PTButtonIcons
{
	/** The icon's asset name for an engine key name ("E" -> "kb_e", "Gamepad_FaceButton_Bottom" -> "pad_a"); empty if none. */
	PTUI_API FString IconName(FName KeyName);
	/** The texture of Key's icon, or null while it loads (the first call asks for it) or when there is none. */
	PTUI_API UTexture2D* Get(const FKey& Key);
}
