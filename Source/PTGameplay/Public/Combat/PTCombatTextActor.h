// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/PTCombatResolution.h"
#include "PTCombatTextActor.generated.h"

class UTextRenderComponent;

/**
 * Floating combat text (ui.md 2.4): the damage, bigger and warmer when the type was strong, smaller and gray when it
 * was weak, with a caption under it ("Super effective"...), or "Immune" / "Miss". Local only: spawned by the client that plays the gameplay cue,
 * never replicated. It faces the local camera, rises on a timer (no tick) and destroys itself.
 * Placeholder visuals; the look can be changed in a Blueprint child (CombatTextClass on the character).
 */
UCLASS()
class PTGAMEPLAY_API APTCombatTextActor : public AActor
{
	GENERATED_BODY()

public:
	APTCombatTextActor();

	/** Shows the number in the look of its kind and starts rising. */
	void Show(int32 Damage, PTCombat::EHitKind Kind);
	/** Shows health that came back: "+120", green (ui.md 2.4). */
	void ShowHeal(int32 Amount);
	/** Shows an already localized experience or item line with the shared rise and lifetime. */
	void ShowText(const FText& Line, PTCombat::EHitKind Kind);
	/** What is written for a heal (pure). */
	static FText HealText(int32 Amount);

	/** What is written for a hit: the number (with "!" when strong), or the word for a miss and for an immune victim. */
	static FText MainText(int32 Damage, PTCombat::EHitKind Kind);
	/** The String Table key of the caption under the number (none for a normal hit, a miss and an immune victim's word). */
	static FName CaptionKey(PTCombat::EHitKind Kind);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, Category = "Combat Text")
	TObjectPtr<UTextRenderComponent> Text;

	UPROPERTY(VisibleAnywhere, Category = "Combat Text")
	TObjectPtr<UTextRenderComponent> Caption;

	// The colours of the canvas (CombatFx.dc.html), by kind of hit.
	UPROPERTY(EditDefaultsOnly, Category = "Combat Text")
	FColor HitColor = FColor(255, 107, 107);

	UPROPERTY(EditDefaultsOnly, Category = "Combat Text")
	FColor StrongColor = FColor(255, 160, 74);

	UPROPERTY(EditDefaultsOnly, Category = "Combat Text")
	FColor WeakColor = FColor(201, 207, 219);

	UPROPERTY(EditDefaultsOnly, Category = "Combat Text")
	FColor ImmuneColor = FColor(215, 208, 255);

	UPROPERTY(EditDefaultsOnly, Category = "Combat Text")
	FColor MissColor = FColor(170, 179, 197);

	UPROPERTY(EditDefaultsOnly, Category = "Combat Text")
	FColor HealColor = FColor(107, 224, 143);

	UPROPERTY(EditDefaultsOnly, Category = "Combat Text")
	FColor ExperienceColor = FColor(78, 227, 255);

	UPROPERTY(EditDefaultsOnly, Category = "Combat Text")
	FColor ItemColor = FColor(255, 207, 74);

	/** The size of a strong hit and of a weak one (or a miss), as a part of WorldSize: 54 and 26 px to the canvas's 30. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat Text", meta = (ClampMin = "0.1"))
	float StrongScale = 1.8f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat Text", meta = (ClampMin = "0.1"))
	float WeakScale = 0.87f;

	/** The caption's size as a part of the number's. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat Text", meta = (ClampMin = "0.1"))
	float CaptionScale = 0.4f;

	/** Text height in world units. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat Text", meta = (ClampMin = "1"))
	float WorldSize = 48.f;

	/** How long the text stays (s). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat Text", meta = (ClampMin = "0.1"))
	float Lifetime = 1.f;

	/** Upward speed (cm/s). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat Text", meta = (ClampMin = "0"))
	float RiseSpeed = 120.f;

	/** Update rate of the rise (Hz). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat Text", meta = (ClampMin = "1"))
	float UpdateRate = 30.f;

private:
	void FaceLocalCamera();
	void StepRise();

	FTimerHandle RiseTimer;
	float Elapsed = 0.f;
};
