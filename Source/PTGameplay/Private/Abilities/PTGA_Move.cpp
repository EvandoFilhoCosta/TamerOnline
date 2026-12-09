// Copyright TamerOnline. All Rights Reserved.

#include "Abilities/PTGA_Move.h"
#include "Characters/PTCharacterBase.h"
#include "Attributes/PTVitalSet.h"
#include "Combat/PTStatus.h"
#include "Abilities/PTCombatEffects.h"
#include "Attributes/PTManaSet.h"
#include "Combat/PTCombatLibrary.h"
#include "Combat/PTCombatResolution.h"
#include "Combat/PTCombatSettings.h"
#include "Combat/PTHostility.h"
#include "Creatures/PTMoveData.h"
#include "Events/PTGameplayEventSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Creatures/PTMoveUpgrades.h"
#include "Characters/PTCreatureCharacter.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "AbilitySystemInterface.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"

// --- Pure rules ----------------------------------------------------------------------------------------------------

EPTMoveCheck PTMoves::CheckUse(bool bHasPartner, bool bPartnerFainted, bool bHasMove, bool bHasTarget,
	bool bTargetFainted, bool bCanHurtTarget, float Mana, float ManaCost, bool bCoolingDown)
{
	if (!bHasPartner)
	{
		return EPTMoveCheck::NoPartner;
	}
	if (bPartnerFainted)
	{
		return EPTMoveCheck::PartnerFainted;
	}
	if (!bHasMove)
	{
		return EPTMoveCheck::NoMoveInSlot;
	}
	if (!bHasTarget)
	{
		return EPTMoveCheck::NoTarget;
	}
	if (bTargetFainted)
	{
		return EPTMoveCheck::TargetFainted;
	}
	if (!bCanHurtTarget)
	{
		return EPTMoveCheck::CannotHurtTarget;
	}
	if (Mana < ManaCost)
	{
		return EPTMoveCheck::NotEnoughMana;
	}
	return bCoolingDown ? EPTMoveCheck::CoolingDown : EPTMoveCheck::Ok;
}

const TCHAR* PTMoves::LexToString(EPTMoveCheck Check)
{
	switch (Check)
	{
	case EPTMoveCheck::Ok: return TEXT("ok");
	case EPTMoveCheck::NoPartner: return TEXT("no partner out");
	case EPTMoveCheck::PartnerFainted: return TEXT("the partner is fainted");
	case EPTMoveCheck::NoMoveInSlot: return TEXT("no move in that slot");
	case EPTMoveCheck::NoTarget: return TEXT("no selected target");
	case EPTMoveCheck::TargetFainted: return TEXT("the target is fainted");
	case EPTMoveCheck::CannotHurtTarget: return TEXT("the partner can't hurt that target (hostility)");
	case EPTMoveCheck::NotEnoughMana: return TEXT("not enough MP");
	case EPTMoveCheck::CoolingDown: return TEXT("the move is cooling down");
	}
	return TEXT("?");
}

TSubclassOf<UGameplayAbility> PTMoves::GetAbilityClass(const UPTMoveData& Move)
{
	if (UClass* Template = Move.AbilityTemplate.Get())
	{
		return Template;
	}
	switch (Move.Shape)
	{
	case EPTMoveShape::Cone: return UPTGA_MoveCone::StaticClass();
	case EPTMoveShape::Line: return UPTGA_MoveBeam::StaticClass();
	case EPTMoveShape::Area: return UPTGA_MoveArea::StaticClass();
	case EPTMoveShape::Self: return UPTGA_MoveSelf::StaticClass();
	default: break;
	}
	return Move.Range <= GetDefault<UPTCombatSettings>()->MeleeRangeMax ? UPTGA_MoveMelee::StaticClass() : UPTGA_MoveProjectile::StaticClass();
}

// --- Ability -------------------------------------------------------------------------------------------------------

