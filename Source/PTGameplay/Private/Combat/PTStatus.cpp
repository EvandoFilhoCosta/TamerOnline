// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTStatus.h"
#include "Abilities/PTCombatEffects.h"
#include "Combat/PTCombatLibrary.h"
#include "Combat/PTCombatResolution.h"
#include "Combat/PTCombatSettings.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"

const FGameplayTagContainer& PTStatus::GetAll()
{
	static const FGameplayTagContainer All = FGameplayTagContainer::CreateFromArray(
		TArray<FGameplayTag>{ PTTags::Status_Burn, PTTags::Status_Poison, PTTags::Status_Paralysis, PTTags::Status_Sleep, PTTags::Status_Freeze, PTTags::Status_Confusion });
	return All;
}

bool PTStatus::IsImmune(const FGameplayTag& Status, const FGameplayTagContainer& BodyTags)
{
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	const FGameplayTagContainer& Immune = Status == PTTags::Status_Burn ? Settings->BurnImmuneTypes
		: Status == PTTags::Status_Poison ? Settings->PoisonImmuneTypes
		: Status == PTTags::Status_Sleep ? Settings->SleepImmuneTypes
		: Status == PTTags::Status_Freeze ? Settings->FreezeImmuneTypes
		: Status == PTTags::Status_Confusion ? Settings->ConfusionImmuneTypes : Settings->ParalysisImmuneTypes;
	return BodyTags.HasAnyExact(Immune);
}

bool PTStatus::ParalysisBlocks(float FailChance, float Value)
{
	return Value < FMath::Clamp(FailChance, 0.f, 1.f);
}

EPTMoveBlock PTStatus::MoveBlock(const FGameplayTagContainer& BodyTags, float ParalysisChance, float ParalysisDraw, float ConfusionChance, float ConfusionDraw)
{
	if (BodyTags.HasTagExact(PTTags::Status_Sleep))
	{
		return EPTMoveBlock::Sleep;
	}
	if (BodyTags.HasTagExact(PTTags::Status_Freeze))
	{
		return EPTMoveBlock::Freeze;
	}
	if (BodyTags.HasTagExact(PTTags::Status_Confusion) && ConfusionDraw < FMath::Clamp(ConfusionChance, 0.f, 1.f))
	{
		return EPTMoveBlock::Confusion;
	}
	return BodyTags.HasTagExact(PTTags::Status_Paralysis) && ParalysisBlocks(ParalysisChance, ParalysisDraw) ? EPTMoveBlock::Paralysis : EPTMoveBlock::None;
}

bool PTStatus::EndsOnHit(const FGameplayTag& Status, float Damage, const FGameplayTag& DamageType)
{
	if (Damage <= 0.f)
	{
		return false;
	}
	return Status == PTTags::Status_Sleep || (Status == PTTags::Status_Freeze && DamageType == PTTags::Type_Fire);
}

bool PTStatus::CheckMove(UAbilitySystemComponent& Attacker, const AActor* Body)
{
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	FGameplayTagContainer Tags;
	Attacker.GetOwnedGameplayTags(Tags);
	// Combat rolls, like accuracy: not a reward, so not in the F15 log.
	const EPTMoveBlock Block = MoveBlock(Tags, Settings->ParalysisFailChance, FMath::FRand(), Settings->ConfusionSelfHitChance, FMath::FRand());
	if (Block == EPTMoveBlock::None)
	{
		return false;
	}
	UE_LOG(LogPTGameplay, Verbose, TEXT("%s: a status stops its move (%d)"), *GetNameSafe(Body), static_cast<int32>(Block));
	if (Block == EPTMoveBlock::Confusion)
	{
		// It hurts itself: world damage (ADR-006), so nobody gets the credit and it always lands.
		const FGameplayEffectSpecHandle Spec = PTCombat::MakeWorldDamageSpec(Attacker, Settings->ConfusionSelfPower, PTTags::Type_Normal, false);
		if (Spec.IsValid())
		{
			Attacker.ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
		}
	}
	return true;
}

void PTStatus::HandleHit(UAbilitySystemComponent& Victim, float Damage, const FGameplayTag& DamageType)
{
	for (const FGameplayTag& Status : { PTTags::Status_Sleep.GetTag(), PTTags::Status_Freeze.GetTag() })
	{
		if (Victim.HasMatchingGameplayTag(Status) && EndsOnHit(Status, Damage, DamageType))
		{
			Victim.RemoveActiveEffectsWithGrantedTags(FGameplayTagContainer(Status));
		}
	}
}

float PTStatus::DurationOf(const FGameplayTag& Status, float Seconds)
{
	if (Seconds > 0.f)
	{
		return Seconds;
	}
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	return Status == PTTags::Status_Burn ? Settings->BurnSeconds
		: Status == PTTags::Status_Poison ? Settings->PoisonSeconds
		: Status == PTTags::Status_Sleep ? Settings->SleepSeconds
		: Status == PTTags::Status_Freeze ? Settings->FreezeSeconds
		: Status == PTTags::Status_Confusion ? Settings->ConfusionSeconds : Settings->ParalysisSeconds;
}

