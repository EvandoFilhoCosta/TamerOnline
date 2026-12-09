// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

namespace PTInputRemap
{
	/** Each binding is identified by its original key. Escape remains the menu/cancel key. */
	PTCORE_API bool Assign(TMap<FName, FKey>& Bindings, FName Binding, const FKey& Key);
}
