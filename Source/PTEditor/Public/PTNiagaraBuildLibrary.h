// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PTNiagaraBuildLibrary.generated.h"

class UMaterialInterface;
class UNiagaraSystem;

/**
 * Editor helpers for Tools/unreal/move_vfx_niagara.py: the move effects are copies of the engine's Niagara template
 * systems, retinted through a user parameter. Unreal Python can't reach emitters, renderers or the module constants.
 */
UCLASS()
class PTEDITOR_API UPTNiagaraBuildLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * One line per emitter, renderer and module constant ("Constants.<Emitter>.<Module>.<Input>=value") of System, so a
	 * script can pick the constants to override. Empty for null.
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|Niagara")
	static FString DescribeNiagaraSystem(UNiagaraSystem* System);

	/**
	 * Makes DestPath (replacing an older one) from Templates, one engine template system or several template emitters
	 * added side by side, and makes it a move effect:
	 * - the user parameters User.Color (linear colour) and User.Size (float, 1 = as authored) exist;
	 * - every sprite, ribbon and mesh renderer draws Material, whose vector parameter "Tint" is bound to User.Color;
	 * - every emitter simulates in local space when bLocalSpace (the component's scale then sizes the whole effect);
	 * - each Overrides entry "<suffix>=<value>" sets every module constant whose name ends with the suffix (floats,
	 *   ints, bools as 0/1, vectors as "x,y,z", 2D vectors as "x,y"; a constant named "<Emitter>:<suffix>" only in
	 *   that emitter; "<Emitter>:LocalSpace=0|1" overrides bLocalSpace for one emitter). DisabledEmitters are
	 *   switched off.
	 * Compiles and saves. Returns a report; it starts with "ERROR" when something could not be done.
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|Niagara")
	static FString BuildTintedSystem(const TArray<FString>& Templates, const FString& DestPath, UMaterialInterface* Material,
		bool bLocalSpace, const TArray<FString>& Overrides, const TArray<FString>& DisabledEmitters);

	/**
	 * Every mesh renderer of System draws Mesh (its own materials) instead of what it drew: the pirate pack's jumping
	 * and swimming fish become Creature129 (Tools/unreal/pirate_life.py, on a copy of the pack's system). Compiles and
	 * saves. Returns how many renderers changed (0 also when System or Mesh is null).
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|Niagara")
	static int32 SetSystemMesh(UNiagaraSystem* System, class UStaticMesh* Mesh);
};
