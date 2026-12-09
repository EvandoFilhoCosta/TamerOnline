// Copyright TamerOnline. All Rights Reserved.

#include "Status/PTStatusChips.h"
#include "Combat/PTCombatSettings.h"
#include "PTGameplayTags.h"
#include "PTUI.h"
#include "AbilitySystemComponent.h"

namespace
{
	FLinearColor TypeColor(const FGameplayTag& Type)
	{
		const FColor* Color = GetDefault<UPTCombatSettings>()->TypeColors.Find(Type);
		return Color ? FLinearColor::FromSRGBColor(*Color) : FLinearColor::White;
	}

	FPTStatusChip MakeChip(const FGameplayTag& Status, const TCHAR* CodeKey, const FGameplayTag& Type)
	{
		FPTStatusChip Chip;
		Chip.Tag = Status;
		Chip.Code = FText::FromStringTable(PTUIStringTables::UI, CodeKey);
		Chip.Color = TypeColor(Type);
		return Chip;
	}
}

TArray<FPTStatusChip> PTStatusChips::Definitions()
{
	return {
		MakeChip(PTTags::Status_Burn, TEXT("Status.Chip.Burn"), PTTags::Type_Fire),
		MakeChip(PTTags::Status_Poison, TEXT("Status.Chip.Poison"), PTTags::Type_Poison),
		MakeChip(PTTags::Status_Paralysis, TEXT("Status.Chip.Paralysis"), PTTags::Type_Electric),
		MakeChip(PTTags::Status_Sleep, TEXT("Status.Chip.Sleep"), PTTags::Type_Psychic),
		MakeChip(PTTags::Status_Freeze, TEXT("Status.Chip.Freeze"), PTTags::Type_Ice),
		MakeChip(PTTags::Status_Confusion, TEXT("Status.Chip.Confusion"), PTTags::Type_Psychic) };
}

TArray<FPTStatusChip> PTStatusChips::List(const UAbilitySystemComponent& Body)
{
	TArray<FPTStatusChip> Result;
	for (FPTStatusChip& Chip : Definitions())
	{
		if (!Body.HasMatchingGameplayTag(Chip.Tag))
		{
			continue;
		}
		const FGameplayEffectQuery Query = FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(FGameplayTagContainer(Chip.Tag));
		// The time left needs the body's world clock: a body that is in no world (a bare component) has none to ask.
		const TArray<float> Times = Body.GetWorld() ? Body.GetActiveEffectsTimeRemaining(Query) : TArray<float>();
		if (!Times.IsEmpty())
		{
			float Latest = 0.f;
			for (const float Time : Times)
			{
				Latest = FMath::Max(Latest, Time);
			}
			Chip.SecondsLeft = WholeSeconds(Latest);
		}
		Result.Add(MoveTemp(Chip));
	}
	return Result;
}

int32 PTStatusChips::WholeSeconds(float SecondsLeft)
{
	return FMath::Max(1, FMath::CeilToInt(SecondsLeft));
}

FText PTStatusChips::SecondsText(int32 SecondsLeft)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Seconds"), FText::AsNumber(FMath::Max(1, SecondsLeft)));
	return FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Status.Chip.Seconds")), Args);
}

FText PTStatusChips::ChipText(const FPTStatusChip& Chip)
{
	if (!Chip.SecondsLeft.IsSet())
	{
		return Chip.Code;
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Code"), Chip.Code);
	Args.Add(TEXT("Time"), SecondsText(Chip.SecondsLeft.GetValue()));
	return FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Status.Chip.Format")), Args);
}
