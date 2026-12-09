// Copyright TamerOnline. All Rights Reserved.

#include "Hud/PTNumberTexts.h"
#include "PTUI.h"

FText PTNumberTexts::Experience(int64 Amount)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Xp"), FText::AsNumber(FMath::Max<int64>(Amount, 0)));
	return FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Number.Xp")), Args);
}

FText PTNumberTexts::Item(int32 Count, const FText& Name)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Count"), FText::AsNumber(FMath::Max(Count, 0)));
	Args.Add(TEXT("Item"), Name);
	return FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Number.Item")), Args);
}

FText PTNumberTexts::More(int32 Count)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Count"), FText::AsNumber(FMath::Max(Count, 0)));
	return FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Number.More")), Args);
}
