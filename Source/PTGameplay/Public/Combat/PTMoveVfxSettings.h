// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "PTMoveVfxSettings.generated.h"

class UMaterialInterface;
class UNiagaraSystem;

/** The inexpensive engine-mesh presentation used by one move animation family. */
UENUM()
enum class EPTMoveVfxKind : uint8
{
	Projectile,
	Stream,
	Slash,
	Burst,
	Ring,
	Aura,
	Shield,
	Motes,
	None,
};

USTRUCT()
struct FPTMoveVfxFamily
{
	GENERATED_BODY()

	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	FName Family;

	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	EPTMoveVfxKind Kind = EPTMoveVfxKind::None;

	UPROPERTY(config, EditAnywhere, Category = "Move VFX", meta = (ClampMin = "0.05"))
	float Duration = 0.5f;

	/** Diameter or reach of the primary shape in cm, depending on Kind. */
	UPROPERTY(config, EditAnywhere, Category = "Move VFX", meta = (ClampMin = "1"))
	float Size = 100.f;

	/** Mouth, HandR, Head, Chest or Ground. A missing socket uses a raised actor location. */
	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	FName StartSocket = TEXT("Chest");

	/** A look's own Niagara system (efeitos-golpes.md); none draws the Kind's shared system. Kind still moves it. */
	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	TSoftObjectPtr<UNiagaraSystem> System;

	/** The Size the own System was authored at (the component is scaled by Size / ReferenceSize). */
	UPROPERTY(config, EditAnywhere, Category = "Move VFX", meta = (ClampMin = "1"))
	float ReferenceSize = 100.f;

	/** A look's own colour; alpha 0 keeps the move type's colour. */
	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	FLinearColor Color = FLinearColor::Transparent;

	/** Looks: another look played at the user's socket when the move starts (Cast), and at each victim hit (Impact). */
	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	FName Cast;

	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	FName Impact;
};

/** The Niagara system that draws one effect kind (Tools/unreal/move_vfx_niagara.py). */
USTRUCT()
struct FPTMoveVfxKindSystem
{
	GENERATED_BODY()

	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	EPTMoveVfxKind Kind = EPTMoveVfxKind::None;

	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	TSoftObjectPtr<UNiagaraSystem> System;

	/** The family Size the system was authored at: the component is scaled by Size / ReferenceSize. */
	UPROPERTY(config, EditAnywhere, Category = "Move VFX", meta = (ClampMin = "1"))
	float ReferenceSize = 100.f;
};

/** A look a body wears while it has Tag (a status, a buff, a shield): one looping effect kind in Color. */
USTRUCT()
struct FPTStateVfx
{
	GENERATED_BODY()

	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	FGameplayTag Tag;

	/** Aura, Shield or Motes (the looping kinds). */
	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	EPTMoveVfxKind Kind = EPTMoveVfxKind::Aura;

	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	FLinearColor Color = FLinearColor::White;

	/** For a body of the reference capsule radius (StateReferenceRadius); bigger bodies get a bigger look. */
	UPROPERTY(config, EditAnywhere, Category = "Move VFX", meta = (ClampMin = "1"))
	float Size = 120.f;

	/** The state's own Niagara system (efeitos-golpes.md §5); none draws Kind's shared system. Kind still places it. */
	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	TSoftObjectPtr<UNiagaraSystem> System;

	/** The Size the own System was authored at. */
	UPROPERTY(config, EditAnywhere, Category = "Move VFX", meta = (ClampMin = "1"))
	float ReferenceSize = 100.f;
};

/** Data-swappable, mobile-first presentation settings for move effects. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "TamerOnline Move VFX"))
class PTGAMEPLAY_API UPTMoveVfxSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	TSoftObjectPtr<UMaterialInterface> Material;

	UPROPERTY(config, EditAnywhere, Category = "Move VFX", meta = (ClampMin = "0"))
	int32 MaxAlive = 24;

	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	TArray<FPTMoveVfxFamily> Families;

	/** A move's own effects by name (moves.csv vfx_look, efeitos-golpes.md); Family is the look's name here. */
	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	TArray<FPTMoveVfxFamily> Looks;

	/** A kind with a system here is drawn by Niagara; a kind without one keeps the basic-shape version. */
	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	TArray<FPTMoveVfxKindSystem> Systems;

	/** Looks worn while a tag lasts (UPTStateVfxComponent). */
	UPROPERTY(config, EditAnywhere, Category = "Move VFX")
	TArray<FPTStateVfx> StateEffects;

	UPROPERTY(config, EditAnywhere, Category = "Move VFX", meta = (ClampMin = "1"))
	float StateReferenceRadius = 40.f;

	const FPTMoveVfxFamily* FindFamily(FName Family) const;
	const FPTMoveVfxFamily* FindLook(FName Look) const;
	/** What a move draws: its own look when it names one that exists, else its animation family's effect. */
	const FPTMoveVfxFamily* ResolveMove(FName Look, FName AnimFamily) const;
	const FPTMoveVfxKindSystem* FindSystem(EPTMoveVfxKind Kind) const;
};
