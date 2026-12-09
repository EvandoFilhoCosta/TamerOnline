// Copyright TamerOnline. All Rights Reserved.

#include "Animation/PTAnimationChecks.h"
#include "PTGameplay.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"

bool PTAnimation::WarnIfRootMotion(const UAnimMontage* Montage, const UObject* Context, const TCHAR* Usage)
{
	if (!Montage || !Montage->HasRootMotion())
	{
		return false;
	}
	UE_LOG(LogPTGameplay, Warning, TEXT("%s: %s montage %s has root motion; it must play in place (an in-place copy: root motion off, root locked)"),
		*GetNameSafe(Context), Usage, *Montage->GetName());
	return true;
}

bool PTAnimation::WarnIfRootMotion(const UAnimSequenceBase* Animation, const UObject* Context, const TCHAR* Usage)
{
	if (!Animation || !Animation->HasRootMotion())
	{
		return false;
	}
	UE_LOG(LogPTGameplay, Warning, TEXT("%s: %s clip %s has root motion; it must play in place (root motion off, root locked)"),
		*GetNameSafe(Context), Usage, *Animation->GetName());
	return true;
}