UPTGA_Move::UPTGA_Move()
{
	// M2 decision 4 (ADR-016): the server alone runs moves; clients see the results (attributes, tags, cues).
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

const UPTMoveData* UPTGA_Move::GetMoveOf(const FGameplayAbilitySpec& Spec)
{
	return Cast<UPTMoveData>(Spec.SourceObject.Get());
}

const UPTMoveData* UPTGA_Move::FindMove(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, int32& OutSlot) const
{
	const UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	const FGameplayAbilitySpec* Spec = ASC ? ASC->FindAbilitySpecFromHandle(Handle) : nullptr;
	OutSlot = Spec ? Spec->InputID : INDEX_NONE;
	return Spec ? GetMoveOf(*Spec) : nullptr;
}

FPTMoveStats UPTGA_Move::GetStats(const UPTMoveData& Move, const FGameplayAbilityActorInfo* ActorInfo) const
{
	const APTCreatureCharacter* Creature = ActorInfo ? Cast<APTCreatureCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	return Creature ? Creature->GetMoveStats(Move) : PTMoveUpgrades::Compute(Move, nullptr, *GetDefault<UPTMoveUpgradeSettings>());
}

const UPTMoveData* UPTGA_Move::GetMove() const
{
	const FGameplayAbilitySpec* Spec = GetCurrentAbilitySpec();
	return Spec ? GetMoveOf(*Spec) : nullptr;
}

bool UPTGA_Move::CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
{
	int32 Slot = INDEX_NONE;
	const UPTMoveData* Move = FindMove(Handle, ActorInfo, Slot);
	const UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	return Move && ASC && ASC->GetNumericAttribute(UPTManaSet::GetManaAttribute()) >= GetStats(*Move, ActorInfo).ManaCost;
}

void UPTGA_Move::ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	int32 Slot = INDEX_NONE;
	const UPTMoveData* Move = FindMove(Handle, ActorInfo, Slot);
	UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	const float ManaCost = Move ? GetStats(*Move, ActorInfo).ManaCost : 0.f;
	if (!Move || !ASC || ManaCost <= 0.f)
	{
		return;
	}
	const FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(UPTGE_MoveCost::StaticClass(), 1.f, ASC->MakeEffectContext());
	if (Spec.IsValid())
	{
		Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Move_ManaCost, -ManaCost);
		ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	}
}

bool UPTGA_Move::CheckCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
{
	int32 Slot = INDEX_NONE;
	FindMove(Handle, ActorInfo, Slot);
	const UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	const FGameplayTag Tag = PTTags::GetMoveSlotCooldownTag(Slot);
	return ASC && !ASC->HasMatchingGameplayTag(PTTags::Cooldown_Move_Global) && (!Tag.IsValid() || !ASC->HasMatchingGameplayTag(Tag));
}

void UPTGA_Move::ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	int32 Slot = INDEX_NONE;
	const UPTMoveData* Move = FindMove(Handle, ActorInfo, Slot);
	UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	const FGameplayTag Tag = PTTags::GetMoveSlotCooldownTag(Slot);
	if (!Move || !ASC)
	{
		return;
	}
	// One effect class: the slot's tag for the move's own cooldown, the global tag for the gap between any two moves.
	auto Apply = [ASC](const FGameplayTag& GrantedTag, float Seconds)
	{
		FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(UPTGE_MoveCooldown::StaticClass(), 1.f, ASC->MakeEffectContext());
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Duration, Seconds);
			Spec.Data->DynamicGrantedTags.AddTag(GrantedTag);
			ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
		}
	};
	const float Cooldown = GetStats(*Move, ActorInfo).Cooldown;
	if (Tag.IsValid() && Cooldown > 0.f)
	{
		Apply(Tag, Cooldown);
	}
	const float GlobalCooldown = GetDefault<UPTCombatSettings>()->MoveGlobalCooldown;
	if (GlobalCooldown > 0.f)
	{
		Apply(PTTags::Cooldown_Move_Global, GlobalCooldown);
	}
}

float PTMoves::ChargeFraction(float Held, float ChargeSeconds)
{
	return ChargeSeconds > 0.f ? FMath::Clamp(Held / ChargeSeconds, 0.f, 1.f) : 0.f;
}

float PTMoves::ChargedPower(float Power, float Charge, float ChargePowerBonus)
{
	return Power * (1.f + FMath::Max(ChargePowerBonus, 0.f) * FMath::Clamp(Charge, 0.f, 1.f));
}

