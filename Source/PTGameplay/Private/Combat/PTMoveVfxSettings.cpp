// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTMoveVfxSettings.h"

const FPTMoveVfxFamily* UPTMoveVfxSettings::FindFamily(FName Family) const
{
	return Families.FindByPredicate([Family](const FPTMoveVfxFamily& Row)
	{
		return Row.Family == Family;
	});
}

const FPTMoveVfxKindSystem* UPTMoveVfxSettings::FindSystem(EPTMoveVfxKind Kind) const
{
	return Systems.FindByPredicate([Kind](const FPTMoveVfxKindSystem& Row)
	{
		return Row.Kind == Kind && !Row.System.IsNull();
	});
}

const FPTMoveVfxFamily* UPTMoveVfxSettings::FindLook(FName Look) const
{
	return Look.IsNone() ? nullptr : Looks.FindByPredicate([Look](const FPTMoveVfxFamily& Row)
	{
		return Row.Family == Look;
	});
}

const FPTMoveVfxFamily* UPTMoveVfxSettings::ResolveMove(FName Look, FName AnimFamily) const
{
	const FPTMoveVfxFamily* Own = FindLook(Look);
	return Own ? Own : FindFamily(AnimFamily);
}
