// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "PTBodySelectClickHandler.generated.h"

class UPTBodySelectWidget;

/** Binds one pick screen button to its body id (UButton::OnClicked carries no parameters). */
UCLASS(Transient)
class UPTBodySelectClickHandler : public UObject
{
	GENERATED_BODY()

public:
	TWeakObjectPtr<UPTBodySelectWidget> Screen;
	uint8 BodyId = 0;

	UFUNCTION()
	void HandleClicked();
};
