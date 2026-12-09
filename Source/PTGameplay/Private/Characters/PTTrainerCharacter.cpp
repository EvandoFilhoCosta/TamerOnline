// Copyright TamerOnline. All Rights Reserved.

#include "Characters/PTTrainerCharacter.h"
#include "World/PTSurf.h"
#include "World/PTRideLook.h"
#include "World/PTMount.h"
#include "EngineUtils.h"
#include "Creatures/PTCreatureVisualComponent.h"
#include "Combat/PTMoveVfxActor.h"
#include "Characters/PTCreatureCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "Appearance/PTAppearanceComponent.h"
#include "Camera/PTCameraMath.h"
#include "Camera/PTOcclusionFadeComponent.h"
#include "Creatures/PTBallFx.h"
#include "Creatures/PTCreatureSettings.h"
#include "Emote/PTEmoteComponent.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Input/PTClickToMoveComponent.h"
#include "PTGameplayTags.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "TimerManager.h"

APTTrainerCharacter::APTTrainerCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Deep water asks for a creature that can Surf (the server decides; night item 1).
	CreateDefaultSubobject<UPTSurfComponent>(TEXT("Surf"));
	// Riding and flying on the team's creature (night item 2).
	CreateDefaultSubobject<UPTMountComponent>(TEXT("Mount"));
	// What carries the trainer, drawn: the creature under it on the ground, in the air and on the water (local).
	CreateDefaultSubobject<UPTRideLookComponent>(TEXT("RideLook"));
	CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	CameraArm->SetupAttachment(RootComponent);
	CameraArm->SetUsingAbsoluteRotation(true);
	CameraArm->bDoCollisionTest = false;
	CameraArm->bInheritPitch = false;
	CameraArm->bInheritYaw = false;
	CameraArm->bInheritRoll = false;
	CameraArm->bEnableCameraLag = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraArm, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;

	OcclusionFade = CreateDefaultSubobject<UPTOcclusionFadeComponent>(TEXT("OcclusionFade"));

	Emote = CreateDefaultSubobject<UPTEmoteComponent>(TEXT("Emote"));

	Appearance = CreateDefaultSubobject<UPTAppearanceComponent>(TEXT("Appearance"));

	// Players are considered for replication 30 times a second, the server tick rate (docs/gdd/rede.md).
	// Editable in BP_Trainer (Replication > Net Update Frequency).
	SetNetUpdateFrequency(30.f);
}

void APTTrainerCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// Applied here, not in the constructor, so the Blueprint shell's EditDefaultsOnly values win.
	CameraArm->SetWorldRotation(FRotator(CameraPitch, CameraYaw, 0.f));
	CameraArm->TargetArmLength = FMath::Clamp(DefaultArmLength, MinArmLength, MaxArmLength);
	CameraArm->CameraLagSpeed = CameraLagSpeed;
	Camera->SetFieldOfView(FieldOfView);
	TargetArmLength = CameraArm->TargetArmLength;

	UpdateCameraActivation();
}

void APTTrainerCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Clients: the PlayerState may have arrived before this body did, so OnRep_PlayerState already ran without us.
	if (!HasAuthority())
	{
		InitFromPlayerState();
	}
}

void APTTrainerCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	InitFromPlayerState();

	// The record outlives the body: a respawned trainer looks the same (F13).
	if (const APTPlayerState* PS = GetPlayerState<APTPlayerState>())
	{
		Appearance->ServerSetAppearance(PS->GetAppearance());
	}
}

void APTTrainerCharacter::UnPossessed()
{
	AController* Previous = GetController();
	if (!Ridden)
	{
		UninitAbilitySystem();
	}
	Super::UnPossessed();
	if (Ridden)
	{
		RestorePassengerIdentity(Previous);
	}
}

void APTTrainerCharacter::RestorePassengerIdentity(AController* TrainerController)
{
	if (HasAuthority() && TrainerController)
	{
		SetOwner(TrainerController);
		SetPlayerState(TrainerController->PlayerState);
	}
}

void APTTrainerCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	InitFromPlayerState();
}

FPTHostilityInfo APTTrainerCharacter::GetHostilityInfo() const
{
	FPTHostilityInfo Info;
	Info.Actor = this;
	Info.Faction = EPTFaction::Player;
	Info.Side = GetPlayerState();
	Info.Kind = EPTBodyKind::Trainer;
	if (const APTPlayerState* Trainer = GetPlayerState<APTPlayerState>())
	{
		Info.bHasActiveCreature = Trainer->HasActiveCreature();
	}
	// GroupId: the party id comes with parties (M8).
	return Info;
}

