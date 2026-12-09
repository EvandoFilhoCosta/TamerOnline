// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTHitShake.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTCombatSettings.h"
#include "Framework/PTPlayerController.h"
#include "Targeting/PTTargetSelectionComponent.h"
#include "PTOptionsSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

FVector PTHitShake::ComputeOffset(float Elapsed, float Duration, float Amplitude, float Frequency)
{
	if (Duration <= 0.f || Elapsed <= 0.f || Elapsed >= Duration)
	{
		return FVector::ZeroVector;
	}
	const float Decay = 1.f - Elapsed / Duration;
	const float Phase = Elapsed * Frequency * UE_TWO_PI;
	// Camera-local: Y is the screen's right, Z its up. The two waves are a quarter apart, so the length stays under 1.
	return FVector(0.f, FMath::Sin(Phase), FMath::Cos(Phase) * 0.6f).GetClampedToMaxSize(1.f) * Amplitude * Decay;
}

void PTHitShake::NotifyHit(const AActor& Victim)
{
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	const UWorld* World = Victim.GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	APTPlayerController* Local = GameInstance ? Cast<APTPlayerController>(GameInstance->GetFirstLocalPlayerController(World)) : nullptr;
	const UPTOptionsSubsystem* Options = UPTOptionsSubsystem::Get(&Victim);
	if (!Settings->bHitShake || (Options && !Options->GetOptions().bCameraShake) || !Local || !Local->PlayerCameraManager)
	{
		return; // a dedicated server, or the switch is off
	}
	const APTCreatureCharacter* Creature = Cast<APTCreatureCharacter>(&Victim);
	const bool bOwnPartner = Creature && Creature->IsPartner() && Creature->GetOwner() == Local;
	const bool bOwnTarget = Local->GetTargetSelection() && Local->GetTargetSelection()->GetSelected() == &Victim;
	if (bOwnPartner || bOwnTarget)
	{
		Local->PlayerCameraManager->StartCameraShake(UPTHitCameraShake::StaticClass(), 1.f);
	}
}

void UPTHitShakePattern::GetShakePatternInfoImpl(FCameraShakeInfo& OutInfo) const
{
	OutInfo.Duration = FCameraShakeDuration(FMath::Max(GetDefault<UPTCombatSettings>()->HitShakeSeconds, 0.f));
}

void UPTHitShakePattern::StartShakePatternImpl(const FCameraShakePatternStartParams& /*Params*/)
{
	Elapsed = 0.f;
}

void UPTHitShakePattern::UpdateShakePatternImpl(const FCameraShakePatternUpdateParams& Params, FCameraShakePatternUpdateResult& OutResult)
{
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	Elapsed += Params.DeltaTime;
	OutResult.Location = PTHitShake::ComputeOffset(Elapsed, Settings->HitShakeSeconds, Settings->HitShakeAmplitude * Params.GetTotalScale(), Settings->HitShakeFrequency);
}

bool UPTHitShakePattern::IsFinishedImpl() const
{
	return Elapsed >= GetDefault<UPTCombatSettings>()->HitShakeSeconds;
}

UPTHitCameraShake::UPTHitCameraShake(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UPTHitShakePattern>(TEXT("RootShakePattern")))
{
	bSingleInstance = true;
}
