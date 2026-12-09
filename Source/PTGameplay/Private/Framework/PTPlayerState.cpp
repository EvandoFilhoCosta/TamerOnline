// Copyright TamerOnline. All Rights Reserved.

#include "Framework/PTPlayerState.h"
#include "SeasonPass/PTSeasonPass.h"
#include "Dungeons/PTDungeon.h"
#include "Progression/PTProgression.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTWalletComponent.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTCombatLibrary.h"
#include "Abilities/PTGE_Layer_TrainerLevel.h"
#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTAppearanceComponent.h"
#include "Appearance/PTAppearanceRules.h"
#include "Appearance/PTAppearanceSettings.h"
#include "Characters/PTTrainerCharacter.h"
#include "Attributes/PTTrainerBaseData.h"
#include "Attributes/PTDefenseSet.h"
#include "Attributes/PTMovementSet.h"
#include "Attributes/PTVitalSet.h"
#include "Combat/PTCombatResolution.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTDexComponent.h"
#include "Quests/PTQuests.h"
#include "Items/PTQuickItems.h"
#include "Appearance/PTBodyParts.h"
#include "Progression/PTProgressionSettings.h"
#include "PTGameplay.h"
#include "AbilitySystemComponent.h"
#include "Engine/CurveTable.h"
#include "Net/UnrealNetwork.h"

APTPlayerState::APTPlayerState()
{
	PrimaryActorTick.bCanEverTick = false;

	AbilitySystem = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystem"));
	AbilitySystem->SetIsReplicated(true);
	// Mixed: active effects replicate only to the owner; tags, cues and attributes reach everyone (ADR-004).
	AbilitySystem->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	// Subobjects of the ASC's owner: the ASC finds and registers them when it initializes.
	VitalSet = CreateDefaultSubobject<UPTVitalSet>(TEXT("VitalSet"));
	DefenseSet = CreateDefaultSubobject<UPTDefenseSet>(TEXT("DefenseSet"));
	MovementSet = CreateDefaultSubobject<UPTMovementSet>(TEXT("MovementSet"));

	CreatureTeam = CreateDefaultSubobject<UPTCreatureTeamComponent>(TEXT("CreatureTeam"));
	CreatureDepot = CreateDefaultSubobject<UPTCreatureTeamComponent>(TEXT("CreatureDepot"));
	CreatureDepot->SetIsDepot();
	Dex = CreateDefaultSubobject<UPTDexComponent>(TEXT("Dex"));
	Inventory = CreateDefaultSubobject<UPTInventoryComponent>(TEXT("Inventory"));
	Wallet = CreateDefaultSubobject<UPTWalletComponent>(TEXT("Wallet"));
	Quests = CreateDefaultSubobject<UPTQuestComponent>(TEXT("Quests"));
	SeasonPass = CreateDefaultSubobject<UPTSeasonPassComponent>(TEXT("SeasonPass"));

	// The trainer's attributes (health bar, move speed) live here, so this is replicated like a player (docs/gdd/rede.md).
	SetNetUpdateFrequency(30.f);
}

UAbilitySystemComponent* APTPlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystem;
}

void APTPlayerState::RegisterOwnedSpecies()
{
	for (const UPTCreatureTeamComponent* List : { CreatureTeam.Get(), CreatureDepot.Get() })
	{
		for (const FPTCreatureInstance& Record : List ? List->GetRecords() : TArray<FPTCreatureInstance>())
		{
			Dex->MarkCaught(Record.SpeciesId, Record.bShiny); // nothing happens when it is not new
		}
	}
}