TArray<FPTStoredStatus> PTStatus::CaptureStored(const UAbilitySystemComponent& Body)
{
	TArray<FPTStoredStatus> Out;
	if (Body.HasMatchingGameplayTag(PTTags::State_Dead))
	{
		return Out;
	}
	for (const FGameplayTag& Status : GetAll())
	{
		float Left = 0.f;
		for (const float Each : Body.GetActiveEffectsTimeRemaining(FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(FGameplayTagContainer(Status))))
		{
			Left = FMath::Max(Left, Each);
		}
		if (Left > 0.f)
		{
			Out.Add({ Status, Left });
		}
	}
	return Out;
}

void PTStatus::RestoreStored(UAbilitySystemComponent& Body, const TArray<FPTStoredStatus>& Statuses)
{
	for (const FPTStoredStatus& Stored : Statuses)
	{
		if (Stored.Seconds > 0.f)
		{
			Apply(nullptr, nullptr, Body, Stored.Status, Stored.Seconds);
		}
	}
}

EPTStatusResult PTStatus::Apply(UAbilitySystemComponent* Source, AActor* SourceBody, UAbilitySystemComponent& Victim, const FGameplayTag& Status, float Seconds)
{
	if (!GetAll().HasTagExact(Status))
	{
		return EPTStatusResult::UnknownStatus;
	}
	if (Victim.HasMatchingGameplayTag(PTTags::State_Dead) || !Victim.GetOwner() || !Victim.GetOwner()->HasAuthority())
	{
		return EPTStatusResult::NotApplied;
	}
	if (IsImmune(Status, Victim.GetOwnedGameplayTags()))
	{
		return EPTStatusResult::Immune;
	}
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	// The context: who caused it (its body is the causer, as for an attack), or the world.
	UAbilitySystemComponent& Maker = Source ? *Source : Victim;
	FGameplayEffectContextHandle Context;
	if (Source)
	{
		Context = Source->MakeEffectContext();
		Context.AddInstigator(Source->GetOwnerActor(), SourceBody);
	}
	else
	{
		Context = FGameplayEffectContextHandle(UAbilitySystemGlobals::Get().AllocGameplayEffectContext());
	}
	const bool bBurn = Status == PTTags::Status_Burn;
	const bool bPoison = Status == PTTags::Status_Poison;
	const bool bSleep = Status == PTTags::Status_Sleep;
	const bool bFreeze = Status == PTTags::Status_Freeze;
	const bool bConfusion = Status == PTTags::Status_Confusion;
	const TSubclassOf<UGameplayEffect> EffectClass = bBurn ? TSubclassOf<UGameplayEffect>(UPTGE_Status_Burn::StaticClass())
		: bPoison ? TSubclassOf<UGameplayEffect>(UPTGE_Status_Poison::StaticClass())
		: bSleep ? TSubclassOf<UGameplayEffect>(UPTGE_Status_Sleep::StaticClass())
		: bFreeze ? TSubclassOf<UGameplayEffect>(UPTGE_Status_Freeze::StaticClass())
		: bConfusion ? TSubclassOf<UGameplayEffect>(UPTGE_Status_Confusion::StaticClass()) : TSubclassOf<UGameplayEffect>(UPTGE_Status_Paralysis::StaticClass());
	const FGameplayEffectSpecHandle Spec = Maker.MakeOutgoingSpec(EffectClass, 1.f, Context);
	if (!Spec.IsValid())
	{
		return EPTStatusResult::NotApplied;
	}
	if (bBurn || bPoison)
	{
		// A damage spec like any other (ADR-006): no Damage.Attack tag, so every tick lands; typed, so the chart applies.
		Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Duration, DurationOf(Status, Seconds));
		Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Damage_Power, bBurn ? Settings->BurnTickPower : Settings->PoisonTickPower);
		Spec.Data->AddDynamicAssetTag(bBurn ? PTTags::Type_Fire : PTTags::Type_Poison);
	}
	else if (bSleep || bFreeze || bConfusion)
	{
		Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Duration, DurationOf(Status, Seconds));
		Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Status_SpeedMultiplier, bConfusion ? 1.f : Settings->HoldSpeedMultiplier);
	}
	else
	{
		Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Duration, DurationOf(Status, Seconds));
		Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Status_SpeedMultiplier, Settings->ParalysisSpeedMultiplier);
	}
	const FActiveGameplayEffectHandle Handle = Source ? Source->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), &Victim) : Victim.ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	if (!Handle.WasSuccessfullyApplied())
	{
		return EPTStatusResult::NotApplied;
	}
	UE_LOG(LogPTGameplay, Log, TEXT("Status %s on %s (by %s)"), *Status.ToString(), *GetNameSafe(Victim.GetAvatarActor()), SourceBody ? *SourceBody->GetName() : TEXT("the world"));
	return EPTStatusResult::Applied;
}

void PTStatus::Clear(UAbilitySystemComponent& Body)
{
	Body.RemoveActiveEffectsWithGrantedTags(GetAll());
}
