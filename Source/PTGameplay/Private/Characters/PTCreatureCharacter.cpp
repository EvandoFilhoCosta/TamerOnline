// Copyright TamerOnline. All Rights Reserved.

#include "Characters/PTCreatureCharacter.h"
#include "Characters/PTTrainerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureStats.h"
#include "Combat/PTStateVfxComponent.h"
#include "Combat/PTCombatLibrary.h"
#include "Combat/PTStatus.h"
#include "Creatures/PTCreatureSettings.h"
#include "Emote/PTEmoteComponent.h"
#include "Creatures/PTCreatureVariants.h"
#include "Abilities/PTGE_CreatureLayers.h"
#include "Creatures/PTCreatureVisualComponent.h"
#include "Targeting/PTTargetableComponent.h"
#include "Creatures/PTCapture.h"
#include "Combat/PTMoveShapes.h"
#include "Combat/PTTelegraphFx.h"
#include "Combat/PTMoveVfxActor.h"
#include "Creatures/PTMoveUpgrades.h"
#include "Interaction/PTInteractableComponent.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTLootSubsystem.h"
#include "GameFramework/GameStateBase.h"
#include "AIController.h"
#include "Abilities/PTGE_Layer_PartnerTrainerLevel.h"
#include "Creatures/PTPartnerAIController.h"
#include "Creatures/PTWildAIController.h"
#include "Abilities/PTGA_Move.h"
#include "PTGameplayTags.h"
#include "Combat/PTCombatSettings.h"
#include "Creatures/PTMoveData.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Framework/PTPlayerState.h"
#include "Progression/PTProgressionSettings.h"
#include "Social/PTSocial.h"
#include "Framework/PTPlayerController.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Creatures/PTSpeciesData.h"
#include "Attributes/PTDefenseSet.h"
#include "Attributes/PTManaSet.h"
#include "Attributes/PTMovementSet.h"
#include "Attributes/PTOffenseSet.h"
#include "Attributes/PTVitalSet.h"
#include "Combat/PTCombatResolution.h"
#include "PTGameplay.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerState.h"
#include "AbilitySystemComponent.h"
#include "Net/UnrealNetwork.h"

APTCreatureCharacter::APTCreatureCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// Creatures are many and less precise than players: 10 updates a second (docs/gdd/rede.md).
	// Editable in the creature Blueprints (Replication > Net Update Frequency).
	SetNetUpdateFrequency(10.f);

	// Many stand still most of the time: on walkable ground with no move asked, no floor sweep every frame (night item 45,
	// measured with 200 wild creatures in L_World01).
	GetCharacterMovement()->bAlwaysCheckFloor = false;

	CreatureAbilitySystem = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystem"));
	CreatureAbilitySystem->SetIsReplicated(true);
	CreatureAbilitySystem->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);

	VitalSet = CreateDefaultSubobject<UPTVitalSet>(TEXT("VitalSet"));
	ManaSet = CreateDefaultSubobject<UPTManaSet>(TEXT("ManaSet"));
	DefenseSet = CreateDefaultSubobject<UPTDefenseSet>(TEXT("DefenseSet"));
	OffenseSet = CreateDefaultSubobject<UPTOffenseSet>(TEXT("OffenseSet"));
	MovementSet = CreateDefaultSubobject<UPTMovementSet>(TEXT("MovementSet"));

	// A wild brain unless SetPartnerOf says otherwise (M2 S7); it lives on the server only.
	AIControllerClass = APTWildAIController::StaticClass();

	// The cursor picks creatures (LMB select, RMB attack, the hover cursor): its trace runs on ECC_Visibility, which the
	// Pawn profile ignores. Without this only a mesh with a physics asset was hit, and a body without one never was.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	// Vol. 2 ch. 8 checkpoint: creatures far away or off screen animate less (Update Rate Optimization), and their pose
	// only ticks when rendered. The dedicated server draws nothing, so it never evaluates their animation.
	GetMesh()->bEnableUpdateRateOptimizations = true;
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;

	Visual = CreateDefaultSubobject<UPTCreatureVisualComponent>(TEXT("Visual"));
	Targetable = CreateDefaultSubobject<UPTTargetableComponent>(TEXT("Targetable"));
	Emote = CreateDefaultSubobject<UPTEmoteComponent>(TEXT("Emote"));
	StateVfx = CreateDefaultSubobject<UPTStateVfxComponent>(TEXT("StateVfx"));

	// The fainted body's Loot interaction (Vol. 2 ch. 10): always there, usable only while loot waits on the body.
	LootPoint = CreateDefaultSubobject<UPTInteractableComponent>(TEXT("LootPoint"));
	LootPoint->SetupAttachment(GetCapsuleComponent());
	LootPoint->SetInteractionType(PTTags::Interaction_Loot);
}

