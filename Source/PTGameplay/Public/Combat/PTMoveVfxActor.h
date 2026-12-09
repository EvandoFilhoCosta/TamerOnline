// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/PTMoveVfxSettings.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "PTMoveVfxActor.generated.h"

class UNiagaraComponent;
class UPTMoveData;
class USceneComponent;
class UStaticMeshComponent;
class UNiagaraSystem;
struct FStreamableHandle;

namespace PTMoveVfx
{
	/** Pure motion rules, shared with PT.Gameplay.Moves.Vfx. */
	PTGAMEPLAY_API FVector ProjectilePosition(const FVector& From, const FVector& To, float Progress);
	PTGAMEPLAY_API float SlashAngle(float Progress, int32 Stroke = 0);
	PTGAMEPLAY_API float ExpandScale(float Progress);
	PTGAMEPLAY_API float FadeOpacity(float Progress);
	PTGAMEPLAY_API bool CanSpawn(int32 Alive, int32 Maximum);
	/** The Niagara component's scale for a family of Size drawn by a system authored at ReferenceSize. */
	PTGAMEPLAY_API FVector NiagaraScale(EPTMoveVfxKind Kind, float Size, float ReferenceSize);
}

/**
 * A short-lived, local-only move effect: a Niagara system per effect kind (UPTMoveVfxSettings::Systems), or engine
 * basic shapes for a kind with none. It owns no gameplay state and is driven by a
 * 30 Hz timer. All instances share a strict settings cap; an effect over the cap is simply omitted.
 */
UCLASS()
class PTGAMEPLAY_API APTMoveVfxActor : public AActor
{
	GENERATED_BODY()

public:
	APTMoveVfxActor();

	static APTMoveVfxActor* SpawnMove(AActor& Caster, const UPTMoveData& Move, const FVector& Target);
	/** A hit on Victim: the move's own Impact look when it has one (Move may be null), else the shared burst. */
	static APTMoveVfxActor* SpawnHit(AActor& Victim, const FGameplayTag& Type, const UPTMoveData* Move = nullptr);

	/** An evolution (local): a white shell and rising light around the body for Seconds, then a burst. */
	static void SpawnEvolution(UWorld& World, const FVector& Location, float HalfHeight, float Seconds);
	/** A held move charging (local): light of the move's type gathering on Caster for Seconds. */
	static void SpawnCharge(AActor& Caster, const FGameplayTag& Type, float Seconds);

	/** One effect of every kind side by side in front of Viewer (dev pictures only: -PTVfxGallery=<type tag>); with
	 * bLooks, every move look instead, in rows of six (-PTVfxLooks). */
	static void SpawnGallery(AActor& Viewer, const FGameplayTag& Type, bool bLooks = false);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	static APTMoveVfxActor* SpawnCapped(UWorld& World, const FVector& Location);
	void Play(const FPTMoveVfxFamily& InFamily, const FGameplayTag& InType, const FVector& InStart,
		const FVector& InTarget, const FVector& InForward);
	void PlayColored(const FPTMoveVfxFamily& InFamily, const FLinearColor& InColor, const FVector& InStart,
		const FVector& InTarget, const FVector& InForward);
	void FinishLoading();
	void Step();
	void ApplyPart(UStaticMeshComponent& Part, const FTransform& Transform, float Opacity, float Progress);
	void StepNiagara(float Progress);
	void Finish();
	static FVector ResolveStart(const AActor& Caster, FName Socket);
	static FLinearColor ResolveColor(const FGameplayTag& Type, bool bCool);

	UPROPERTY(VisibleAnywhere, Category = "Fx")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Fx")
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	/** Made only when the kind has a Niagara system. */
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> Fx;

	FPTMoveVfxFamily Family;
	FVector Start = FVector::ZeroVector;
	FVector Target = FVector::ZeroVector;
	FVector Forward = FVector::ForwardVector;
	FLinearColor Color = FLinearColor::White;
	double StartTime = 0.0;
	FTimerHandle Timer;
	TSharedPtr<FStreamableHandle> LoadHandle;
	bool bCounted = false;
	bool bLoaded = false;
	float ReferenceSize = 100.f;
	TSoftObjectPtr<UNiagaraSystem> SystemToUse;

	static int32 AliveCount;
};