FVector APTTrainerCharacter::GetBallHandLocation() const
{
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	const USkeletalMeshComponent* Body = GetMesh();
	return Body && Body->DoesSocketExist(Settings->BallHandSocket) ? Body->GetSocketLocation(Settings->BallHandSocket)
		: GetActorLocation() + GetActorRotation().RotateVector(Settings->BallHandOffset);
}

void APTTrainerCharacter::HandleGameplayCue(AActor* MyTarget, FGameplayTag EventTag, EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters)
{
	Super::HandleGameplayCue(MyTarget, EventTag, EventType, Parameters);

	const bool bRelease = EventTag == PTTags::GameplayCue_Partner_Release;
	const bool bCapture = EventTag == PTTags::GameplayCue_Capture_Throw;
	// An evolution (provisional, until the VFX library): the flash of a release where the creature is.
	const bool bEvolve = EventTag == PTTags::GameplayCue_Creature_Evolve;
	if (EventType != EGameplayCueEvent::Executed || IsNetMode(NM_DedicatedServer) || (!bRelease && !bCapture && !bEvolve && EventTag != PTTags::GameplayCue_Partner_Recall))
	{
		return;
	}
	(bEvolve ? EvolveFxCount : bCapture ? CaptureFxCount : bRelease ? ReleaseFxCount : RecallFxCount)++;
	if (bEvolve)
	{
		// The evolution on the screen (2026-10-14): the body that is out glows white inside a shell of light, and the
		// server changes it into the new one when the glow ends (EvolveRevealSeconds); a creature in its ball only shines.
		const float Seconds = GetDefault<UPTCreatureSettings>()->EvolveRevealSeconds;
		for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It; ++It)
		{
			if (FVector::DistSquared(It->GetActorLocation(), Parameters.Location) < FMath::Square(150.f) && It->GetVisual())
			{
				It->GetVisual()->PlayEvolveGlow(Seconds);
				break;
			}
		}
		APTMoveVfxActor::SpawnEvolution(*GetWorld(), Parameters.Location, Parameters.RawMagnitude, Seconds);
		return;
	}
	// A capture: how many times the ball shakes, and whether it closes or breaks (the server already decided).
	const int32 Shakes = FMath::RoundToInt32(Parameters.NormalizedMagnitude);
	const bool bCaught = Parameters.GameplayEffectLevel > 0;
	const FSoftClassPath FxClass = GetDefault<UPTCreatureSettings>()->BallFxClass;
	if (FxClass.IsNull())
	{
		return;
	}
	// A local cosmetic actor (block 7): loaded asynchronously the first time, then at once.
	const FVector Creature = Parameters.Location;
	const float HalfHeight = Parameters.RawMagnitude;
	BallFxHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(FxClass,
		FStreamableDelegate::CreateWeakLambda(this, [this, FxClass, bRelease, bCapture, bEvolve, Shakes, bCaught, Creature, HalfHeight]()
		{
			UClass* Class = FxClass.ResolveClass();
			if (!Class || !Class->IsChildOf<APTBallFx>())
			{
				return;
			}
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			const FVector Hand = bEvolve ? Creature : GetBallHandLocation();
			if (APTBallFx* Fx = GetWorld()->SpawnActor<APTBallFx>(Class, Hand, FRotator::ZeroRotator, Params))
			{
				if (bCapture)
				{
					Fx->PlayCapture(Hand, Creature, HalfHeight, Shakes, bCaught);
				}
				else if (bRelease || bEvolve)
				{
					Fx->PlayRelease(Hand, Creature, HalfHeight);
				}
				else
				{
					Fx->PlayRecall(Hand, Creature, HalfHeight);
				}
			}
		}));
}

void APTTrainerCharacter::OnDeathStateChanged(bool bIsDead)
{
	Super::OnDeathStateChanged(bIsDead);

	if (bIsDead && IsLocallyControlled())
	{
		if (const APTPlayerController* PC = GetController<APTPlayerController>())
		{
			if (UPTClickToMoveComponent* ClickToMove = PC->GetClickToMove())
			{
				ClickToMove->Cancel();
			}
		}
	}
}

FText APTTrainerCharacter::GetNameplateText() const
{
	const APlayerState* PS = GetPlayerState();
	return PS ? FText::AsCultureInvariant(PS->GetPlayerName()) : FText::GetEmpty();
}

void APTTrainerCharacter::InitFromPlayerState()
{
	if (APTPlayerState* PS = GetPlayerState<APTPlayerState>())
	{
		InitAbilitySystem(PS->GetAbilitySystemComponent(), PS);
	}
}

void APTTrainerCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();
	UpdateCameraActivation();
}

void APTTrainerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ZoomTimer);
	Super::EndPlay(EndPlayReason);
}