void UPTGA_Move::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AActor* Target = TriggerEventData ? const_cast<AActor*>(TriggerEventData->Target.Get()) : nullptr;
	Charge = TriggerEventData ? FMath::Clamp(TriggerEventData->EventMagnitude, 0.f, 1.f) : 0.f;
	const UPTMoveData* Move = GetMove();
	// A Self move and an Area around the creature have no target (PTMoveShapes::NeedsTarget).
	if (!Move || (!Target && PTMoveShapes::NeedsTarget(*Move)) || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	// Every client that sees the creature plays the move's clip (no multicast RPC, ADR-006).
	if (UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get())
	{
		AActor* Body = GetAvatarActorFromActorInfo();
		FVector CueTarget = Target ? Target->GetActorLocation() : Body->GetActorLocation();
		if (Move->Shape == EPTMoveShape::Cone || Move->Shape == EPTMoveShape::Line || Move->Shape == EPTMoveShape::Area)
		{
			const FVector* RequestedTarget = Target ? &CueTarget : nullptr;
			const FPTMoveArea CueArea = PTMoveShapes::Make(*Move, Body->GetActorLocation(), Body->GetActorForwardVector(), RequestedTarget);
			CueTarget = Move->Shape == EPTMoveShape::Area ? CueArea.Origin : CueArea.Origin + CueArea.Forward * CueArea.Range;
		}
		FGameplayCueParameters Cue;
		Cue.RawMagnitude = static_cast<float>(Move->AnimSlot);
		Cue.SourceObject = Move;
		Cue.Instigator = Body;
		Cue.Location = CueTarget;
		ASC->ExecuteGameplayCue(PTTags::GameplayCue_Move_Use, Cue);
		// A move marked cast_standing stops its creature while the clip plays; the others are used walking (the legs
		// keep the walk) unless MoveCastHoldSeconds says every move stops.
		if (APTCharacterBase* Caster = Cast<APTCharacterBase>(Body))
		{
			const UPTCombatSettings* Combat = GetDefault<UPTCombatSettings>();
			Caster->HoldStill(Move->bCastStanding ? FMath::Max(Combat->StandingCastHoldSeconds, Combat->MoveCastHoldSeconds) : Combat->MoveCastHoldSeconds);
		}
	}
	UE_LOG(LogPTGameplay, Verbose, TEXT("%s uses move %d on %s"), *GetNameSafe(GetAvatarActorFromActorInfo()), Move->MoveId, *GetNameSafe(Target));
	Launch(Target);
}

EPTMoveHit UPTGA_Move::LandHit(AActor* Target)
{
	AActor* Body = GetAvatarActorFromActorInfo();
	UAbilitySystemComponent* Attacker = GetAbilitySystemComponentFromActorInfo();
	const UPTMoveData* Move = GetMove();
	UAbilitySystemComponent* Victim = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Target);
	if (!Body || !Attacker || !Move || !Victim || UPTCombatLibrary::IsDead(Target) || UPTCombatLibrary::IsDead(Body))
	{
		return EPTMoveHit::Nothing; // the target fainted or left on the way: the move hits nothing
	}
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	// M4: a status may stop the move (asleep, frozen, confused, paralyzed).
	if (PTStatus::CheckMove(*Attacker, Body))
	{
		return EPTMoveHit::Nothing;
	}
	// A miss is told by the Damaged event (ADR-006: systems listen, nobody is called): heard only while this hit resolves.
	bool bMissed = false;
	UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(Body);
	FDelegateHandle MissHandle;
	if (Events)
	{
		MissHandle = Events->OnDamaged().AddLambda([&bMissed, Body, Target](const FPTDamagedEvent& Event)
		{
			bMissed |= Event.bMiss && Event.Attacker.Get() == Body && Event.Victim.Get() == Target;
		});
	}
	// ADR-006: damage only through UPTGE_Damage specs; the execution asks CanDamage and resolves the attack.
	const float HealthBefore = Victim->GetNumericAttribute(UPTVitalSet::GetHealthAttribute());
	const FPTMoveStats Stats = GetStats(*Move, GetCurrentActorInfo());
	// A charged move (held, ADR "the beam's charge"): more power in proportion to the time held.
	const float Power = PTMoves::ChargedPower(Stats.Power, Charge, Move->ChargePowerBonus);
	const FGameplayEffectSpecHandle Spec = PTCombat::MakeAttackSpec(*Attacker, Body, Power, Move->Type, Move->Category == EPTMoveCategory::Special, Move);
	if (Spec.IsValid())
	{
		Attacker->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), Victim);
	}
	if (Events)
	{
		Events->OnDamaged().Remove(MissHandle);
	}
	// M4: a hit that landed may leave the move's status (moves.csv: status, status_chance).
	const bool bLanded = Victim->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) < HealthBefore;
	if (bLanded && Move->OnHitStatus.IsValid() && FMath::FRand() < Stats.StatusChance)
	{
		PTStatus::Apply(Attacker, Body, *Victim, Move->OnHitStatus);
	}
	if (bLanded && Move->TargetDebuffSeconds > 0.f && Move->TargetDebuffAttribute.IsValid() && !UPTCombatLibrary::IsDead(Target))
	{
		// The move weakens what it hit (Growl, Leer): one such effect per victim at a time.
		UPTGE_MoveBuff::Apply(*Victim, Move->TargetDebuffAttribute, Move->TargetDebuffMultiplier, Move->TargetDebuffSeconds, UPTGE_MoveDebuff::StaticClass());
	}
	return bLanded ? EPTMoveHit::Landed : bMissed ? EPTMoveHit::Missed : EPTMoveHit::Nothing;
}