void APTCreatureCharacter::BeginPlay()
{
	// BeginPlay, not PostInitializeComponents: game worlds only (never the editor level), and before the first replication.
	Super::BeginPlay();

	if (bIsPartner)
	{
		CreatureAbilitySystem->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);
	}
	InitAbilitySystem(CreatureAbilitySystem, this);

	// The look (never on a dedicated server): follows the ASC, and shows the species once it is known (here, or OnRep).
	Visual->BindAbilitySystem(CreatureAbilitySystem);
	Visual->ShowSpecies(SpeciesId);
	StateVfx->Bind(CreatureAbilitySystem);
	Emote->OnClipEmote.AddUObject(Visual.Get(), &UPTCreatureVisualComponent::HandleClipEmote);
	// The name shows a status while it lasts (M4).
	for (const FGameplayTag& Status : PTStatus::GetAll())
	{
		CreatureAbilitySystem->RegisterGameplayTagEvent(Status, EGameplayTagEventType::NewOrRemoved).AddWeakLambda(this, [this](const FGameplayTag, int32) { RefreshNameplate(); });
	}

	// A partner comes out of a ball (block 7): its copy on a client stays hidden while the ball flies. Local only (the
	// server never hides it, and bHidden only replicates when the server changes it).
	const float BallSeconds = GetDefault<UPTCreatureSettings>()->BallThrowSeconds;
	if (bIsPartner && BallSeconds > 0.f && (IsNetMode(NM_Client) || IsNetMode(NM_Standalone)))
	{
		SetActorHiddenInGame(true);
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this]() { SetActorHiddenInGame(false); }), BallSeconds, false);
	}

	if (HasAuthority())
	{
		PTCombat::ApplyPassiveEffects(*CreatureAbilitySystem);
		RequestSpecies();
	}
}

void APTCreatureCharacter::InitFromRecord(const FPTCreatureInstance& InRecord)
{
	if (!ensureMsgf(HasAuthority(), TEXT("InitFromRecord is server only")) || !InRecord.IsValid())
	{
		return;
	}
	Record = InRecord;
	SpeciesId = InRecord.SpeciesId;
	bShiny = InRecord.bShiny; // a caught shiny stays shiny (set before the body first replicates)
	Nickname = InRecord.Nickname;
	Visual->ShowSpecies(SpeciesId); // a listen server draws too (no-op on a dedicated one)
	Species = nullptr;
	if (HasActorBegunPlay())
	{
		RequestSpecies(); // before BeginPlay, BeginPlay asks
	}
}

void APTCreatureCharacter::RequestSpecies()
{
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	if (!Catalog || !Catalog->HasSpecies(SpeciesId))
	{
		UE_LOG(LogPTGameplay, Error, TEXT("%s: species %d is not in the creature catalog (set SpeciesId; run Tools/unreal/m2s2_creature_data.py); it has no attributes"), *GetName(), SpeciesId);
		return;
	}
	// Asynchronous (rule 6): the body exists at once, its numbers arrive when the species is in memory (at once if it is).
	const int32 Requested = SpeciesId;
	SpeciesLoadHandle = Catalog->RequestSpecies({ Requested }, [WeakThis = TWeakObjectPtr<ThisClass>(this), Requested]()
	{
		ThisClass* Self = WeakThis.Get();
		if (Self && Self->SpeciesId == Requested)
		{
			Self->ApplySpecies();
		}
	});
}

