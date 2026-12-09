// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EditorValidatorBase.h"
#include "PTCreatureDataValidator.generated.h"

/**
 * Data validation for species and moves (ADR-012): the checks across assets (PTCreatureDataChecks). Runs on save and
 * with Tools > Validate Data, next to each asset's own IsDataValid.
 */
UCLASS()
class UPTCreatureDataValidator : public UEditorValidatorBase
{
	GENERATED_BODY()

protected:
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InObject, FDataValidationContext& InContext) const override;
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
