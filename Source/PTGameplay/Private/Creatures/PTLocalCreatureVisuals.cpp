// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTLocalCreatureVisuals.h"
#include "Animation/PTAnimationChecks.h"
#include "Animation/AnimSequenceBase.h"
#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "PTLocalCreatureVisuals"

const FSoftObjectPath UPTLocalCreatureVisuals::AssetPath(TEXT("/Game/_LocalPlaceholder/DA_PT_LocalCreatureVisuals.DA_PT_LocalCreatureVisuals"));

const FPTCreatureVisual* UPTLocalCreatureVisuals::ResolveVisual(const UPTSpeciesData* Species, const UPTLocalCreatureVisuals* Local)
{
	if (!Species)
	{
		return nullptr;
	}
	if (Local)
	{
		if (const FPTCreatureVisual* Placeholder = Local->FindSpeciesVisual(Species->SpeciesId))
		{
			return Placeholder;
		}
	}
	return Species->Visual.Mesh.IsNull() ? nullptr : &Species->Visual;
}

#if WITH_EDITOR
EDataValidationResult UPTLocalCreatureVisuals::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	auto CheckInPlace = [this, &Context, &Result](const TSoftObjectPtr<UAnimSequenceBase>& Clip, const FName& Archetype)
	{
		// Loaded only to check: the editor validator and the import script, never the game.
		if (PTAnimation::WarnIfRootMotion(Clip.LoadSynchronous(), this, TEXT("local placeholder clip")))
		{
			Context.AddError(FText::Format(LOCTEXT("RootMotion", "{0}: {1} has root motion; clips play in place"),
				FText::FromName(Archetype), FText::FromString(Clip.ToString())));
			Result = EDataValidationResult::Invalid;
		}
	};
	for (const TPair<FName, FPTLocalArchetypeAnimations>& Archetype : Archetypes)
	{
		for (const FPTCreatureAnimEntry& Entry : Archetype.Value.Slots)
		{
			CheckInPlace(Entry.Animation, Archetype.Key);
		}
		for (const TSoftObjectPtr<UAnimSequenceBase>& IdleBreak : Archetype.Value.IdleBreaks)
		{
			CheckInPlace(IdleBreak, Archetype.Key);
		}
		for (const TPair<FName, TSoftObjectPtr<UAnimSequenceBase>>& Family : Archetype.Value.MoveFamilies)
		{
			CheckInPlace(Family.Value, Archetype.Key);
		}
	}
	for (const TPair<int32, FPTCreatureVisual>& Visual : Species)
	{
		if (Visual.Value.Mesh.IsNull())
		{
			Context.AddError(FText::Format(LOCTEXT("NoMesh", "Species {0} has no mesh"), Visual.Key));
			Result = EDataValidationResult::Invalid;
		}
	}
	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
