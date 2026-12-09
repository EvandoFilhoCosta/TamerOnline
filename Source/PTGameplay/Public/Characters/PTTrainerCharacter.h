// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Characters/PTCharacterBase.h"
#include "PTTrainerCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UPTAppearanceComponent;
class UPTEmoteComponent;
class UPTOcclusionFadeComponent;

/**
 * The player's body. Owns the Diablo-style camera: a fixed-angle arm (absolute rotation, no free rotation),
 * smooth clamped zoom, and occlusion fade. The camera parts are only active on the locally controlled trainer (ADR-002).
 */
UCLASS()
class PTGAMEPLAY_API APTTrainerCharacter : public APTCharacterBase
{
	GENERATED_BODY()

public:
	APTTrainerCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** Move input from the controller: X = right, Y = forward, relative to the camera arm's yaw. */
	void HandleMoveInput(const FVector2D& Input);

	/** Zoom input: positive zooms in. Moves the target arm length; the arm follows smoothly. */
	void AddZoomInput(float Value);

	/**
	 * The third-person camera (the owner, 26/10: the top-down view stays, a key switches to this one): low behind the
	 * trainer, on this machine only (nothing replicates; movement already follows the arm's yaw). Off = the game camera.
	 */
	void SetThirdPersonCamera(bool bOn);
	bool IsThirdPersonCamera() const { return bThirdPerson; }
	/** Turns the third-person camera (degrees); the pitch stays inside ThirdPersonPitchRange. */
	void TurnThirdPersonCamera(float YawDelta, float PitchDelta);
	/** Degrees of camera turn per unit of mouse movement, while the turn button is held. */
	float GetThirdPersonTurnRate() const { return ThirdPersonTurnRate; }
	/** A press of the turn button that moved the mouse this little, this quickly, was a click (an interact), not a turn. */
	bool IsThirdPersonClick(float MouseTravel, double Seconds) const { return MouseTravel <= ThirdPersonClickMaxTravel && Seconds <= ThirdPersonClickMaxSeconds; }

	USpringArmComponent* GetCameraArm() const { return CameraArm; }
	UCameraComponent* GetCamera() const { return Camera; }
	UPTEmoteComponent* GetEmote() const { return Emote; }
	UPTAppearanceComponent* GetAppearance() const { return Appearance; }

	/**
	 * Direct control (masmorras.md): the creature this trainer is hidden in, or null. While set the trainer is not
	 * drawn, collides with nothing, does not walk and goes wherever the creature goes (attached to it), so the camera
	 * and what is relevant to the player follow the creature. Replicated to everyone; each machine hides its own copy.
	 */
	class APTCreatureCharacter* GetRidden() const { return Ridden; }
	/** Server: hides the trainer in Creature, or brings it back (null) where the creature stands. */
	void SetRidden(class APTCreatureCharacter* Creature);
	void RestorePassengerIdentity(AController* TrainerController);
	void RefreshPassengerCamera() { UpdateCameraActivation(); }
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** A player: its side is its PlayerState (shared with its creatures). */
	virtual FPTHostilityInfo GetHostilityInfo() const override;

	/** GameplayCue.Partner.Release / Recall and GameplayCue.Capture.Throw: the local cosmetic ball (APTBallFx). */
	virtual void HandleGameplayCue(AActor* MyTarget, FGameplayTag EventTag, EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters) override;

	/** How many release (or recall) cues this copy of the trainer has drawn (the acceptance battery reads it). */
	int32 GetBallFxCount(bool bRelease) const { return bRelease ? ReleaseFxCount : RecallFxCount; }
	/** How many capture throws (GameplayCue.Capture.Throw) this copy of the trainer has drawn. */
	int32 GetCaptureFxCount() const { return CaptureFxCount; }
	/** How many evolution flashes (GameplayCue.Creature.Evolve) this copy of the trainer has drawn. */
	int32 GetEvolveFxCount() const { return EvolveFxCount; }

