// Copyright TamerOnline. All Rights Reserved.

#include "Emote/PTEmoteComponent.h"
#include "Emote/PTEmoteSet.h"
#include "Animation/PTAnimationChecks.h"
#include "Combat/PTCombatLibrary.h"
#include "PTGameplay.h"
#include "Animation/AnimMontage.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

UPTEmoteComponent::UPTEmoteComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UPTEmoteComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UPTEmoteComponent, EmoteState);
}

void UPTEmoteComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MovementTimer);
		World->GetTimerManager().ClearTimer(EndTimer);
	}
	Super::EndPlay(EndPlayReason);
}

EPTEmoteStartResult UPTEmoteComponent::ServerStartEmote(int32 Index)
{
	if (!ensureMsgf(GetOwner() && GetOwner()->HasAuthority(), TEXT("ServerStartEmote is server only")))
	{
		return EPTEmoteStartResult::NotAllowedNow;
	}
	if (!EmoteSet)
	{
		// A setup problem, not the player's fault: never counted against them.
		UE_LOG(LogPTGameplay, Error, TEXT("%s: no EmoteSet on %s (run Tools/unreal/m1_net_emote_assets.py)"), *GetNameSafe(GetOwner()), *GetName());
		return EPTEmoteStartResult::NotAllowedNow;
	}
	if (!EmoteSet->Emotes.IsValidIndex(Index) || Index >= FPTEmoteState::None
		|| (EmoteSet->Emotes[Index].Montage.IsNull() && !EmoteSet->Emotes[Index].IsClipEmote()))
	{
		return EPTEmoteStartResult::InvalidEmote;
	}

	const ACharacter* Character = GetCharacter();
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement || Movement->IsFalling() || UPTCombatLibrary::IsDead(Character))
	{
		return EPTEmoteStartResult::NotAllowedNow;
	}

	EmoteState.Index = static_cast<uint8>(Index);
	++EmoteState.Sequence;
	ApplyEmoteState();
	return EPTEmoteStartResult::Started;
}

void UPTEmoteComponent::ServerStopEmote()
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !IsEmoting())
	{
		return;
	}
	EmoteState.Index = FPTEmoteState::None;
	ApplyEmoteState();
}

void UPTEmoteComponent::OnRep_EmoteState()
{
	ApplyEmoteState();
}

void UPTEmoteComponent::ApplyEmoteState()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	World->GetTimerManager().ClearTimer(EndTimer);

	if (!IsEmoting())
	{
		StopMovementWatch();
		StopMontageLocally();
		return;
	}

	EmoteStartTime = World->GetTimeSeconds();
	StartMovementWatch();

	const uint8 Index = EmoteState.Index;
	const uint8 Sequence = EmoteState.Sequence;
	if (FindLoadedMontage(Index))
	{
		OnMontageReady(Index, Sequence);
		return;
	}
	if (!EmoteSet || !EmoteSet->Emotes.IsValidIndex(Index))
	{
		return;
	}
	if (EmoteSet->Emotes[Index].IsClipEmote())
	{
		// A clip emote (M2 S8): the body's own animation data has the clip; the server only keeps the time.
		const FPTEmoteDefinition& Emote = EmoteSet->Emotes[Index];
		if (GetOwner()->HasAuthority())
		{
			World->GetTimerManager().SetTimer(EndTimer, this, &ThisClass::ServerStopEmote, Emote.ClipSeconds, false);
		}
		if (!IsNetMode(NM_DedicatedServer))
		{
			PlayingClipEmote = Emote.Id;
			OnClipEmote.Broadcast(Emote.Id, true);
		}
		return;
	}

	// Soft reference: loaded on first use on every machine (the server needs it for the length).
	const TSoftObjectPtr<UAnimMontage> Montage = EmoteSet->Emotes[Index].Montage;
	TWeakObjectPtr<ThisClass> WeakThis(this);
	UAssetManager::GetStreamableManager().RequestAsyncLoad(Montage.ToSoftObjectPath(), [WeakThis, Montage, Index, Sequence]()
	{
		ThisClass* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}
		UAnimMontage* Loaded = Montage.Get();
		if (!Loaded)
		{
			UE_LOG(LogPTGameplay, Warning, TEXT("%s: emote montage %s failed to load"), *GetNameSafe(Self->GetOwner()), *Montage.ToString());
			return;
		}
		// Data error (UPTEmoteSet validation reports it too): the body would lunge locally and be snapped back.
		PTAnimation::WarnIfRootMotion(Loaded, Self->GetOwner(), TEXT("emote"));
		if (Self->LoadedMontages.Num() <= Index)
		{
			Self->LoadedMontages.SetNum(Index + 1);
		}
		Self->LoadedMontages[Index] = Loaded;
		Self->OnMontageReady(Index, Sequence);
	});
}

