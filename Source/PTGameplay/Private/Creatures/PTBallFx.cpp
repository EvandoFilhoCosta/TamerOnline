// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTBallFx.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTLocalCreatureVisuals.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	// The last beat of a capture, after the server already decided and told: purely for the eye.
	constexpr float CaptureEndSeconds = 0.9f; // long enough to read the result light
	constexpr float CaptureShakeDegrees = 25.f;
}

FVector PTBallFx::ArcPoint(const FVector& From, const FVector& To, float Height, float Alpha)
{
	const float T = FMath::Clamp(Alpha, 0.f, 1.f);
	return FMath::Lerp(From, To, T) + FVector(0.f, 0.f, Height * 4.f * T * (1.f - T));
}

float PTBallFx::Pulse(float Alpha)
{
	return FMath::Sin(UE_PI * FMath::Clamp(Alpha, 0.f, 1.f));
}

APTBallFx::APTBallFx()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	SetCanBeDamaged(false);

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	const auto MakePart = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Root);
		Part->SetUsingAbsoluteLocation(true);
		Part->SetUsingAbsoluteRotation(true);
		Part->SetUsingAbsoluteScale(true);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		Part->SetCastShadow(false);
		Part->SetCanEverAffectNavigation(false);
		return Part;
	};
	Ball = MakePart(TEXT("Ball"));
	Flash = MakePart(TEXT("Flash"));
	Beam = MakePart(TEXT("Beam"));
}

void APTBallFx::PlayRelease(const FVector& InHand, const FVector& InCreature, float InHalfHeight)
{
	Begin(true, InHand, InCreature, InHalfHeight);
}

void APTBallFx::PlayRecall(const FVector& InHand, const FVector& InCreature, float InHalfHeight)
{
	Begin(false, InHand, InCreature, InHalfHeight);
}

void APTBallFx::PlayCapture(const FVector& InHand, const FVector& InCreature, float InHalfHeight, int32 Shakes, bool bCaught)
{
	bCapture = true;
	CaptureShakes = FMath::Max(Shakes, 0);
	bCaptureCaught = bCaught;
	Begin(true, InHand, InCreature, InHalfHeight);
}

void APTBallFx::Begin(bool bInRelease, const FVector& InHand, const FVector& InCreature, float InHalfHeight)
{
	bRelease = bInRelease;
	Hand = InHand;
	Creature = InCreature;
	HalfHeight = InHalfHeight;
	BallBaseScale = Ball->GetRelativeScale3D();
	StartTime = GetWorld()->GetTimeSeconds();
	UseLocalBall();
	Step();
	// A short timer instead of a tick (CLAUDE.md): 60 steps a second for an effect of a second or less.
	GetWorldTimerManager().SetTimer(Timer, this, &ThisClass::Step, 1.f / 60.f, true);
}