	/** Where a ball leaves from and returns to: the hand socket, or an offset from the body. */
	FVector GetBallHandLocation() const;

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void NotifyControllerChanged() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Server: the trainer's ASC lives on the PlayerState; this body becomes its avatar (ADR-004). */
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;
	/** Clients (owner and other players' copies): same, once the PlayerState has replicated. */
	virtual void OnRep_PlayerState() override;
	UPROPERTY(ReplicatedUsing = OnRep_Ridden)
	TObjectPtr<class APTCreatureCharacter> Ridden;

	UFUNCTION()
	void OnRep_Ridden();
	/** On every machine: the copy of the trainer follows what Ridden says. */
	void ApplyRidden();

	/** The player's name (account data, not a localized string: shown as is). */
	virtual FText GetNameplateText() const override;

	/** Also stops a click-to-move on the owner when the trainer dies. */
	virtual void OnDeathStateChanged(bool bIsDead) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UPTOcclusionFadeComponent> OcclusionFade;

	/** Server-decided emotes, replicated to everyone (ADR-003). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Emote")
	TObjectPtr<UPTEmoteComponent> Emote;

	/** Body, outfits and dye from the PlayerState's record, replicated to players nearby (F13, ADR-007). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPTAppearanceComponent> Appearance;

	/** Fixed arm pitch in degrees (negative looks down). */
	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	float CameraPitch = -52.f;

	/** Fixed arm yaw in degrees. Movement is relative to it. */
	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	float CameraYaw = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	float DefaultArmLength = 1600.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	float FieldOfView = 50.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	float CameraLagSpeed = 8.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Zoom")
	float MinArmLength = 1300.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Zoom")
	float MaxArmLength = 1900.f;

	/** Arm length change per unit of zoom input (one mouse-wheel notch = 1). */
	UPROPERTY(EditDefaultsOnly, Category = "Camera|Zoom")
	float ZoomStep = 100.f;

	/** Interpolation speed toward the target arm length. */
	UPROPERTY(EditDefaultsOnly, Category = "Camera|Zoom")
	float ZoomInterpSpeed = 10.f;

	/** Update rate of the zoom smoothing timer while the arm is moving. */
	UPROPERTY(EditDefaultsOnly, Category = "Camera|Zoom")
	float ZoomUpdateRate = 60.f;

	/** The third-person test camera (SetThirdPersonCamera): pitch, its limits, arm, zoom range, view and look height. */
	UPROPERTY(EditDefaultsOnly, Category = "Camera|Third person")
	float ThirdPersonPitch = -14.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Third person")
	FVector2D ThirdPersonPitchRange = FVector2D(-60.f, 5.f);

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Third person")
	float ThirdPersonArmLength = 520.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Third person")
	FVector2D ThirdPersonArmRange = FVector2D(250.f, 1000.f);

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Third person")
	float ThirdPersonFieldOfView = 70.f;

	/** Where the camera looks, above the trainer's middle (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Camera|Third person")
	float ThirdPersonLookHeight = 70.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Third person")
	float ThirdPersonTurnRate = 2.5f;

	/** The right button turns the camera and still interacts: a press under this mouse travel and time is a click. */
	UPROPERTY(EditDefaultsOnly, Category = "Camera|Third person")
	float ThirdPersonClickMaxTravel = 6.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Third person")
	float ThirdPersonClickMaxSeconds = 0.35f;

private:
	/** Becomes the avatar of the PlayerState's ASC, if the PlayerState is known on this machine. */
	void InitFromPlayerState();
	void UpdateCameraActivation();
	void StepZoom();

	float TargetArmLength = 0.f;
	FTimerHandle ZoomTimer;
	bool bThirdPerson = false;
	/** -PTThirdPerson on the command line: the test camera from the start (once, when this body is the player's). */
	bool bThirdPersonFromCommandLineDone = false;

private:
	int32 ReleaseFxCount = 0;
	int32 CaptureFxCount = 0;
	int32 EvolveFxCount = 0;
	int32 RecallFxCount = 0;
	TSharedPtr<struct FStreamableHandle> BallFxHandle;
};
