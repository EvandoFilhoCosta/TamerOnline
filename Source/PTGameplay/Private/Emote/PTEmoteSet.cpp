// Copyright TamerOnline. All Rights Reserved.

#include "Emote/PTEmoteSet.h"
#if WITH_EDITOR
#include "Animation/AnimMontage.h"
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "PTEmoteSet"

#if WITH_EDITOR
EDataValidationResult UPTEmoteSet::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	for (int32 Index = 0; Index < Emotes.Num(); ++Index)
	{
		const FPTEmoteDefinition& Emote = Emotes[Index];
		if (Emote.IsClipEmote())
		{
			continue; // the clip belongs to the body's own animation data, checked there
		}
		const UAnimMontage* Montage = Emote.Montage.LoadSynchronous();
		if (!Montage)
		{
			Context.AddError(FText::Format(LOCTEXT("NoMontage", "Emote {0} ({1}) has no montage."), FText::AsNumber(Index), FText::FromName(Emote.Id)));
			Result = EDataValidationResult::Invalid;
		}
		else if (Montage->HasRootMotion())
		{
			// A root motion emote moves the body on the machines that play it and is snapped back by the server.
			Context.AddError(FText::Format(LOCTEXT("RootMotion", "Emote {0} ({1}): montage {2} has root motion. Emotes play in place: use a sequence with Enable Root Motion off and Force Root Lock on."),
				FText::AsNumber(Index), FText::FromName(Emote.Id), FText::FromString(Montage->GetName())));
			Result = EDataValidationResult::Invalid;
		}
	}
	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