void APTPlayerState::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// The index follows what the character owns (M4): a capture, an evolution, a gift, the starter.
	if (HasAuthority() && CreatureTeam && CreatureDepot && Dex)
	{
		CreatureTeam->OnTeamChanged.AddUObject(this, &ThisClass::RegisterOwnedSpecies);
		CreatureDepot->OnTeamChanged.AddUObject(this, &ThisClass::RegisterOwnedSpecies);
	}

	// The PlayerState owns the ASC. There is no pawn yet: the trainer sets itself as the avatar when it is possessed
	// (server) or gets its PlayerState (client), in APTTrainerCharacter.
	AbilitySystem->InitAbilityActorInfo(this, nullptr);

	if (HasAuthority())
	{
		InitTrainerAttributes();
		InitDefaultAppearance();
	}
}

void APTPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APTPlayerState, TrainerLevel);
	DOREPLIFETIME(APTPlayerState, OutSpecies);
	DOREPLIFETIME_CONDITION(APTPlayerState, TrainerXp, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(APTPlayerState, QuickItems, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(APTPlayerState, StaffRole, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(APTPlayerState, bBodyChosen, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(APTPlayerState, ActiveInstanceId, COND_OwnerOnly);
}

void APTPlayerState::InitTrainerAttributes()
{
	const UPTProgressionSettings* Settings = GetDefault<UPTProgressionSettings>();

	// Small data asset, loaded once per process (preloaded in APTGameMode::InitGame).
	if (const UPTTrainerBaseData* BaseData = Settings->GetTrainerBaseStats())
	{
		BaseData->Base.ApplyTo(*AbilitySystem);
	}
	else
	{
		UE_LOG(LogPTGameplay, Error, TEXT("%s: TrainerBaseStats is not set or failed to load ([/Script/PTGameplay.PTProgressionSettings], run Tools/unreal/m1_gas_assets.py); using code defaults"), *GetName());
		FPTTrainerBaseAttributes().ApplyTo(*AbilitySystem);
	}

	TrainerLevel = Settings->ClampTrainerLevel(TrainerLevel);
	ApplyTrainerLevelLayer();

	// Permanent effects live here, so they survive the body's death (none for a trainer today: it has no MP to regen).
	PTCombat::ApplyPassiveEffects(*AbilitySystem);
}

void APTPlayerState::SetTrainerLevel(int32 NewLevel)
{
	if (!ensureMsgf(HasAuthority(), TEXT("SetTrainerLevel is server only")))
	{
		return;
	}
	const int32 OldLevel = TrainerLevel;
	TrainerLevel = GetDefault<UPTProgressionSettings>()->ClampTrainerLevel(NewLevel);
	if (TrainerLevel == OldLevel)
	{
		return;
	}
	ApplyTrainerLevelLayer();
	OnTrainerLevelChanged.Broadcast(OldLevel, TrainerLevel);
}

int64 APTPlayerState::GetXpToNextLevel() const
{
	const UPTProgressionSettings* Settings = GetDefault<UPTProgressionSettings>();
	return PTProgression::XpToNext(Settings->GetTrainerXpCurve(), TrainerLevel, Settings->MaxTrainerLevel);
}

int32 APTPlayerState::AddTrainerXp(int64 Amount, const TCHAR* Reason)
{
	if (!ensureMsgf(HasAuthority(), TEXT("AddTrainerXp is server only")) || Amount <= 0)
	{
		return 0;
	}
	const UPTProgressionSettings* Settings = GetDefault<UPTProgressionSettings>();
	const UCurveTable* Curve = Settings->GetTrainerXpCurve();
	const int32 MaxLevel = Settings->MaxTrainerLevel;
	const FPTXpResult Result = PTProgression::AddXp(TrainerLevel, TrainerXp, Amount, MaxLevel,
		[Curve, MaxLevel](int32 Level) { return PTProgression::XpToNext(Curve, Level, MaxLevel); });
	TrainerXp = Result.Xp;
	UE_LOG(LogPTGameplay, Log, TEXT("%s: +%lld experience (%s) -> level %d, %lld into it"), *GetPlayerName(), Amount, Reason, Result.Level, Result.Xp);
	if (Result.LevelsGained > 0)
	{
		SetTrainerLevel(Result.Level);
		Quests->Notify(EPTQuestGoal::Event, TEXT("Level"), Result.LevelsGained);
	}
	OnTrainerXpChanged.Broadcast();
	return Result.LevelsGained;
}

void APTPlayerState::SetTrainerXp(int64 Xp)
{
	if (ensureMsgf(HasAuthority(), TEXT("SetTrainerXp is server only")))
	{
		TrainerXp = FMath::Max<int64>(Xp, 0);
		OnTrainerXpChanged.Broadcast();
	}
}

void APTPlayerState::OnRep_TrainerXp()
{
	OnTrainerXpChanged.Broadcast();
}

int32 APTPlayerState::GetQuickItem(int32 Slot) const
{
	return QuickItems.IsValidIndex(Slot - 1) ? QuickItems[Slot - 1] : 0;
}

void APTPlayerState::SetQuickItem(int32 Slot, int32 ItemId)
{
	if (!HasAuthority() || !PTQuickItems::IsValidSlot(Slot) || GetQuickItem(Slot) == ItemId)
	{
		return;
	}
	QuickItems.SetNumZeroed(PTQuickItems::NumSlots);
	QuickItems[Slot - 1] = ItemId;
	OnQuickItemsChanged.Broadcast(); // the server gets no OnRep
}

void APTPlayerState::OnRep_QuickItems()
{
	OnQuickItemsChanged.Broadcast();
}

void APTPlayerState::ApplyTrainerLevelLayer()
{
	const UCurveTable* Curve = GetDefault<UPTProgressionSettings>()->GetTrainerLevelCurve();
	if (!Curve)
	{
		UE_LOG(LogPTGameplay, Warning, TEXT("%s: TrainerLevelCurve is not set; the trainer level layer is x1"), *GetName());
	}

	// One active layer effect at a time: replace it with the one for the new level.
	if (TrainerLevelLayer.IsValid())
	{
		AbilitySystem->RemoveActiveGameplayEffect(TrainerLevelLayer);
	}
	const FGameplayEffectSpecHandle Spec = UPTGE_Layer_TrainerLevel::MakeSpec(*AbilitySystem, Curve, TrainerLevel);
	if (Spec.IsValid())
	{
		TrainerLevelLayer = AbilitySystem->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	}
}

void APTPlayerState::SetStaffRole(EPTStaffRole NewRole)
{
	if (ensureMsgf(HasAuthority(), TEXT("SetStaffRole is server only")))
	{
		StaffRole = NewRole;
	}
}

void APTPlayerState::OnRep_TrainerLevel(int32 OldLevel)
{
	OnTrainerLevelChanged.Broadcast(OldLevel, TrainerLevel);
}

void APTPlayerState::InitDefaultAppearance()
{
	const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog();
	if (!Catalog)
	{
		UE_LOG(LogPTGameplay, Error, TEXT("%s: no appearance catalog ([/Script/PTGameplay.PTAppearanceSettings], run Tools/unreal/m1_appearance_assets.py); the trainer keeps its Blueprint look"), *GetName());
		return;
	}
	Appearance = Catalog->MakeStarterAppearance(Catalog->DefaultBodyId);
	PushAppearanceToBody();
}

EPTAppearanceResult APTPlayerState::TryApplyAppearance(const FPTAppearance& Requested, EPTAppearanceChangeSource Source, FString& OutReason)
{
	if (!ensureMsgf(HasAuthority(), TEXT("TryApplyAppearance is server only")))
	{
		return EPTAppearanceResult::Unavailable;
	}
	const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog();
	if (!Catalog)
	{
		OutReason = TEXT("no appearance catalog");
		return EPTAppearanceResult::Unavailable;
	}
	// The parts of the body (the part catalog): unknown ids and colours outside the palettes never get in, whoever asks.
	if (!PTBodyParts::Validate(Requested, GetDefault<UPTAppearanceSettings>()->GetBodyParts(), OutReason))
	{
		return EPTAppearanceResult::Invalid;
	}
	const EPTAppearanceResult Result = PTAppearance::CheckRequest(Requested, *Catalog, Source, this, OutReason);
	if (Result == EPTAppearanceResult::Applied)
	{
		Appearance = Requested;
		PushAppearanceToBody();
		UE_LOG(LogPTGameplay, Verbose, TEXT("%s appearance -> %s"), *GetPlayerName(), *Appearance.ToString());
	}
	return Result;
}

EPTAppearanceResult APTPlayerState::SelectBody(uint8 BodyId, FString& OutReason)
{
	if (!ensureMsgf(HasAuthority(), TEXT("SelectBody is server only")))
	{
		return EPTAppearanceResult::Unavailable;
	}
	const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog();
	if (!Catalog)
	{
		OutReason = TEXT("no appearance catalog");
		return EPTAppearanceResult::Unavailable;
	}
	if (!Catalog->FindBody(BodyId))
	{
		OutReason = FString::Printf(TEXT("body %d does not exist"), BodyId);
		return EPTAppearanceResult::Invalid;
	}
	const EPTAppearanceResult Result = TryApplyAppearance(Catalog->MakeStarterAppearance(BodyId), EPTAppearanceChangeSource::Player, OutReason);
	if (Result == EPTAppearanceResult::Applied && !bBodyChosen)
	{
		bBodyChosen = true;
		OnBodyChosenChanged.Broadcast(); // the server gets no OnRep (a listen server's own pick screen)
	}
	return Result;
}

void APTPlayerState::PushAppearanceToBody() const
{
	if (const APTTrainerCharacter* Trainer = GetPawn<APTTrainerCharacter>())
	{
		if (UPTAppearanceComponent* Component = Trainer->GetAppearance())
		{
			Component->ServerSetAppearance(Appearance);
		}
	}
}

void APTPlayerState::OnRep_BodyChosen()
{
	OnBodyChosenChanged.Broadcast();
}

bool APTPlayerState::HasActiveCreature() const
{
	const APTCreatureCharacter* Partner = ActivePartner.Get();
	return Partner && !UPTCombatLibrary::IsDead(Partner);
}

APTCreatureCharacter* APTPlayerState::GetActivePartner() const
{
	return ActivePartner.Get();
}

void APTPlayerState::SetActivePartner(APTCreatureCharacter* Partner)
{
	ActivePartner = Partner;
	OutSpecies = Partner ? Partner->GetSpeciesId() : 0;
	const FPTCreatureInstance* Record = Partner ? Partner->GetRecord() : nullptr;
	ActiveInstanceId = Record ? Record->InstanceId : FGuid();
	OnRep_ActiveInstanceId(); // the listen server's own bar
}

void APTPlayerState::OnRep_ActiveInstanceId()
{
	if (CreatureTeam)
	{
		CreatureTeam->NotifyTeamChanged(); // the party bar redraws (which one is out)
	}
}

int32 APTPlayerState::GetEnergy() const
{
	const UPTDungeonSettings* Settings = GetDefault<UPTDungeonSettings>();
	return PTEnergy::Current(EnergyStored, EnergyAtMinute, PTEnergy::NowMinute(), Settings->MaxEnergy, Settings->EnergyMinutesPerPoint);
}

bool APTPlayerState::SpendEnergy(int32 Cost)
{
	const UPTDungeonSettings* Settings = GetDefault<UPTDungeonSettings>();
	return PTEnergy::Spend(EnergyStored, EnergyAtMinute, Cost, PTEnergy::NowMinute(), Settings->MaxEnergy, Settings->EnergyMinutesPerPoint);
}

void APTPlayerState::MarkBodyChosen()
{
	if (!bBodyChosen)
	{
		bBodyChosen = true;
		OnBodyChosenChanged.Broadcast();
	}
}
