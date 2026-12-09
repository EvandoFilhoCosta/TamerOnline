// Copyright TamerOnline. All Rights Reserved.

#include "World/PTAncient.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Combat/PTKillCredit.h"
#include "Characters/PTCreatureCharacter.h"
#include "Events/PTGameplayEventSubsystem.h"
#include "Framework/PTPlayerController.h"
#include "Attributes/PTVitalSet.h"
#include "Attributes/PTOffenseSet.h"
#include "AbilitySystemComponent.h"
#include "PTGameplay.h"
#include "Engine/World.h"
#include "EngineUtils.h"

const FPTAncientBoss* UPTAncientSettings::FindBySpecies(int32 SpeciesId) const
{
	return Bosses.FindByPredicate([SpeciesId](const FPTAncientBoss& Boss) { return Boss.SpeciesId == SpeciesId; });
}

const FPTAncientBoss* UPTAncientSettings::FindByStep(int32 Step) const
{
	return Bosses.FindByPredicate([Step](const FPTAncientBoss& Boss) { return Boss.Step == Step; });
}

int32 PTAncient::NextStep(const TArray<FPTAncientBoss>& Bosses, int32 Killed)
{
	int32 Next = 0;
	for (const FPTAncientBoss& Boss : Bosses)
	{
		if (Boss.Step > Killed && (Next == 0 || Boss.Step < Next))
		{
			Next = Boss.Step;
		}
	}
	return Next;
}

int32 PTAncient::PhaseOf(float HealthFraction, const TArray<float>& Fractions)
{
	int32 Phase = 0;
	for (const float Fraction : Fractions)
	{
		Phase += HealthFraction <= Fraction ? 1 : 0;
	}
	return Phase;
}

float PTAncient::PhaseMultiplier(int32 Phase, float PerPhase)
{
	return FMath::Pow(FMath::Max(PerPhase, 1.f), static_cast<float>(FMath::Max(Phase, 0)));
}

bool UPTAncientSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPTAncientSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() == NM_Client)
	{
		return;
	}
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		DefeatedHandle = Events->OnDefeated().AddUObject(this, &ThisClass::HandleDefeated);
		DamagedHandle = Events->OnDamaged().AddUObject(this, &ThisClass::HandleDamaged);
	}
}

void UPTAncientSubsystem::Deinitialize()
{
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		Events->OnDefeated().Remove(DefeatedHandle);
		Events->OnDamaged().Remove(DamagedHandle);
	}
	Super::Deinitialize();
}

void UPTAncientSubsystem::HandleDamaged(const FPTDamagedEvent& Event)
{
	APTCreatureCharacter* Boss = Cast<APTCreatureCharacter>(Event.Victim.Get());
	UAbilitySystemComponent* ASC = Boss && Boss->GetVariant() == EPTCreatureVariant::Ancient ? Boss->GetAbilitySystemComponent() : nullptr;
	const float MaxHealth = ASC ? ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()) : 0.f;
	if (!ASC || MaxHealth <= 0.f || Event.bMiss)
	{
		return;
	}
	if (const UPTKillCreditSubsystem* Credit = GetWorld()->GetSubsystem<UPTKillCreditSubsystem>())
	{
		if (const FPTContributionLedger* Ledger = Credit->FindLedger(Boss))
		{
			Helpers.Add(Boss, *Ledger);
		}
	}
	const UPTAncientSettings* Settings = GetDefault<UPTAncientSettings>();
	const int32 Phase = PTAncient::PhaseOf(ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) / MaxHealth, Settings->PhaseHealthFractions);
	int32& Known = Phases.FindOrAdd(Boss);
	if (Phase <= Known)
	{
		return;
	}
	Known = Phase;
	const float Multiplier = PTAncient::PhaseMultiplier(Phase, Settings->PhaseOffenseMultiplier);
	UPTGE_MoveBuff::Apply(*ASC, UPTOffenseSet::GetAttackAttribute(), Multiplier, Settings->PhaseSeconds, UPTGE_AncientRage::StaticClass());
	UPTGE_MoveBuff::Apply(*ASC, UPTOffenseSet::GetSpAttackAttribute(), Multiplier, Settings->PhaseSeconds, UPTGE_AncientRageSpecial::StaticClass());
	UE_LOG(LogPTGameplay, Log, TEXT("Ancient: %s reached phase %d (offense x%.2f)"), *Boss->GetName(), Phase + 1, Multiplier);
}