void APTTrainerCharacter::UpdateCameraActivation()
{
	// The camera rig only matters to the player who sees through it: off on the server and on other clients' copies.
	const bool bLocal = IsLocallyControlled() || (Ridden && Ridden->IsLocallyControlled());
	CameraArm->SetComponentTickEnabled(bLocal);
	Camera->SetActive(bLocal);
	OcclusionFade->SetActive(bLocal);
	if (bLocal && !bThirdPersonFromCommandLineDone && IsLocallyControlled())
	{
		bThirdPersonFromCommandLineDone = true;
		if (FParse::Param(FCommandLine::Get(), TEXT("PTThirdPerson")))
		{
			SetThirdPersonCamera(true);
		}
	}
}

void APTTrainerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, Ridden);
}

void APTTrainerCharacter::SetRidden(APTCreatureCharacter* Creature)
{
	if (HasAuthority() && Ridden != Creature)
	{
		Ridden = Creature;
		ApplyRidden();
	}
}

void APTTrainerCharacter::OnRep_Ridden()
{
	ApplyRidden();
}

void APTTrainerCharacter::ApplyRidden()
{
	UpdateCameraActivation();
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (Ridden)
	{
		// Hidden inside the creature: a passenger, not a walker (the creature moves through its own movement component).
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
		AttachToActor(Ridden, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	}
	else
	{
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		SetActorRotation(FRotator(0.0, GetActorRotation().Yaw, 0.0));
		SetActorEnableCollision(true);
		SetActorHiddenInGame(false);
		Movement->SetMovementMode(MOVE_Falling); // it lands where the creature stood
	}
}

void APTTrainerCharacter::HandleMoveInput(const FVector2D& Input)
{
	const FVector Direction = PTCameraMath::MoveDirectionFromYaw(CameraArm->GetComponentRotation().Yaw, Input);
	AddMovementInput(Direction.GetSafeNormal(), Input.Size());
}

void APTTrainerCharacter::SetThirdPersonCamera(bool bOn)
{
	bThirdPerson = bOn;
	const float Yaw = CameraArm->GetComponentRotation().Yaw;
	CameraArm->SetWorldRotation(FRotator(bOn ? ThirdPersonPitch : CameraPitch, bOn ? Yaw : CameraYaw, 0.f));
	// Low behind the trainer the arm must not pass through walls and trees; from above it never meets any.
	CameraArm->bDoCollisionTest = bOn;
	CameraArm->TargetOffset = FVector(0.f, 0.f, bOn ? ThirdPersonLookHeight : 0.f);
	Camera->SetFieldOfView(bOn ? ThirdPersonFieldOfView : FieldOfView);
	TargetArmLength = bOn ? ThirdPersonArmLength : FMath::Clamp(DefaultArmLength, MinArmLength, MaxArmLength);
	CameraArm->TargetArmLength = TargetArmLength;
	GetWorldTimerManager().ClearTimer(ZoomTimer);
}

void APTTrainerCharacter::TurnThirdPersonCamera(float YawDelta, float PitchDelta)
{
	if (!bThirdPerson)
	{
		return;
	}
	const FRotator Now = CameraArm->GetComponentRotation();
	const float Pitch = FMath::Clamp(Now.Pitch + PitchDelta, ThirdPersonPitchRange.X, ThirdPersonPitchRange.Y);
	CameraArm->SetWorldRotation(FRotator(Pitch, Now.Yaw + YawDelta, 0.f));
}

void APTTrainerCharacter::AddZoomInput(float Value)
{
	const FVector2D Range = bThirdPerson ? ThirdPersonArmRange : FVector2D(MinArmLength, MaxArmLength);
	TargetArmLength = PTCameraMath::ClampZoom(TargetArmLength, Value, ZoomStep, Range.X, Range.Y);

	if (!GetWorldTimerManager().IsTimerActive(ZoomTimer) && ZoomUpdateRate > 0.f)
	{
		GetWorldTimerManager().SetTimer(ZoomTimer, this, &ThisClass::StepZoom, 1.f / ZoomUpdateRate, true);
	}
}

void APTTrainerCharacter::StepZoom()
{
	const float DeltaTime = 1.f / ZoomUpdateRate;
	CameraArm->TargetArmLength = FMath::FInterpTo(CameraArm->TargetArmLength, TargetArmLength, DeltaTime, ZoomInterpSpeed);

	if (FMath::IsNearlyEqual(CameraArm->TargetArmLength, TargetArmLength, 1.f))
	{
		CameraArm->TargetArmLength = TargetArmLength;
		GetWorldTimerManager().ClearTimer(ZoomTimer);
	}
}
