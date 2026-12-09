// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Creatures/PTCreatureTypes.h"
#include "Creatures/PTSpeciesData.h"
#include "Engine/EngineBaseTypes.h"
#include "GameplayTagContainer.h"
#include "PTCreatureVisualComponent.generated.h"

class UAbilitySystemComponent;
class UAnimSequenceBase;
class UPTCreatureAnimInstance;
class UPTCreatureArchetype;
class UPTLocalCreatureVisuals;
struct FOnAttributeChangeData;
struct FStreamableHandle;

namespace PTCreatureVisuals
{
	enum class EPTShinyLook : uint8
	{
		None,
		Tint,
		Textures
	};

	/** Chooses the body's shiny treatment without loading or touching any UObject. */
	PTGAMEPLAY_API EPTShinyLook ChooseShinyLook(bool bIsShiny, int32 NumShinyMaterials);

	/** Custom Primitive Data index of Vitality (HP fraction) in M_PT_Creature (docs/gdd/criaturas.md §10). */
	constexpr int32 VitalityCpdIndex = 0;

	/** Custom Primitive Data index of Highlight (0..1) in M_PT_Creature: the warm rim of a hovered target (ADR-013). */
	constexpr int32 HighlightCpdIndex = 1;

	/** Custom Primitive Data index of HitFlash (0..1) in M_PT_Creature: a quick white flash when hit (Vol. 2 ch. 2). */
	constexpr int32 HitFlashCpdIndex = 2;

	/** Custom Primitive Data index of Fade (0 = solid, 1 = gone) in M_PT_Creature: the DitherFade (Vol. 2 ch. 2). */
	constexpr int32 FadeCpdIndex = 3;

	/** The Fade at Elapsed seconds of a fade from From to To that takes Duration (pure; 0 or less = at once). */
	PTGAMEPLAY_API float ComputeFade(float From, float To, float Elapsed, float Duration);

	/**
	 * Custom Primitive Data index of Shiny (0 or 1) in M_PT_Creature: fallback tint when no shiny materials exist.
	 * Indices 2 and 3 are kept for HitFlash and Fade (the move shapes work).
	 */
	constexpr int32 ShinyCpdIndex = 4;

	/** Custom Primitive Data index of Shadow (0 or 1) in M_PT_Creature: a dark body with a purple rim (possessed, Shadow captain). */
	constexpr int32 ShadowCpdIndex = 5;

	/** Only machines that draw load visuals: never the dedicated server (rule 6, roadmap M2 S4). */
	PTGAMEPLAY_API bool ShouldLoadVisuals(ENetMode NetMode);

	/** The Vitality a body shows: its HP fraction (0..1), or FaintVitality while fainted. */
	PTGAMEPLAY_API float ComputeVitality(float Health, float MaxHealth, bool bDead, float FaintVitality);
}

/**
 * A creature's look on the machines that draw it (M2 S4, docs/gdd/criaturas.md §9–10): the species' visual (the local
 * placeholder first, then the species' own; none = the body stays as it is), loaded asynchronously, its animation
 * (UPTCreatureAnimInstance with the archetype's clips) and its Vitality in Custom Primitive Data, which a material
 * instance can follow (a tail flame that dims with HP). Purely cosmetic: nothing here replicates or runs on a dedicated
 * server.
 */
UCLASS(ClassGroup = (TamerOnline))
class PTGAMEPLAY_API UPTCreatureVisualComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTCreatureVisualComponent();

	/** Shows a species (again, if it changed). Does nothing on a dedicated server. */
	void ShowSpecies(int32 SpeciesId);

	/** Reapplies the current species' material look after its shiny flag changes. */
	void RefreshLook();

	/** Follows the body's ability system: Health/MaxHealth → Vitality and the hit clip, State.Dead → the faint. */
	void BindAbilitySystem(UAbilitySystemComponent* ASC);

	/** The species data this machine loaded for the body (clients too), or null while loading. */
	const UPTSpeciesData* GetShownSpecies() const { return Species; }

	/** The visual in use (after loading), or null while there is none. */
	bool HasVisual() const { return bVisualApplied; }

	/** Plays a move's clip (GameplayCue.Move.Use, M2 S6). */
	void PlayMoveClip(FName Family, bool bPhysical);

	/** Plays or stops an emote clip by its id (UPTEmoteComponent::OnClipEmote, M2 S8); unknown ids do nothing. */
	void HandleClipEmote(FName Id, bool bPlaying);

	/** A quick white flash (HitFlash in CPD) for UPTCreatureSettings::HitFlashSeconds: the body took damage. */
	void PlayHitFlash();
	/** The evolution's glow (local): the body pulses white, brighter and brighter, for Seconds (HitFlash in CPD). */
	void PlayEvolveGlow(float Seconds);
	/** Fades the body away (bOut) or back in over Seconds (Fade in CPD: the material dithers it; no translucency). */
	void FadeTo(bool bOut, float Seconds);
	float GetFade() const { return Fade; }
	int32 GetHitFlashCount() const { return HitFlashCount; }

	/** The Vitality last written to the mesh. */
	float GetVitality() const { return Vitality; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void OnSpeciesReady();
	void Resolve();
	void LoadVisual(const FPTCreatureVisual& Visual, const TArray<FSoftObjectPath>& ClipPaths);
	void ApplyLoaded();
	void UpdateVitality();
	void OnHealthChanged(const FOnAttributeChangeData& Data);
	void OnDeadTagChanged(const FGameplayTag Tag, int32 NewCount);
	void UnbindAbilitySystem();
	UPTCreatureAnimInstance* GetAnimInstance() const;
	void SetEmoteClips(const TMap<FName, TSoftObjectPtr<UAnimSequenceBase>>& Emotes, TArray<FSoftObjectPath>& OutPaths);

	int32 ShownSpeciesId = 0;
	bool bVisualApplied = false;
	bool bDead = false;
	float Vitality = 1.f;

	void WriteCpd(int32 Index, float Value);
	void StepFade();
	float Fade = 0.f;
	float FadeFrom = 0.f;
	float FadeTarget = 0.f;
	float FadeDuration = 0.f;
	double FadeStart = 0.0;
	int32 HitFlashCount = 0;
	FTimerHandle GlowTimer;
	double GlowStart = 0.0;
	float GlowSeconds = 0.f;
	FTimerHandle FadeTimer;
	FTimerHandle FlashTimer;
	/** A fainted wild body fades over its last seconds. */
	FTimerHandle BodyFadeTimer;

	/** What is being loaded: the visual, and the archetype's clips by slot (index -1 = an idle break). */
	FPTCreatureVisual PendingVisual;
	TArray<TPair<int32, FSoftObjectPath>> PendingClips;
	TMap<FName, FSoftObjectPath> PendingMoveFamilies;
	/** Emote id -> clip, loaded with the rest. */
	TMap<FName, FSoftObjectPath> EmoteClips;

	UPROPERTY(Transient)
	TObjectPtr<const UPTSpeciesData> Species;

	UPROPERTY(Transient)
	TObjectPtr<const UPTLocalCreatureVisuals> LocalVisuals;

	TSharedPtr<FStreamableHandle> SpeciesHandle;
	TSharedPtr<FStreamableHandle> ArchetypeHandle;
	TSharedPtr<FStreamableHandle> AssetsHandle;
	bool bLocalVisualsAsked = false;
	bool bLocalVisualsReady = false;

	TWeakObjectPtr<UAbilitySystemComponent> AbilitySystem;
	FDelegateHandle HealthHandle;
	FDelegateHandle MaxHealthHandle;
	FDelegateHandle DeadHandle;
};
