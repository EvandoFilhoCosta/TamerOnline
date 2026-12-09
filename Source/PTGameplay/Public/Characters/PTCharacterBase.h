// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "GameplayCueInterface.h"
#include "GameplayTagContainer.h"
#include "Combat/PTHostility.h"
#include "Combat/PTCombatResolution.h"
#include "PTCharacterBase.generated.h"

class APTCombatTextActor;
class UAbilitySystemComponent;
class UAnimMontage;
class UWidgetComponent;
struct FOnAttributeChangeData;

/**
 * Base for everything that walks: trainers and creatures.
 * Movement goes only through the CharacterMovementComponent (AddMovementInput, custom modes later);
 * the character turns toward where it walks, never toward the controller.
 *
 * Every body is the avatar of an ability system (ADR-004): the trainer's lives on its PlayerState, a creature's on
 * itself. The MoveSpeed attribute drives MaxWalkSpeed here on every machine, so prediction and server agree.
 * Presentation of combat (ADR-006) lives here too, on every machine except the dedicated server: the vitals bar, the
 * floating combat text from gameplay cues, and the death pose when State.Dead is added.
 */
UCLASS(Abstract)
class PTGAMEPLAY_API APTCharacterBase : public ACharacter, public IAbilitySystemInterface, public IGameplayCueInterface
{
	GENERATED_BODY()

public:
	APTCharacterBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	/** What UPTHostility needs to know about this body (F9). */
	virtual FPTHostilityInfo GetHostilityInfo() const;

	/** Combat cues (hit number, "Miss") handled in code: no cue assets needed. */
	virtual void HandleGameplayCue(AActor* MyTarget, FGameplayTag EventTag, EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters) override;

	UWidgetComponent* GetVitalBar() const { return VitalBar; }
	/** Local presentation: an experience or item line using this body's shared floating-text class. */
	void SpawnFloatingText(const FText& Line, PTCombat::EHitKind Kind, float VerticalOffset = 0.f);

	/**
	 * Server, AI bodies: walk at this fraction of MoveSpeed (a wild creature strolling, 0.4). A trainer only through
	 * UPTMountComponent, which sets it on the server and the owner alike (prediction). 1 = the attribute's speed.
	 */
	void SetMoveSpeedScale(float Scale);
	/**
	 * Server, AI bodies: stand still for Seconds (a creature that uses a move stops while its clip plays: legs that
	 * slide under an attack clip looked stiff; the owner, F11 of 18/10). A later call extends it.
	 */
	void HoldStill(float Seconds);

	/** Pushes GetNameplateText() to the bar over the body (clients; call when the name may have changed). */
	void RefreshNameplate();
	/** Localizable name shared by the world nameplate and the selected-target HUD. */
	FText GetDisplayName() const { return GetNameplateText(); }

	/** Distance relevancy is measured from the viewer's body, not its camera (ADR-010, PTNetRelevancy). */
	virtual bool IsNetRelevantFor(const AActor* RealViewer, const AActor* ViewTarget, const FVector& SrcLocation) const override;

protected:
	virtual void BeginPlay() override;

	/** The name shown over the body: a species, a player... Empty = none. Localizable FText, never FString in UI. */
	virtual FText GetNameplateText() const { return FText::GetEmpty(); }
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/**
	 * Makes this body the avatar of ASC (owned by OwnerActor) and follows its MoveSpeed and State.Dead. Safe to call
	 * again with the same ASC (clients may get several replication callbacks).
	 */
	void InitAbilitySystem(UAbilitySystemComponent* ASC, AActor* OwnerActor);

	/** Stops following the ASC and, if this body is still its avatar, clears the avatar. */
	void UninitAbilitySystem();

	/** Every machine: State.Dead was added (true) or removed. Movement stops; the death pose plays where it is seen. */
	virtual void OnDeathStateChanged(bool bDead);

	/** HP/MP bar over the head. Its widget class (a PTUI IPTAbilitySystemView) is set in the Blueprint shell. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UWidgetComponent> VitalBar;

	/** Played and held when the body dies. Must play in place (root motion off). Loaded on first death. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TSoftObjectPtr<UAnimMontage> DeathMontage;

	/** Floating combat text spawned by the hit and miss cues. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TSoftClassPtr<APTCombatTextActor> CombatTextClass;

	/** Where the combat text appears, relative to the body. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	FVector CombatTextOffset = FVector(0.f, 0.f, 120.f);

private:
	void OnMoveSpeedChanged(const FOnAttributeChangeData& Data);
	void ApplyMoveSpeed(float MoveSpeed);
	float MoveSpeedScale = 1.f;
	bool bHeldStill = false;
	FTimerHandle HoldTimer;
	void OnDeadTagChanged(const FGameplayTag Tag, int32 NewCount);
	void PlayDeathMontage();
	void SpawnCombatText(int32 Damage, PTCombat::EHitKind Kind);
	void OnHealthChanged(const struct FOnAttributeChangeData& Data);
	FDelegateHandle HealthChangedHandle;

public:
	/**
	 * The health that came back, as the number to show over the body, or 0 for nothing (pure; ui.md 2.4): a rise of
	 * at least MinShown on a body that was standing (a body coming back from 0 shows none: it is a return, not a heal).
	 */
	static int32 HealShown(float OldHealth, float NewHealth, float MinShown);

protected:
	/** A heal smaller than this shows no number. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat Text", meta = (ClampMin = "0"))
	float MinHealShown = 5.f;

	/** No heal number for this long after the body appears (its layers settle its health then). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat Text", meta = (ClampMin = "0"))
	float HealTextQuietSeconds = 1.5f;
	/** Gives the vitals bar widget the current ASC (or null). */
	void UpdateVitalBarView();
	/** Timer (no tick): hides the name beyond UPTRenderingSettings::NameplateMaxDistance from the local body. */
	void UpdateNameVisibility();
	FTimerHandle NameplateTimer;
	bool bNameVisible = true;
	bool ShowsPresentation() const;

	UPROPERTY(Transient)
	TObjectPtr<UAbilitySystemComponent> AbilitySystem;

	FDelegateHandle MoveSpeedChangedHandle;
	FDelegateHandle DeadTagChangedHandle;
	bool bDead = false;
};