void APTCreatureCharacter::ApplySpecies()
{
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	const UPTSpeciesData* Loaded = Catalog ? Catalog->FindLoadedSpecies(SpeciesId) : nullptr;
	if (!Loaded)
	{
		UE_LOG(LogPTGameplay, Error, TEXT("%s: species %d failed to load"), *GetName(), SpeciesId);
		return;
	}
	Species = Loaded;
	PTCreatureStats::ApplySpecies(*CreatureAbilitySystem, *Loaded);
	if (Record.IsSet())
	{
		PTCreatureStats::ApplyRecordLayers(*CreatureAbilitySystem, *Record, RecordLayerHandles);
		GrantRecordMoves();
		// A caught shiny keeps a small edge (the Variant layer, with the shiny's numbers for someone's creature).
		if (VariantLayer.IsValid())
		{
			CreatureAbilitySystem->RemoveActiveGameplayEffect(VariantLayer);
		}
		const FGameplayEffectSpecHandle ShinySpec = UPTGE_Layer_Variant::MakeSpec(*CreatureAbilitySystem, EPTCreatureVariant::Normal, bShiny, /*bIsPartner*/ true);
		VariantLayer = ShinySpec.IsValid() ? CreatureAbilitySystem->ApplyGameplayEffectSpecToSelf(*ShinySpec.Data.Get()) : FActiveGameplayEffectHandle();
		if (bIsPartner)
		{
			// F6 order: species, record layers, then the trainer's level on top; the record's HP after, clamped to the new max.
			const AController* TrainerController = Cast<AController>(GetOwner());
			const APTPlayerState* Trainer = TrainerController ? TrainerController->GetPlayerState<APTPlayerState>() : nullptr;
			ApplyPartnerLevelLayer(Trainer ? Trainer->GetTrainerLevel() : 1);
		}
		PTCreatureStats::ApplyRecordVitals(*CreatureAbilitySystem, *Record, *Loaded);
		if (bIsPartner && !Record->Statuses.IsEmpty())
		{
			// What it carried in the ball comes out with it, each status for the seconds it had left (the owner, 18/10).
			PTStatus::RestoreStored(*CreatureAbilitySystem, Record->Statuses);
		}
	}
	else
	{
		GrantSpeciesMoves(); // a wild creature fights with its species' starting moves (M2 S7)
		if (Variant != EPTCreatureVariant::Normal || bShiny || bPossessed)
		{
			// A possessed body is as strong as a Shadow captain and wears its tag (its look follows the tag).
			const EPTCreatureVariant LayerVariant = bPossessed ? EPTCreatureVariant::CaptainShadow : Variant;
			// The Variant layer (ADR-005, first in F6 order); the vital set keeps HP full as MaxHealth grows.
			if (VariantLayer.IsValid())
			{
				CreatureAbilitySystem->RemoveActiveGameplayEffect(VariantLayer);
			}
			const FGameplayEffectSpecHandle Spec = UPTGE_Layer_Variant::MakeSpec(*CreatureAbilitySystem, LayerVariant, bShiny, /*bIsPartner*/ false);
			VariantLayer = Spec.IsValid() ? CreatureAbilitySystem->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get()) : FActiveGameplayEffectHandle();
			if (const FGameplayTag VariantTag = PTCreatureVariants::GetTag(LayerVariant); VariantTag.IsValid())
			{
				CreatureAbilitySystem->AddLooseGameplayTag(VariantTag, 1, EGameplayTagReplicationState::TagOnly);
			}
		}
		if (PTCreatureVariants::IsTrainerTeam(Variant))
		{
			ApplyLevelLayer(DuelLevel); // as strong as a partner of a trainer of that level
		}
	}
	UE_LOG(LogPTGameplay, Verbose, TEXT("%s: species %d applied%s"), *GetName(), SpeciesId, Record.IsSet() ? TEXT(" with its record") : TEXT(""));
}

void APTCreatureCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// APawn::PossessedBy makes the possessing AI controller the owner. A partner's owner must stay its trainer's controller:
	// Mixed replication (ADR-004), its side for hostility, and the trainer's client finding its own partner (ADR-015).
	if (bIsPartner && PartnerTrainer.IsValid())
	{
		SetOwner(PartnerTrainer.Get());
		// A creature is never the trainer identity: ownership/credit still resolve via its owner.
		SetPlayerState(nullptr);
	}

	// The first possession can come before BeginPlay (auto possess), when the ASC isn't initialized yet: nothing to refresh.
	if (CreatureAbilitySystem && CreatureAbilitySystem->GetAvatarActor_Direct() == this)
	{
		CreatureAbilitySystem->RefreshAbilityActorInfo();
	}
}

void APTCreatureCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();
	if (CreatureAbilitySystem && CreatureAbilitySystem->GetAvatarActor_Direct() == this)
	{
		CreatureAbilitySystem->RefreshAbilityActorInfo();
	}
	if (APTPlayerController* Player = Cast<APTPlayerController>(GetController()))
	{
		if (APTTrainerCharacter* Trainer = Player->GetTrainerBody())
		{
			Trainer->RefreshPassengerCamera();
		}
	}
}

FPTHostilityInfo APTCreatureCharacter::GetHostilityInfo() const
{
	FPTHostilityInfo Info;
	Info.Actor = this;
	Info.Kind = EPTBodyKind::Creature;
	if (bIsPartner)
	{
		// A partner's owner is its trainer's controller (ADR-004); its side is that player.
		const AController* OwnerController = Cast<AController>(GetOwner());
		Info.Faction = EPTFaction::Player;
		Info.Side = OwnerController ? OwnerController->PlayerState.Get() : nullptr;
	}
	else if (PTCreatureVariants::IsTrainerTeam(Variant))
	{
		Info.bDuelOnly = true;
		Info.DuelSide = DuelSide;
		for (const TObjectPtr<APlayerState>& Ally : DuelAllies)
		{
			if (Ally)
			{
				Info.DuelAllies.Add(Ally.Get());
			}
		}
	}
	// Wild packs (a Leader and its group) get a GroupId from the spawner (M4).
	return Info;
}

void APTCreatureCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Clients need the species for the look (the server's attributes reach them through the ASC).
	DOREPLIFETIME(ThisClass, SpeciesId);
	DOREPLIFETIME_CONDITION(ThisClass, bIsPartner, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ThisClass, Variant, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ThisClass, bShiny, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ThisClass, bPossessed, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ThisClass, DuelSide, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ThisClass, DuelAllies, COND_InitialOnly);
	DOREPLIFETIME(ThisClass, BodyOwner);
	DOREPLIFETIME(ThisClass, BodyOpenTime);
	DOREPLIFETIME(ThisClass, bBodyHasLoot);
	DOREPLIFETIME(ThisClass, bBeingCaptured);
	DOREPLIFETIME(ThisClass, Nickname);
}