void APTBallFx::Step()
{
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	const float Elapsed = static_cast<float>(GetWorld()->GetTimeSeconds() - StartTime);
	// A cosmetic actor with no collision: placing its parts directly is fine (rule 2 is about bodies that walk).
	const float FlashSize = FMath::Max(HalfHeight, 1.f) * Settings->BallFlashScale / 50.f;  // the engine sphere is 100 cm wide
	bool bDone = false;
	if (bCapture)
	{
		// The throw; the body's glow shrinks into the ball; the ball rocks on the ground; then it closes or breaks.
		const FVector Ground = Creature - FVector(0.f, 0.f, HalfHeight);
		const float Throw = FMath::Max(Settings->BallThrowSeconds, 0.01f);
		const float Absorb = FMath::Max(Settings->CaptureAbsorbSeconds, 0.01f);
		const float Shake = FMath::Max(Settings->CaptureShakeSeconds, 0.01f);
		const float AbsorbAlpha = FMath::Clamp((Elapsed - Throw) / Absorb, 0.f, 1.f);
		const float ShakeTime = Elapsed - Throw - Absorb;
		const float EndAlpha = (ShakeTime - CaptureShakes * Shake) / CaptureEndSeconds;
		const bool bShaking = ShakeTime > 0.f && EndAlpha < 0.f;
		Ball->SetWorldLocation(PTBallFx::ArcPoint(Hand, Ground, Settings->BallArcHeight, Elapsed / Throw));
		Ball->SetWorldRotation(Elapsed < Throw ? FRotator(Elapsed * -720.f, 0.f, 0.f)
			: FRotator(0.f, 0.f, bShaking ? CaptureShakeDegrees * FMath::Sin(ShakeTime / Shake * UE_TWO_PI) : 0.f));
		const float End = FMath::Clamp(EndAlpha, 0.f, 1.f);
		// Caught: a small pulse. Broken: the ball swells and is gone in a flash.
		Ball->SetWorldScale3D(BallBaseScale * (bCaptureCaught ? 1.f + 0.25f * PTBallFx::Pulse(End) : 1.f + 1.5f * End));
		Ball->SetVisibility(bCaptureCaught || End < 0.6f);
		const bool bGlow = Elapsed > Throw && AbsorbAlpha < 1.f;
		const bool bResult = EndAlpha > 0.f;
		if (bResult && !bResultShown)
		{
			// The result light: green = caught, red = the ball broke.
			bResultShown = true;
			if (UMaterialInterface* Glow = bCaptureCaught ? CaughtGlowMaterial : BrokeGlowMaterial)
			{
				Flash->SetMaterial(0, Glow);
			}
		}
		Flash->SetWorldLocation(bResult ? Ground : Creature);
		Flash->SetWorldScale3D(FVector(FlashSize * (bResult ? (bCaptureCaught ? 0.6f : 1.f) * PTBallFx::Pulse(End) : 1.f - AbsorbAlpha)));
		Flash->SetVisibility(bGlow || bResult);
		Beam->SetVisibility(false);
		bDone = EndAlpha >= 1.f;
	}
	else if (bRelease)
	{
		const FVector Ground = Creature - FVector(0.f, 0.f, HalfHeight);
		const float Throw = FMath::Max(Settings->BallThrowSeconds, 0.01f);
		const float Open = Elapsed <= Throw ? 0.f : (Elapsed - Throw) / FMath::Max(Settings->BallOpenSeconds, 0.01f);
		// The throw, then the ball opens on the ground: it swells while the flash grows and fades where the creature is.
		Ball->SetWorldLocation(PTBallFx::ArcPoint(Hand, Ground, Settings->BallArcHeight, Elapsed / Throw));
		Ball->SetWorldRotation(FRotator(Elapsed * -720.f, 0.f, 0.f));
		Ball->SetWorldScale3D(BallBaseScale * (1.f + 0.6f * PTBallFx::Pulse(Open)));
		Flash->SetWorldLocation(Creature);
		Flash->SetWorldScale3D(FVector(FlashSize * PTBallFx::Pulse(Open)));
		Flash->SetVisibility(Open > 0.f);
		Beam->SetVisibility(false);
		bDone = Open >= 1.f;
	}
	else
	{
		// The recall: the ball waits in the hand, a beam joins it to the creature's spot and a flash shrinks there.
		const float Alpha = Elapsed / FMath::Max(Settings->BallRecallSeconds, 0.01f);
		const FVector Span = Hand - Creature;
		Ball->SetWorldLocation(Hand);
		Flash->SetWorldLocation(Creature);
		Flash->SetWorldScale3D(FVector(FlashSize * (1.f - FMath::Clamp(Alpha, 0.f, 1.f))));
		Beam->SetWorldLocation(Creature + Span * 0.5f);
		Beam->SetWorldRotation(FRotationMatrix::MakeFromZ(Span.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector)).Rotator());
		const float Width = Settings->BallBeamWidth * PTBallFx::Pulse(Alpha) / 100.f;  // the engine cylinder is 100 cm wide and tall
		Beam->SetWorldScale3D(FVector(Width, Width, Span.Size() / 100.f));
		bDone = Alpha >= 1.f;
	}
	if (bDone)
	{
		GetWorldTimerManager().ClearTimer(Timer);
		Destroy();
	}
}

void APTBallFx::UseLocalBall()
{
#if !UE_BUILD_SHIPPING
	// The local placeholder ball (third-party, never committed), on a machine that imported it; else the Blueprint's sphere.
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	if (!Catalog)
	{
		return;
	}
	Catalog->RequestLocalVisuals([WeakThis = TWeakObjectPtr<ThisClass>(this)](const UPTLocalCreatureVisuals* Visuals)
	{
		ThisClass* Self = WeakThis.Get();
		if (!Self || !Visuals || Visuals->BallMesh.IsNull())
		{
			return;
		}
		const TSoftObjectPtr<UStaticMesh> Mesh = Visuals->BallMesh;
		const float Scale = Visuals->BallScale;
		Self->BallHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Mesh.ToSoftObjectPath(),
			FStreamableDelegate::CreateWeakLambda(Self, [Self, Mesh, Scale]()
			{
				if (UStaticMesh* Loaded = Mesh.Get())
				{
					Self->Ball->EmptyOverrideMaterials();  // the mesh brings its own materials
					Self->Ball->SetStaticMesh(Loaded);
					Self->BallBaseScale = FVector(Scale);
				}
			}));
	});
#endif
}
