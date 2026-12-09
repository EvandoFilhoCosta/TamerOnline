// Copyright TamerOnline. All Rights Reserved.

#include "Appearance/PTLocalTrainerVisuals.h"
#include "HAL/IConsoleManager.h"
#include "Misc/PackageName.h"

const FSoftObjectPath UPTLocalTrainerVisuals::AssetPath(TEXT("/Game/_LocalPlaceholder/DA_PT_LocalTrainerVisuals.DA_PT_LocalTrainerVisuals"));
bool UPTLocalTrainerVisuals::bEnabled = true;

// The user tried the pack and prefers the project's own trainer (2026-10-20): the pack is a local test, off by default.
static TAutoConsoleVariable<int32> CVarLocalTrainerPack(TEXT("pt.LocalTrainerPack"), 0,
	TEXT("1: a trainer shows the local character pack's model for its body, when this machine has the pack (a test). 0: the project's own trainer."));

const FPTLocalTrainerBody* UPTLocalTrainerVisuals::FindBody(uint8 BodyId) const
{
	return Bodies.FindByPredicate([BodyId](const FPTLocalTrainerBody& Body) { return Body.BodyId == BodyId; });
}

bool UPTLocalTrainerVisuals::ShouldUse(bool bOn, bool bHasBody, int32 LookId)
{
	return bOn && bHasBody && LookId == 0;
}

bool UPTLocalTrainerVisuals::IsAvailable()
{
	return bEnabled && CVarLocalTrainerPack.GetValueOnGameThread() != 0 && FPackageName::DoesPackageExist(AssetPath.GetLongPackageName());
}