// --- A fainted wild body (M4) ------------------------------------------------------------------------------------------

bool APTCreatureCharacter::IsBody() const
{
	return !bIsPartner && UPTCombatLibrary::IsDead(this);
}

void APTCreatureCharacter::SetBodyState(APlayerState* InOwner, float InOpenTime, bool bInHasLoot)
{
	BodyOwner = InOwner;
	BodyOpenTime = InOpenTime;
	bBodyHasLoot = bInHasLoot;
}

void APTCreatureCharacter::SetBodyLootTaken()
{
	bBodyHasLoot = false;
}

bool APTCreatureCharacter::IsBodyOpenTo(const APlayerState* Player) const
{
	// The server's clock on every machine, so a client's prompt agrees with what the server will answer.
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	const double Now = GameState ? GameState->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
	const APTPlayerController* PlayerController = Player ? Cast<APTPlayerController>(Player->GetOwningController()) : nullptr;
	const APTPlayerState* PTPlayer = Cast<APTPlayerState>(Player);
	const APTPlayerState* PTOwner = Cast<APTPlayerState>(BodyOwner);
	const UPTSocialSubsystem* Social = World ? World->GetSubsystem<UPTSocialSubsystem>() : nullptr;
	// A party member may loot the defeat only when the party shares loot (the owner, 18/10: each option on or off).
	const bool bSameParty = Social && PTPlayer && PTOwner && Social->SharesWith(*PTPlayer, *PTOwner, PTPartyOption::Loot);
	const APawn* PlayerBody = PlayerController ? PlayerController->GetPawn() : nullptr;
	const bool bNear = PlayerBody && FVector::DistSquared(PlayerBody->GetActorLocation(), GetActorLocation())
		<= FMath::Square(GetDefault<UPTSocialSettings>()->ShareRadius);
	return PTSocial::CanLootBody(Player && BodyOwner == Player, bSameParty, bNear, !BodyOwner || Now >= BodyOpenTime);
}

bool APTCreatureCharacter::IsBodyCaptureOpenTo(const APlayerState* Player) const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	const double Now = GameState ? GameState->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
	// A party that shares captures lets its members throw at a body another member defeated (the owner, 18/10).
	const APTPlayerState* PTPlayer = Cast<APTPlayerState>(Player);
	const APTPlayerState* PTOwner = Cast<APTPlayerState>(BodyOwner);
	const UPTSocialSubsystem* Social = World ? World->GetSubsystem<UPTSocialSubsystem>() : nullptr;
	const bool bPartyCapture = Social && PTPlayer && PTOwner && Social->SharesWith(*PTPlayer, *PTOwner, PTPartyOption::Capture);
	return PTCapture::IsBodyOpenTo(BodyOwner != nullptr, Player && (BodyOwner == Player || bPartyCapture), Now, BodyOpenTime);
}

void APTCreatureCharacter::SetBeingCaptured(bool bInBeingCaptured)
{
	bBeingCaptured = bInBeingCaptured;
	if (!IsNetMode(NM_DedicatedServer))
	{
		OnRep_BeingCaptured();
	}
}

void APTCreatureCharacter::OnRep_BeingCaptured()
{
	// Cosmetic and local: once the ball has landed the body is "inside" it; a ball that breaks gives it back.
	GetWorldTimerManager().ClearTimer(CaptureHideTimer);
	if (!bBeingCaptured)
	{
		Visual->FadeTo(/*bOut*/ false, 0.2f);
		return;
	}
	// When the ball lands the body dissolves into it (DitherFade) over the absorb.
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	GetWorldTimerManager().SetTimer(CaptureHideTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		Visual->FadeTo(/*bOut*/ true, GetDefault<UPTCreatureSettings>()->CaptureAbsorbSeconds);
	}), FMath::Max(Settings->BallThrowSeconds, UE_KINDA_SMALL_NUMBER), false);
}

void APTCreatureCharacter::OnDeathStateChanged(bool bIsDead)
{
	Super::OnDeathStateChanged(bIsDead);
	// On every machine: a fainted body lies there without blocking anybody; the cursor still finds it (Visibility).
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, bIsDead ? ECR_Ignore : ECR_Block);
	// A body is only a body: no name and no bar over it (the user's test of 2026-10-08).
	if (UWidgetComponent* Bar = GetVitalBar())
	{
		Bar->SetVisibility(!bIsDead);
	}
}

