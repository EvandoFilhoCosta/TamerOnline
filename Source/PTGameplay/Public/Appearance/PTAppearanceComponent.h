// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Appearance/PTAppearanceTypes.h"
#include "Components/ActorComponent.h"
#include "PTAppearanceComponent.generated.h"

class ACharacter;
class UAnimInstance;
class UMaterialInterface;
class USkeletalMesh;
class USkeletalMeshComponent;
struct FStreamableHandle;

/**
 * The trainer's look on screen (F13, ADR-007).
 *
 * The server writes the replicated Appearance (copied from the PlayerState record) and Overrides (zone, transformation).
 * They replicate with the trainer, so only players nearby receive them (~40 bytes when the trainer becomes relevant,
 * docs/gdd/rede.md). Every machine that draws (never a dedicated server) resolves the stack, loads the soft meshes and
 * materials, and builds the body: the body mesh with its covered sections hidden, one leader-pose follower per worn
 * outfit, and the dye colors as Custom Primitive Data. A recolor rewrites that data only: no mesh or material changes.
 */
UCLASS(ClassGroup = (TamerOnline))
class PTGAMEPLAY_API UPTAppearanceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** True after the first asynchronous visual set has reached the mesh (used by the map loading overlay). */
	bool HasAppliedLook() const { return bLookApplied; }
	UPTAppearanceComponent();

	/**
	 * A look every machine works out by itself from data (an NPC's, PTCharacterCreation::MakeNpcAppearance): nothing
	 * travels. Only on an actor that does not replicate.
	 */
	void SetLocalAppearance(const FPTAppearance& NewAppearance);
	/** The standing animation of a figure that never walks, instead of its body's own (an NPC's; call before the look). */
	void SetIdleOverride(const TSoftObjectPtr<class UAnimSequenceBase>& Idle) { IdleOverride = Idle; }
	/** Server only. Called by the PlayerState with its validated record. */
	void ServerSetAppearance(const FPTAppearance& NewAppearance);

	/** Server only. Sets (LookId) or clears (0) the Transform or Zone layer. The caller validates the look. */
	void ServerSetLayerLook(EPTAppearanceLayer Layer, uint16 LookId);

	const FPTAppearance& GetAppearance() const { return Appearance; }
	const FPTAppearanceOverrides& GetOverrides() const { return Overrides; }

	/** Scales the body mesh around its origin (the feet). The owner's collision capsule is never changed. */
	void ApplyLookScale(float Scale);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	/** Everything one refresh needs, gathered before the async load. */
	struct FPendingVisuals
	{
		FPTResolvedAppearance Resolved;
		FPTAppearanceColors Colors;
		TSoftObjectPtr<USkeletalMesh> BodyMesh;
		TSoftObjectPtr<UMaterialInterface> SkinMaterial;
		TSoftObjectPtr<USkeletalMesh> LookMesh;
		TSoftObjectPtr<UMaterialInterface> LookMaterial;
		TSoftClassPtr<UAnimInstance> LookAnimClass;
		float LookScale = 1.f;
		int32 HiddenRegions = 0;
		TArray<FName> HiddenSlots;
		/** A body of the local character pack (UPTLocalTrainerVisuals): its parts keep their materials, nothing is hidden. */
		bool bLocalBody = false;
		/** The parts of the body from the part catalog: which followers (by index in Parts) and rigid parts get a tint. */
		TArray<TPair<int32, FLinearColor>> PartTints;
		struct FRigidPart
		{
			TSoftObjectPtr<class UStaticMesh> Mesh;
			TSoftObjectPtr<UMaterialInterface> Material;
			FName Bone;
			FTransform Offset;
			FLinearColor Tint;
		};
		TArray<FRigidPart> RigidParts;
		float HeightScale = 1.f;
		TSoftClassPtr<UAnimInstance> LocalAnimClass;
		TSoftObjectPtr<class UAnimSequenceBase> IdleAnimation;
		TArray<TSoftObjectPtr<class UAnimSequenceBase>> IdleGestures;
		TArray<TPair<TSoftObjectPtr<USkeletalMesh>, TSoftObjectPtr<UMaterialInterface>>> Parts;
	};

	UFUNCTION()
	void OnRep_Appearance();

	/** Presentation only: resolve, load, then apply. Newer refreshes win over loads still in flight. */
	void RefreshVisuals();
	void ApplyVisuals(const FPendingVisuals& Pending);
	void ApplyBody(USkeletalMeshComponent& Body, const FPendingVisuals& Pending);
	void ApplyLook(USkeletalMeshComponent& Body, const FPendingVisuals& Pending);
	USkeletalMeshComponent* GetOrCreatePart(USkeletalMeshComponent& Body, int32 Index);
	bool ShowsPresentation() const;
	USkeletalMeshComponent* GetBodyMesh() const;

	UPROPERTY(ReplicatedUsing = OnRep_Appearance)
	FPTAppearance Appearance;

	UPROPERTY(ReplicatedUsing = OnRep_Appearance)
	FPTAppearanceOverrides Overrides;

	/** Follower meshes, one per worn outfit, created on first use on drawing machines only. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USkeletalMeshComponent>> Parts;

	/** Rigid parts of the body (a hair in one piece): each rides a bone. Unused ones are hidden. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UStaticMeshComponent>> RigidParts;

	/** The body's own animation class and scale from the Blueprint, restored when a look ends. */
	UPROPERTY(Transient)
	TSubclassOf<UAnimInstance> BaseAnimClass;

	FVector BaseMeshScale = FVector::OneVector;
	TSharedPtr<FStreamableHandle> LoadHandle;
	int32 RefreshSequence = 0;
	TSoftObjectPtr<class UAnimSequenceBase> IdleOverride;

	/** The body's emote set for the owner's emote component (server and clients alike). */
	void UpdateEmoteSet();
	TSharedPtr<struct FStreamableHandle> EmoteSetHandle;
	uint8 EmoteSetBody = 0;

	/** An NPC figure's gestures between its idle loops (local, cosmetic). */
	void PlayGesture();
	void ScheduleGesture();
	TWeakObjectPtr<class UAnimSequenceBase> GestureIdle;
	TArray<TWeakObjectPtr<class UAnimSequenceBase>> Gestures;
	FTimerHandle GestureTimer;
	/** A look was built at least once; before that the body is kept unseen while its first look loads. */
	bool bLookApplied = false;
	bool bHiddenForLoad = false;

	// The local character pack, asked for once (it is there or it is not).
	UPROPERTY(Transient)
	TObjectPtr<const class UPTLocalTrainerVisuals> LocalVisuals;
	bool bLocalVisualsAsked = false;
	TSharedPtr<FStreamableHandle> LocalVisualsHandle;
};
