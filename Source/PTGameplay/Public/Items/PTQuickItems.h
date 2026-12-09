// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * The quick items a character chose for the HUD (ui.md 2.1): the three slots after the ball. A slot holds an item id,
 * or 0 for "not chosen", which keeps the project's default for that slot (UPTHudSettings::QuickItemIds, and the
 * item-by-need of IA_QuickItem on the first one). The choice is the character's: it is kept on the PlayerState (owner
 * only), changed through Net.Action.SetQuickItem and saved as the counters "Quick.1" to "Quick.3".
 */
namespace PTQuickItems
{
	/** How many slots a character chooses (the HUD's quick slots 1 to 3; slot 0 is the ball). */
	inline constexpr int32 NumSlots = 3;

	inline bool IsValidSlot(int32 Slot) { return Slot >= 1 && Slot <= NumSlots; }

	/** The name the choice of Slot is saved under ("Quick.2"). */
	PTGAMEPLAY_API FName CounterName(int32 Slot);

	/** What a slot uses: the character's choice, or the default when nothing was chosen. */
	inline int32 Resolve(int32 Chosen, int32 DefaultId) { return Chosen != 0 ? Chosen : DefaultId; }

	/**
	 * The next choice of a slot when the player asks to change it: "not chosen" (0), then each usable item the
	 * character carries, by id; after the last one it is "not chosen" again. A current choice that is no longer
	 * carried starts over from the first.
	 */
	PTGAMEPLAY_API int32 Next(int32 Current, TConstArrayView<int32> CarriedUsableIds);
}