void UPTGA_Move::RefundCooldownOnMiss()
{
	const UPTMoveData* Move = GetMove();
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	const FGameplayAbilitySpec* Spec = GetCurrentAbilitySpec();
	const FGameplayTag Tag = Spec ? PTTags::GetMoveSlotCooldownTag(Spec->InputID) : FGameplayTag();
	const UWorld* World = GetWorld();
	if (!Move || !ASC || !World || !Tag.IsValid() || Move->MissCooldownRefund <= 0.f)
	{
		return;
	}
	// The slot's cooldown effect started earlier than it did: it ends sooner, and the bar on the owner follows.
	const FGameplayEffectQuery Query = FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(FGameplayTagContainer(Tag));
	for (const FActiveGameplayEffectHandle& Handle : ASC->GetActiveEffects(Query))
	{
		const FActiveGameplayEffect* Active = ASC->GetActiveGameplayEffect(Handle);
		const float Remaining = Active ? Active->GetTimeRemaining(World->GetTimeSeconds()) : 0.f;
		const float Refund = PTMoveShapes::MissRefundSeconds(Move->Cooldown, Move->MissCooldownRefund, Remaining);
		if (Refund > 0.f)
		{
			ASC->ModifyActiveEffectStartTime(Handle, -Refund);
			UE_LOG(LogPTGameplay, Verbose, TEXT("%s missed with move %d: %.2f s of its cooldown given back"), *GetNameSafe(GetAvatarActorFromActorInfo()), Move->MoveId, Refund);
		}
	}
}

void UPTGA_Move::Finish(bool bCancelled)
{
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, bCancelled);
}

void UPTGA_Move::HitAfter(AActor* Target, float Seconds)
{
	PendingTarget = Target;
	UAbilityTask_WaitDelay* Wait = UAbilityTask_WaitDelay::WaitDelay(this, FMath::Max(Seconds, 0.01f));
	Wait->OnFinish.AddDynamic(this, &ThisClass::OnImpact);
	Wait->ReadyForActivation();
}

void UPTGA_Move::OnImpact()
{
	if (LandHit(PendingTarget.Get()) == EPTMoveHit::Missed)
	{
		RefundCooldownOnMiss();
	}
	PendingTarget.Reset();
	Finish();
}

void UPTGA_MoveMelee::Launch(AActor* Target)
{
	HitAfter(Target, GetDefault<UPTCombatSettings>()->MeleeImpactDelay);
}

void UPTGA_MoveProjectile::Launch(AActor* Target)
{
	AActor* Body = GetAvatarActorFromActorInfo();
	const float Speed = FMath::Max(GetDefault<UPTCombatSettings>()->ProjectileSpeed, 1.f);
	const float Flight = Body ? FVector::Dist(Body->GetActorLocation(), Target->GetActorLocation()) / Speed : 0.f;
	HitAfter(Target, Flight);
}

// --- Shaped moves (M4, Vol. 2 ch. 7.1) --------------------------------------------------------------------------------