EPTInteractionOutcome APTCreatureCharacter::ServerInteract(APlayerController& Player, UPTInteractableComponent& /*Interactable*/)
{
	APTPlayerState* Looter = Player.GetPlayerState<APTPlayerState>();
	UPTLootSubsystem* Loot = UPTLootSubsystem::Get(this);
	if (!IsBody() || bBeingCaptured || !Looter || !Loot || !IsBodyOpenTo(Looter))
	{
		return EPTInteractionOutcome::NotAvailable;
	}
	if (GetDefault<UPTItemSettings>()->bLootWindow)
	{
		return Loot->OfferLoot(*this, *Looter) ? EPTInteractionOutcome::Done : EPTInteractionOutcome::AlreadyUsed;
	}
	return Loot->TakeLoot(*this, *Looter) ? EPTInteractionOutcome::Done : EPTInteractionOutcome::AlreadyUsed;
}

bool APTCreatureCharacter::IsInteractableFor(const APlayerController& Player, const UPTInteractableComponent& /*Interactable*/) const
{
	return bBodyHasLoot && !bBeingCaptured && IsBody() && IsBodyOpenTo(Player.PlayerState);
}

void APTCreatureCharacter::OnRep_SpeciesId()
{
	if (HasActorBegunPlay())
	{
		Visual->ShowSpecies(SpeciesId);
	}
}

void APTCreatureCharacter::SetTrainerTeamCreature(int32 InSpeciesId, APlayerState* Challenger, int32 Level, bool bInPossessed)
{
	if (ensureMsgf(HasAuthority() && !HasActorBegunPlay(), TEXT("SetTrainerTeamCreature is server only, before FinishSpawning")))
	{
		SpeciesId = InSpeciesId;
		Variant = EPTCreatureVariant::TrainerTeam;
		DuelSide = Challenger;
		DuelLevel = FMath::Max(Level, 1);
		bPossessed = bInPossessed;
	}
}

void APTCreatureCharacter::SetDuelAllies(const TArray<APlayerState*>& Allies)
{
	if (ensureMsgf(HasAuthority() && !HasActorBegunPlay(), TEXT("SetDuelAllies is server only, before FinishSpawning")))
	{
		DuelAllies.Reset();
		for (APlayerState* Ally : Allies)
		{
			if (Ally && Ally != DuelSide)
			{
				DuelAllies.Add(Ally);
			}
		}
	}
}

void APTCreatureCharacter::SetWildSpecies(int32 InSpeciesId, EPTCreatureVariant InVariant, bool bInShiny)
{
	if (ensureMsgf(HasAuthority() && !HasActorBegunPlay(), TEXT("SetWildSpecies is server only, before FinishSpawning")))
	{
		SpeciesId = InSpeciesId;
		Variant = InVariant;
		bShiny = bInShiny;
	}
}

FText APTCreatureCharacter::PickDisplayName(const FString& InNickname, const FText& SpeciesName)
{
	// What a player typed is never translated.
	return InNickname.TrimStartAndEnd().IsEmpty() ? SpeciesName : FText::AsCultureInvariant(InNickname);
}

void APTCreatureCharacter::OnRep_Nickname()
{
	RefreshNameplate();
}

FText APTCreatureCharacter::GetNameplateText() const
{
	// Clients know the species from the visual component's load (the server's Species is server-only state).
	const UPTSpeciesData* Shown = Visual ? Visual->GetShownSpecies() : nullptr;
	const UPTSpeciesData* Data = Shown ? Shown : Species.Get();
	if (!Data)
	{
		return FText::GetEmpty();
	}
	FText Name = PTCreatureVariants::FormatName(PickDisplayName(Nickname, Data->GetDisplayName()), Variant);
	if (bPossessed)
	{
		Name = FText::Format(FText::FromStringTable(PTGameplayStringTables::Creatures, TEXT("Variant.Possessed.Name")), Name);
	}
	if (bShiny)
	{
		Name = FText::Format(FText::FromStringTable(PTGameplayStringTables::Creatures, TEXT("Variant.Shiny.Name")), Name);
	}
	// M4: status effects show next to the name (their tags replicate to everyone), until the status icons exist.
	const struct { FGameplayTag Tag; const TCHAR* Key; } Marks[] = { { PTTags::Status_Burn.GetTag(), TEXT("Status.Short.Burn") },
		{ PTTags::Status_Poison.GetTag(), TEXT("Status.Short.Poison") }, { PTTags::Status_Paralysis.GetTag(), TEXT("Status.Short.Paralysis") },
		{ PTTags::Status_Sleep.GetTag(), TEXT("Status.Short.Sleep") }, { PTTags::Status_Freeze.GetTag(), TEXT("Status.Short.Freeze") },
		{ PTTags::Status_Confusion.GetTag(), TEXT("Status.Short.Confusion") } };
	for (const auto& Mark : Marks)
	{
		if (CreatureAbilitySystem->HasMatchingGameplayTag(Mark.Tag))
		{
			Name = FText::Format(FText::FromStringTable(PTGameplayStringTables::Combat, TEXT("Status.NameFormat")), Name,
				FText::FromStringTable(PTGameplayStringTables::Combat, Mark.Key));
		}
	}
	return Name;
}

