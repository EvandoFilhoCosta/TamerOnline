// Copyright TamerOnline. All Rights Reserved.

#include "PTInputRemap.h"

bool PTInputRemap::Assign(TMap<FName, FKey>& Bindings, FName Binding, const FKey& Key)
{
	FKey* Previous = Bindings.Find(Binding);
	if (!Previous || Binding == EKeys::Escape.GetFName() || !Key.IsValid() || Key == EKeys::Escape
		|| Key == EKeys::AnyKey || Key.IsGamepadKey() || Key.IsTouch() || (Key.IsAxis1D() && Key != EKeys::MouseWheelAxis)
		|| Key.IsAxis2D() || Key.IsAxis3D())
	{
		return false;
	}
	const FKey OldKey = *Previous;
	for (TPair<FName, FKey>& Each : Bindings)
	{
		if (Each.Key != Binding && Each.Value == Key)
		{
			Each.Value = OldKey;
			break;
		}
	}
	*Previous = Key;
	return true;
}