void UPTGA_MoveShaped::Launch(AActor* Target)
{
	const UPTMoveData* Move = GetMove();
	const ACharacter* Body = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	if (!Move || !Body)
	{
		Finish(true);
		return;
	}
	// Frozen now: what is marked is what will be hit, wherever the bodies are by then.
	const FVector TargetLocation = Target ? Target->GetActorLocation() : FVector::ZeroVector;
	PendingArea = PTMoveShapes::Make(*Move, Body->GetActorLocation(), Body->GetActorForwardVector(), Target ? &TargetLocation : nullptr);
	const float Wait = FMath::Max(Move->TelegraphSeconds, GetDefault<UPTCombatSettings>()->MeleeImpactDelay);
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (ASC && Move->TelegraphSeconds > 0.f)
	{
		// The mark on the ground (cosmetic): the shape travels as numbers, no asset and no actor on the network.
		FGameplayCueParameters Cue;
		Cue.Location = FVector(PendingArea.Origin.X, PendingArea.Origin.Y, Body->GetActorLocation().Z - Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		Cue.Normal = PendingArea.Forward;
		Cue.RawMagnitude = Wait;
		Cue.NormalizedMagnitude = PTMoveShapes::PackSizeAndRange(PendingArea.Size, PendingArea.Range);
		Cue.AbilityLevel = static_cast<int32>(PendingArea.Shape); // 5 bits on the network: enough for the shapes
		ASC->ExecuteGameplayCue(PTTags::GameplayCue_Move_Telegraph, Cue);
	}
	UAbilityTask_WaitDelay* Delay = UAbilityTask_WaitDelay::WaitDelay(this, FMath::Max(Wait, 0.01f));
	Delay->OnFinish.AddDynamic(this, &ThisClass::OnAreaImpact);
	Delay->ReadyForActivation();
}

void UPTGA_MoveShaped::OnAreaImpact()
{
	const AActor* Body = GetAvatarActorFromActorInfo();
	const UWorld* World = GetWorld();
	int32 Landed = 0;
	int32 Missed = 0;
	if (Body && World && !UPTCombatLibrary::IsDead(Body))
	{
		for (AActor* Victim : PTMoveShapes::CollectVictims(*World, *Body, PendingArea))
		{
			const EPTMoveHit Hit = LandHit(Victim);
			Landed += Hit == EPTMoveHit::Landed ? 1 : 0;
			Missed += Hit == EPTMoveHit::Missed ? 1 : 0;
		}
	}
	UE_LOG(LogPTGameplay, Verbose, TEXT("%s: shaped move landed on %d, missed %d"), *GetNameSafe(Body), Landed, Missed);
	// "It missed" = somebody was there and nobody was hit; an empty area is a wasted move, not a miss.
	if (Landed == 0 && Missed > 0)
	{
		RefundCooldownOnMiss();
	}
	Finish();
}

void UPTGA_MoveSelf::Launch(AActor* /*Target*/)
{
	UAbilityTask_WaitDelay* Delay = UAbilityTask_WaitDelay::WaitDelay(this, FMath::Max(GetDefault<UPTCombatSettings>()->MeleeImpactDelay, 0.01f));
	Delay->OnFinish.AddDynamic(this, &ThisClass::OnSelfImpact);
	Delay->ReadyForActivation();
}

void UPTGA_MoveSelf::OnSelfImpact()
{
	const AActor* Body = GetAvatarActorFromActorInfo();
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	const UPTMoveData* Move = GetMove();
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	const bool bParalyzed = ASC && PTStatus::CheckMove(*ASC, Body); // any status that stops a move
	const bool bGoes = Body && ASC && Move && !UPTCombatLibrary::IsDead(Body) && !bParalyzed;
	if (bGoes && Move->SelfBuffSeconds > 0.f && Move->SelfBuffAttribute.IsValid())
	{
		// A buff or a shield: the attribute its data names, for a while (UPTGE_MoveBuff, one at a time).
		UPTGE_MoveBuff::Apply(*ASC, Move->SelfBuffAttribute, Move->SelfBuffMultiplier, Move->SelfBuffSeconds);
	}
	if (bGoes && Move->SelfHealFraction > 0.f)
	{
		// The same instant restore effect the potions use (a project GameplayEffect; the attribute set clamps to the maximum).
		const FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(UPTGE_ItemRestore::StaticClass(), 1.f, ASC->MakeEffectContext());
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Item_Health, ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()) * Move->SelfHealFraction);
			Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Item_Mana, 0.f);
			ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
		}
	}
	Finish();
}