void UPTEmoteComponent::OnMontageReady(uint8 Index, uint8 Sequence)
{
	// The state may have moved on while the montage was loading.
	if (EmoteState.Index != Index || EmoteState.Sequence != Sequence)
	{
		return;
	}
	UAnimMontage* Montage = FindLoadedMontage(Index);
	if (!Montage)
	{
		return;
	}

	// The server ends the emote when the montage is over, so a client that becomes relevant later doesn't replay it.
	if (GetOwner()->HasAuthority())
	{
		const float Length = Montage->GetPlayLength() / FMath::Max(Montage->RateScale, UE_KINDA_SMALL_NUMBER);
		GetWorld()->GetTimerManager().SetTimer(EndTimer, this, &ThisClass::ServerStopEmote, FMath::Max(Length, UE_KINDA_SMALL_NUMBER), false);
	}

	// Presentation only; the owner skips it if it already stopped this emote by moving (predicted stop).
	if (IsNetMode(NM_DedicatedServer) || LocallyStoppedSequence == Sequence)
	{
		return;
	}
	if (ACharacter* Character = GetCharacter())
	{
		const float Played = Character->PlayAnimMontage(Montage);
		if (Played > 0.f)
		{
			PlayingMontage = Montage;
		}
		UE_LOG(LogPTGameplay, Verbose, TEXT("%s: emote montage %s %s"), *GetNameSafe(Character), *GetNameSafe(Montage), Played > 0.f ? TEXT("plays") : TEXT("did not play"));
	}
}

void UPTEmoteComponent::StopMontageLocally()
{
	if (!PlayingClipEmote.IsNone())
	{
		const FName Id = PlayingClipEmote;
		PlayingClipEmote = NAME_None;
		OnClipEmote.Broadcast(Id, false);
	}
	if (PlayingMontage)
	{
		if (ACharacter* Character = GetCharacter())
		{
			Character->StopAnimMontage(PlayingMontage);
		}
		PlayingMontage = nullptr;
	}
}

void UPTEmoteComponent::StartMovementWatch()
{
	// Only the server (the authority) and the owner (who knows its own input at once) watch; other clients follow the state.
	const ACharacter* Character = GetCharacter();
	if (!Character || (!Character->HasAuthority() && !Character->IsLocallyControlled()))
	{
		return;
	}
	GetWorld()->GetTimerManager().SetTimer(MovementTimer, this, &ThisClass::CheckMovement, MovementCheckInterval, true);
}

void UPTEmoteComponent::StopMovementWatch()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MovementTimer);
	}
}

void UPTEmoteComponent::CheckMovement()
{
	if (!IsEmoting())
	{
		StopMovementWatch();
		return;
	}
	if (GetWorld()->GetTimeSeconds() - EmoteStartTime < MovementCancelGrace)
	{
		return;
	}

	const ACharacter* Character = GetCharacter();
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	// Acceleration is movement input (keys, stick, joystick or click-to-move steering), not braking.
	if (!Movement || Movement->GetCurrentAcceleration().IsNearlyZero())
	{
		return;
	}

	if (Character->HasAuthority())
	{
		ServerStopEmote();
	}
	else
	{
		// Owner: stop now instead of waiting a round trip; the server's stop arrives later and changes nothing.
		LocallyStoppedSequence = EmoteState.Sequence;
		StopMontageLocally();
		StopMovementWatch();
	}
}

ACharacter* UPTEmoteComponent::GetCharacter() const
{
	return GetOwner<ACharacter>();
}

UAnimMontage* UPTEmoteComponent::FindLoadedMontage(int32 Index) const
{
	return LoadedMontages.IsValidIndex(Index) ? LoadedMontages[Index].Get() : nullptr;
}

void UPTEmoteComponent::SetBodyEmoteSet(UPTEmoteSet* BodySet)
{
	if (!DefaultEmoteSet)
	{
		DefaultEmoteSet = EmoteSet;
	}
	UPTEmoteSet* Wanted = BodySet ? BodySet : DefaultEmoteSet.Get();
	if (Wanted != EmoteSet)
	{
		EmoteSet = Wanted;
		LoadedMontages.Reset(); // they were the other set's, by index
		UE_LOG(LogPTGameplay, Log, TEXT("%s: emote set %s (%d emotes)"), *GetNameSafe(GetOwner()), *GetNameSafe(EmoteSet), EmoteSet ? EmoteSet->Emotes.Num() : 0);
	}
}