EPTTemperament APTCreatureCharacter::GetTemperament() const
{
	return PTCreatureVariants::GetTemperament(Variant, bIsPartner);
}

void APTCreatureCharacter::FaceToward(AActor* Target)
{
	AAIController* AI = Cast<AAIController>(GetController());
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!HasAuthority() || !Target || !AI || !Movement || bIsPartner)
	{
		return;
	}
	if (CombatFacing.IsValid())
	{
		return; // in a fight it already faces its target
	}
	// Turning in place: the controller's desired rotation instead of the walking direction, until StopFacing.
	// Cosmetic (ADR-013): no State.InCombat, no aggro; the AI stage (M2 S7) decides what provokes.
	ApplyFacing(Target);
	GetWorldTimerManager().SetTimer(FaceTimer, this, &ThisClass::StopFacing, FMath::Max(GetDefault<UPTCreatureSettings>()->FaceSeconds, UE_KINDA_SMALL_NUMBER), false);
}

void APTCreatureCharacter::ApplyFacing(AActor* Target)
{
	AAIController* AI = Cast<AAIController>(GetController());
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (AI && Movement && Target)
	{
		Movement->bOrientRotationToMovement = false;
		Movement->bUseControllerDesiredRotation = true;
		AI->SetFocus(Target);
	}
}

void APTCreatureCharacter::SetCombatFacing(AActor* Target)
{
	if (!HasAuthority() || CombatFacing.Get() == Target)
	{
		return;
	}
	CombatFacing = Target;
	if (!Target)
	{
		GetWorldTimerManager().ClearTimer(CombatFacingTimer);
		StopFacing();
		return;
	}
	GetWorldTimerManager().ClearTimer(FaceTimer);
	ApplyFacing(Target);
	GetWorldTimerManager().SetTimer(CombatFacingTimer, this, &ThisClass::CheckCombatFacing, GetDefault<UPTCreatureSettings>()->TargetCheckInterval, true);
}

void APTCreatureCharacter::CheckCombatFacing()
{
	const AActor* Target = CombatFacing.Get();
	if (!Target || UPTCombatLibrary::IsDead(Target) || UPTCombatLibrary::IsDead(this))
	{
		SetCombatFacing(nullptr);
	}
}

void APTCreatureCharacter::StopFacing()
{
	if (CombatFacing.IsValid())
	{
		return; // the selection's short look ended, but the fight still holds the facing
	}
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->bUseControllerDesiredRotation = false;
		Movement->bOrientRotationToMovement = true;
	}
}

void APTCreatureCharacter::SetPartnerOf(AController* Trainer)
{
	if (!ensureMsgf(HasAuthority() && !HasActorBegunPlay(), TEXT("SetPartnerOf is server only, before FinishSpawning")) || !Trainer)
	{
		return;
	}
	// The owner is the trainer's controller: Mixed replication reaches it (ADR-004), and hostility puts the partner on
	// that player's side (GetHostilityInfo).
	SetOwner(Trainer);
	PartnerTrainer = Trainer;
	bIsPartner = true;
	AIControllerClass = APTPartnerAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::Spawned;
	if (APTPlayerState* PS = Trainer->GetPlayerState<APTPlayerState>())
	{
		TrainerLevelHandle = PS->OnTrainerLevelChanged.AddWeakLambda(this, [this](int32 /*Old*/, int32 New)
		{
			ApplyPartnerLevelLayer(New);
		});
	}
}

APawn* APTCreatureCharacter::GetPartnerTrainer() const
{
	const AController* Trainer = bIsPartner ? Cast<AController>(GetOwner()) : nullptr;
	const APTPlayerController* Player = Cast<APTPlayerController>(Trainer);
	return Player ? Player->GetTrainerBody() : (Trainer ? Trainer->GetPawn() : nullptr);
}

void APTCreatureCharacter::ApplyPartnerLevelLayer(int32 Level)
{
	if (bIsPartner)
	{
		ApplyLevelLayer(Level);
	}
}

void APTCreatureCharacter::ApplyLevelLayer(int32 Level)
{
	if (!HasAuthority() || !Species)
	{
		return; // applied again once the species is in (ApplySpecies)
	}
	if (PartnerLevelLayer.IsValid())
	{
		CreatureAbilitySystem->RemoveActiveGameplayEffect(PartnerLevelLayer);
	}
	const FGameplayEffectSpecHandle Spec = UPTGE_Layer_PartnerTrainerLevel::MakeSpec(*CreatureAbilitySystem,
		GetDefault<UPTProgressionSettings>()->GetTrainerLevelCurve(), Level);
	if (Spec.IsValid())
	{
		PartnerLevelLayer = CreatureAbilitySystem->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	}
}

void APTCreatureCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const AController* Trainer = Cast<AController>(GetOwner()))
	{
		if (APTPlayerState* PS = Trainer->GetPlayerState<APTPlayerState>())
		{
			PS->OnTrainerLevelChanged.Remove(TrainerLevelHandle);
		}
	}
	Super::EndPlay(EndPlayReason);
}

