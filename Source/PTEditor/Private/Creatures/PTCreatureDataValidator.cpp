// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureDataValidator.h"
#include "Creatures/PTCreatureDataChecks.h"
#include "Creatures/PTMoveData.h"
#include "Creatures/PTSpeciesData.h"

bool UPTCreatureDataValidator::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InObject, FDataValidationContext& InContext) const
{
	return InObject && (InObject->IsA<UPTSpeciesData>() || InObject->IsA<UPTMoveData>());
}

EDataValidationResult UPTCreatureDataValidator::ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context)
{
	const FPTCreatureIdIndex Index = FPTCreatureIdIndex::FromAssetRegistry();
	TArray<FText> Errors;
	if (const UPTSpeciesData* Species = Cast<UPTSpeciesData>(InAsset))
	{
		Errors = PTCreatureDataChecks::CheckSpecies(*Species, Index);
	}
	else if (const UPTMoveData* Move = Cast<UPTMoveData>(InAsset))
	{
		Errors = PTCreatureDataChecks::CheckMove(*Move, Index);
	}
	for (const FText& Error : Errors)
	{
		AssetFails(InAsset, Error);
	}
	if (Errors.IsEmpty())
	{
		AssetPasses(InAsset);
		return EDataValidationResult::Valid;
	}
	return EDataValidationResult::Invalid;
}