bool PTAncient::IsHelper(float Damage, float Total, float MinShare)
{
	return Damage > 0.f && Total > 0.f && Damage / Total >= MinShare;
}

FName PTAncient::TitleFlag(int32 Step)
{
	return FName(*FString::Printf(TEXT("title.ancient.%d"), Step));
}

void UPTAncientSubsystem::RewardHelpers(const AActor& Boss, int32 Step)
{
	// The copy kept at every hit, else the kill credit's own (the loot may have forgotten it already).
	const UPTKillCreditSubsystem* Credit = GetWorld() ? GetWorld()->GetSubsystem<UPTKillCreditSubsystem>() : nullptr;
	const FPTContributionLedger* Kept = Helpers.Find(const_cast<AActor*>(&Boss));
	const FPTContributionLedger* Ledger = Kept ? Kept : Credit ? Credit->FindLedger(&Boss) : nullptr;
	if (!Ledger || Step == 0)
	{
		return;
	}
	const UPTAncientSettings* Settings = GetDefault<UPTAncientSettings>();
	const float Total = Ledger->GetTotal();
	for (const FPTContributionLedger::FEntry& Entry : Ledger->Entries)
	{
		APTPlayerState* PS = Cast<APTPlayerState>(const_cast<UObject*>(Entry.Side.Get()));
		if (!PS || !PTAncient::IsHelper(Ledger->GetDamage(PS), Total, Settings->MinShare))
		{
			continue;
		}
		PS->SetCharacterFlag(PTAncient::TitleFlag(Step));
		if (Settings->HelperXp > 0)
		{
			PS->AddTrainerXp(Settings->HelperXp, TEXT("Ancient helper"));
		}
		if (UPTInventoryComponent* Inventory = PS->GetInventory())
		{
			for (const FPTAncientRewardItem& Item : Settings->HelperItems)
			{
				Inventory->GrantItem(Item.ItemId, Item.Count, TEXT("Ancient helper"));
			}
		}
		if (APTPlayerController* Controller = Cast<APTPlayerController>(PS->GetOwningController()))
		{
			Controller->ClientAncientReward(static_cast<uint8>(Step), Settings->HelperXp);
		}
		UE_LOG(LogPTGameplay, Log, TEXT("Ancient: %s helped bring down step %d (%.0f of %.0f damage): title, %lld experience, %d item lines"),
			*PS->GetPlayerName(), Step, Ledger->GetDamage(PS), Total, Settings->HelperXp, Settings->HelperItems.Num());
	}
}

void UPTAncientSubsystem::HandleDefeated(const FPTDefeatedEvent& Event)
{
	Phases.Remove(Event.Victim);
	const APTCreatureCharacter* Boss = Cast<APTCreatureCharacter>(Event.Victim.Get());
	if (!Boss || Boss->GetVariant() != EPTCreatureVariant::Ancient)
	{
		return;
	}
	const FPTAncientBoss* Line = GetDefault<UPTAncientSettings>()->FindBySpecies(Boss->GetSpeciesId());
	const int32 Step = Line ? Line->Step : 0;
	if (Step != 0)
	{
		KilledSteps.AddUnique(Step);
		RewardHelpers(*Boss, Step); // only those who helped (the owner, 20/10)
	}
	Helpers.Remove(Event.Victim);
	UE_LOG(LogPTGameplay, Log, TEXT("Ancient: step %d (species %d) fell; island %s opens; next step %d"), Step, Boss->GetSpeciesId(),
		Line ? *Line->IslandKey.ToString() : TEXT("-"), PTAncient::NextStep(GetDefault<UPTAncientSettings>()->Bosses, Step));
	// Everyone hears it: the next update has arrived.
	for (TActorIterator<APTPlayerController> It(GetWorld()); It; ++It)
	{
		It->ClientAncientFallen(static_cast<uint8>(Step), Boss->GetSpeciesId());
	}
	OnAncientFallen.Broadcast(Step, Boss->GetSpeciesId());
}
