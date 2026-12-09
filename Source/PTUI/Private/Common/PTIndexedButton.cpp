// Copyright TamerOnline. All Rights Reserved.

#include "Common/PTIndexedButton.h"

void UPTIndexedButton::Setup(int32 InIndex, FPTOnIndexedButtonClicked InOnClicked)
{
	Index = InIndex;
	OnIndexedClicked = MoveTemp(InOnClicked);
	// The setter is protected (InitIsFocusable) and the field's direct access deprecated: set the property before the
	// Slate widget exists (the same as the party bar).
	if (FBoolProperty* Focusable = FindFProperty<FBoolProperty>(UButton::StaticClass(), TEXT("IsFocusable")))
	{
		Focusable->SetPropertyValue_InContainer(this, false);
	}
	OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
}

void UPTIndexedButton::HandleClicked()
{
	OnIndexedClicked.ExecuteIfBound(Index);
}
