// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/** Localized text rules shared by experience and drop floating numbers. */
namespace PTNumberTexts
{
	PTUI_API FText Experience(int64 Amount);
	PTUI_API FText Item(int32 Count, const FText& Name);
	PTUI_API FText More(int32 Count);
}