// --- Moves (M2 S6, ADR-016) -----------------------------------------------------------------------------------------

void APTCreatureCharacter::GrantRecordMoves()
{
	if (!HasAuthority() || !bIsPartner || !Record.IsSet())
	{
		return;
	}
	TArray<uint16> MoveIds;
	for (const uint16 MoveId : Record->EquippedMoves)
	{
		MoveIds.Add(MoveId); // index = slot; 0 = empty
	}
	GrantMoves(MoveIds);
}

void APTCreatureCharacter::GrantSpeciesMoves()
{
	if (HasAuthority() && !bIsPartner && Species)
	{
		// A mini-boss and a Shadow captain also use the species' next move (Vol. 2 ch. 9: "an extra move").
		// A trainer's or a dungeon's creature knows what a trainer of its level would have unlocked.
		GrantMoves(PTCreatureVariants::IsTrainerTeam(Variant) ? Species->GetMovesAtLevel(DuelLevel)
			: PTCreatureVariants::HasBossDrops(Variant) ? Species->GetBossMoves(GetDefault<UPTCreatureSettings>()->BossExtraMoves) : Species->GetStartingMoves());
	}
}

void APTCreatureCharacter::GrantMoves(const TArray<uint16>& MoveIds)
{
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	TArray<int32> ToLoad;
	for (const uint16 MoveId : MoveIds)
	{
		if (MoveId != 0)
		{
			ToLoad.Add(MoveId);
		}
	}
	if (!Catalog || ToLoad.IsEmpty())
	{
		return;
	}
	MovesLoadHandle = Catalog->RequestMoves(ToLoad, [WeakThis = TWeakObjectPtr<ThisClass>(this), MoveIds]()
	{
		ThisClass* Self = WeakThis.Get();
		UPTCreatureDataSubsystem* LoadedCatalog = Self ? UPTCreatureDataSubsystem::Get(Self) : nullptr;
		if (!Self || !LoadedCatalog)
		{
			return;
		}
		for (int32 Slot = 0; Slot < FMath::Min(MoveIds.Num(), PTCreature::NumMoveSlots); ++Slot)
		{
			const UPTMoveData* Move = MoveIds[Slot] != 0 ? LoadedCatalog->FindLoadedMove(MoveIds[Slot]) : nullptr;
			if (Move && !Self->GetMoveInSlot(Slot))
			{
				// The move data is the spec's source object; the slot is its InputID (the cooldown tag and the bar use it).
				FGameplayAbilitySpec Spec(PTMoves::GetAbilityClass(*Move), 1, Slot, const_cast<UPTMoveData*>(Move));
				Self->CreatureAbilitySystem->GiveAbility(Spec);
			}
		}
	});
}

void APTCreatureCharacter::RegrantRecordMoves()
{
	if (!HasAuthority() || !bIsPartner || !Record.IsSet() || !CreatureAbilitySystem)
	{
		return;
	}
	TArray<FGameplayAbilitySpecHandle> Old;
	for (const FGameplayAbilitySpec& Spec : CreatureAbilitySystem->GetActivatableAbilities())
	{
		if (Spec.InputID >= 0 && Spec.InputID < PTCreature::NumMoveSlots && UPTGA_Move::GetMoveOf(Spec))
		{
			Old.Add(Spec.Handle);
		}
	}
	for (const FGameplayAbilitySpecHandle& Handle : Old)
	{
		CreatureAbilitySystem->ClearAbility(Handle);
	}
	GrantRecordMoves();
}

const UPTMoveData* APTCreatureCharacter::GetMoveInSlot(int32 Slot) const
{
	for (const FGameplayAbilitySpec& Spec : CreatureAbilitySystem->GetActivatableAbilities())
	{
		if (Spec.InputID == Slot)
		{
			return UPTGA_Move::GetMoveOf(Spec);
		}
	}
	return nullptr;
}

FPTMoveStats APTCreatureCharacter::GetMoveStats(const UPTMoveData& Move) const
{
	const UPTMoveUpgradeSettings& Settings = *GetDefault<UPTMoveUpgradeSettings>();
	FPTMoveStats Stats = PTMoveUpgrades::Compute(Move, Record.IsSet() ? PTMoveUpgrades::Find(Record.GetValue(), Move.MoveId) : nullptr, Settings);
	// The move in the first slot is the basic attack (wild bodies too): free and quick.
	const UPTMoveData* Basic = GetMoveInSlot(0);
	if (Basic && Basic->MoveId == Move.MoveId)
	{
		PTMoveUpgrades::MakeBasicAttack(Stats, Settings);
	}
	return Stats;
}

