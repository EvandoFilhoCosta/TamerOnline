// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PTPartnerStateTreeBuilder.generated.h"

/**
 * Builds the partner's StateTree asset in C++ (M2 S5): StateTree has almost no Python API, and the tree is data that
 * must be reproducible. Called by Tools/unreal/m2s5_partner_assets.py (editor or headless).
 * The tree: schema StateTreeAIComponentSchema; Root -> Follow (task FPTStateTreeFollowOwnerTask). S6 adds Fight.
 */
UCLASS()
class PTEDITOR_API UPTPartnerStateTreeBuilder : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Creates (or rebuilds) the StateTree at PackagePath (e.g. /Game/TamerOnline/AI/ST_PT_Partner), compiles and saves it.
	 * Returns a report; a line starting with "ERROR" means it failed.
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|AI")
	static FString BuildPartnerStateTree(const FString& PackagePath);

	/**
	 * The wild creatures' StateTree (M2 S7): Root -> Idle -> Fight -> Return -> Idle, each state handing over when its task
	 * succeeds (FPTStateTreeWild*Task). Same report format.
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|AI")
	static FString BuildWildStateTree(const FString& PackagePath);
};
