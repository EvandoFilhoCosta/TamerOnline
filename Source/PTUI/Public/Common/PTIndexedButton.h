// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "PTIndexedButton.generated.h"

DECLARE_DELEGATE_OneParam(FPTOnIndexedButtonClicked, int32 /*Index*/);

/**
 * A button that knows its index in a list built in code (the bag's rows): one handler for all rows instead of one
 * UFUNCTION per row. It never takes keyboard focus from the game.
 */
UCLASS()
class PTUI_API UPTIndexedButton : public UButton
{
	GENERATED_BODY()

public:
	/** Call once, right after constructing the button. */
	void Setup(int32 InIndex, FPTOnIndexedButtonClicked InOnClicked);

private:
	UFUNCTION()
	void HandleClicked();

	int32 Index = INDEX_NONE;
	FPTOnIndexedButtonClicked OnIndexedClicked;
};