void APTCreatureCharacter::RefreshRecord(const FPTCreatureInstance& InRecord)
{
	if (HasAuthority() && Record.IsSet() && Record->InstanceId == InRecord.InstanceId)
	{
		const bool bShinyChanged = bShiny != InRecord.bShiny;
		Record = InRecord;
		bShiny = InRecord.bShiny;
		if (Species)
		{
			PTCreatureStats::ApplyRecordLayers(*CreatureAbilitySystem, InRecord, RecordLayerHandles);
			if (bShinyChanged)
			{
				if (VariantLayer.IsValid())
				{
					CreatureAbilitySystem->RemoveActiveGameplayEffect(VariantLayer);
				}
				const FGameplayEffectSpecHandle ShinySpec = UPTGE_Layer_Variant::MakeSpec(
					*CreatureAbilitySystem, EPTCreatureVariant::Normal, bShiny, /*bIsPartner*/ true);
				VariantLayer = ShinySpec.IsValid()
					? CreatureAbilitySystem->ApplyGameplayEffectSpecToSelf(*ShinySpec.Data.Get())
					: FActiveGameplayEffectHandle();
			}
			PTCreatureStats::ApplyRecordVitals(*CreatureAbilitySystem, InRecord, *Species);
		}
		if (Nickname != InRecord.Nickname)
		{
			Nickname = InRecord.Nickname;
			OnRep_Nickname(); // a listen server draws too
		}
		if (bShinyChanged)
		{
			Visual->RefreshLook(); // the staff preview changes a listen server's already-active body
			RefreshNameplate();
		}
	}
}

bool APTCreatureCharacter::UseMoveOn(int32 Slot, AActor* Target, float Charge)
{
	const UPTMoveData* SlotMove = GetMoveInSlot(Slot);
	if (!HasAuthority() || !SlotMove || (!Target && PTMoveShapes::NeedsTarget(*SlotMove)))
	{
		return false;
	}
	for (const FGameplayAbilitySpec& Spec : CreatureAbilitySystem->GetActivatableAbilities())
	{
		if (Spec.InputID == Slot)
		{
			FGameplayEventData Event;
			Event.Instigator = this;
			Event.Target = Target;
			Event.EventMagnitude = Charge; // how charged (0..1), decided by the server
			return CreatureAbilitySystem->TriggerAbilityFromGameplayEvent(Spec.Handle, CreatureAbilitySystem->AbilityActorInfo.Get(),
				PTTags::Ability_Move, &Event, *CreatureAbilitySystem);
		}
	}
	return false;
}

void APTCreatureCharacter::HandleGameplayCue(AActor* MyTarget, FGameplayTag EventTag, EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters)
{
	Super::HandleGameplayCue(MyTarget, EventTag, EventType, Parameters);
	if (EventType != EGameplayCueEvent::Executed || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (EventTag == PTTags::GameplayCue_Move_Charge)
	{
		// The charge of a held move: light gathering on the body in the move's type colour while it is held.
		const UPTMoveData* Charging = Cast<UPTMoveData>(Parameters.SourceObject.Get());
		APTMoveVfxActor::SpawnCharge(*this, Charging ? Charging->Type : FGameplayTag(), Parameters.RawMagnitude);
		return;
	}
	if (EventTag == PTTags::GameplayCue_Move_Use)
	{
		const UPTMoveData* Move = Cast<UPTMoveData>(Parameters.SourceObject.Get());
		const EPTCreatureAnimSlot FallbackSlot = static_cast<EPTCreatureAnimSlot>(FMath::RoundToInt(Parameters.RawMagnitude));
		Visual->PlayMoveClip(Move ? Move->AnimFamily : NAME_None,
			Move ? Move->AnimSlot == EPTCreatureAnimSlot::PhysicalMove : FallbackSlot == EPTCreatureAnimSlot::PhysicalMove);
		if (Move)
		{
			APTMoveVfxActor::SpawnMove(*this, *Move, Parameters.Location);
		}
	}
	else if (EventTag == PTTags::GameplayCue_Move_Telegraph)
	{
		// The mark on the ground of a shaped move (Vol. 2 ch. 7.3): local and cosmetic; the shape arrives as numbers.
		FPTMoveArea Area;
		Area.Shape = static_cast<EPTMoveShape>(Parameters.AbilityLevel);
		Area.Origin = Parameters.Location;
		Area.Forward = FVector(Parameters.Normal);
		PTMoveShapes::UnpackSizeAndRange(Parameters.NormalizedMagnitude, Area.Size, Area.Range);
		++TelegraphFxCount;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (APTTelegraphFx* Fx = GetWorld()->SpawnActor<APTTelegraphFx>(APTTelegraphFx::StaticClass(), Area.Origin, FRotator::ZeroRotator, Params))
		{
			Fx->Play(Area, Parameters.RawMagnitude);
		}
	}
}

UNetConnection* APTCreatureCharacter::GetNetConnection() const
{
	const AController* Trainer = bIsPartner ? Cast<AController>(GetOwner()) : nullptr;
	return Trainer && Trainer != GetController() ? Trainer->GetNetConnection() : Super::GetNetConnection();
}
