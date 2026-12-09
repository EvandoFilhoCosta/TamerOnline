// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTPartner.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTAppearanceComponent.h"
#include "Appearance/PTAppearanceSettings.h"
#include "Appearance/PTCharacterCreation.h"
#include "Components/SkeletalMeshComponent.h"
#include "Interaction/PTDialogueData.h"
#include "Framework/PTPersistence.h"
#include "Framework/PTPlayerState.h"
#include "Framework/PTPlayerController.h"
#include "Interaction/PTChestActor.h"
#include "Interaction/PTChestChoice.h"
#include "Interaction/PTInteractableComponent.h"
#include "Interaction/PTNpcActor.h"
#include "Quests/PTQuests.h"
#include "Components/TextRenderComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"
#include "Interaction/PTInteractionSettings.h"
#include "Framework/PTGameMode.h"
#include "World/PTCitizenship.h"
#include "Items/PTWalletComponent.h"
#include "Trainers/PTTrainerBattle.h"
#include "Dungeons/PTDungeon.h"
#include "Interaction/PTSignActor.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

// --- Sign ---

APTSignActor::APTSignActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	// A plain root at floor level, so scaling the mesh in the Blueprint never moves the interaction point.
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(GetRootComponent());

	// In front of the sign (+X), off the floor so the line-of-sight trace doesn't end on the floor's surface.
	Interactable = CreateDefaultSubobject<UPTInteractableComponent>(TEXT("Interactable"));
	Interactable->SetupAttachment(GetRootComponent());
	Interactable->SetRelativeLocation(FVector(60.f, 0.f, 50.f));
	Interactable->SetInteractionType(PTTags::Interaction_Read);
}

FText APTSignActor::GetSignText() const
{
	if (SignText.IsEmpty() && !SignKey.IsNone())
	{
		return FText::FromStringTable(PTDialogue::TableId, SignKey.ToString());
	}
	return SignText.IsEmpty() ? FText::FromStringTable(PTGameplayStringTables::World, TEXT("Sign.Default")) : SignText;
}

EPTInteractionOutcome APTSignActor::ServerInteract(APlayerController& Player, UPTInteractableComponent& InInteractable)
{
	UE_LOG(LogPTGameplay, Verbose, TEXT("%s read %s"), *GetNameSafe(Player.PlayerState), *GetName());
	return EPTInteractionOutcome::Done;
}

FText APTSignActor::GetResultMessage(const UPTInteractableComponent& InInteractable, EPTInteractionOutcome Outcome) const
{
	return Outcome == EPTInteractionOutcome::Done ? GetSignText() : IPTInteractionHandler::GetResultMessage(InInteractable, Outcome);
}

// --- Chest ---

APTChestActor::APTChestActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	// A plain root at floor level, so scaling the meshes in the Blueprint never moves the lid or the interaction point.
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Base = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base"));
	Base->SetupAttachment(GetRootComponent());

	Lid = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Lid"));
	Lid->SetupAttachment(GetRootComponent());

	// In front of the chest (+X), off the floor so the line-of-sight trace doesn't end on the floor's surface.
	Interactable = CreateDefaultSubobject<UPTInteractableComponent>(TEXT("Interactable"));
	Interactable->SetupAttachment(GetRootComponent());
	Interactable->SetRelativeLocation(FVector(60.f, 0.f, 50.f));
	Interactable->SetInteractionType(PTTags::Interaction_Open);
}

FName APTChestActor::MakeRecordId(const FString& MapName, const FString& ActorName)
{
	return FName(*FString::Printf(TEXT("chest.%s.%s"), *MapName, *ActorName));
}

FString APTChestActor::GetCharacterKey(const APlayerController& Player)
{
	const APlayerState* PS = Player.PlayerState;
	if (!PS)
	{
		return FString();
	}
	const FUniqueNetIdRepl& NetId = PS->GetUniqueId();
	return NetId.IsValid() ? NetId.ToString() : FString::Printf(TEXT("PlayerId:%d"), PS->GetPlayerId());
}

EPTInteractionOutcome APTChestActor::ServerInteract(APlayerController& Player, UPTInteractableComponent& InInteractable)
{
	const FString Key = GetCharacterKey(Player);
	if (Key.IsEmpty())
	{
		return EPTInteractionOutcome::NotAvailable;
	}
	// A choice chest only offers its group; the pick comes back as Net.Action.ChooseChest (interacao.md §6).
	if (!ChoiceGroup.IsNone())
	{
		APTPlayerController* Chooser = Cast<APTPlayerController>(&Player);
		const APTPlayerState* State = Player.GetPlayerState<APTPlayerState>();
		const int32 NumOptions = GetDefault<UPTChestSettings>()->GetGroup(ChoiceGroup).Num();
		if (!Chooser || !State || NumOptions == 0)
		{
			return EPTInteractionOutcome::NotAvailable;
		}
		const int32 Chosen = PTChests::FindChosen(ChoiceGroup, NumOptions, [State](FName Record) { return State->HasRecord(Record); });
		if (Chosen != INDEX_NONE)
		{
			Chooser->ClientChestChosen(ChoiceGroup, static_cast<uint8>(Chosen), false);
			return EPTInteractionOutcome::AlreadyUsed;
		}
		Chooser->ClientOfferChestChoice(this);
		return EPTInteractionOutcome::Done;
	}
	// A stored character (M5) carries the record itself, so it survives the server: "chest.<Map>.<Actor>".
	if (APTPlayerState* State = Player.GetPlayerState<APTPlayerState>(); State && State->GetCharacterId().IsValid())
	{
		const FName Record = GetRecordId();
		if (State->HasRecord(Record))
		{
			return EPTInteractionOutcome::AlreadyUsed;
		}
		State->AddRecord(Record);
		if (IPTPersistence* Store = IPTPersistence::Find(this))
		{
			Store->SaveSoon(*State);
		}
		UE_LOG(LogPTGameplay, Log, TEXT("Chest %s opened by %s (record %s)"), *GetName(), *State->GetPlayerName(), *Record.ToString());
		return EPTInteractionOutcome::Done;
	}
	if (!OpenedBy.TryUse(Key))
	{
		return EPTInteractionOutcome::AlreadyUsed;
	}
	// No reward yet (items: M3, loot and the Looted event: M4). Not persisted until M5.
	UE_LOG(LogPTGameplay, Log, TEXT("Chest %s opened by %s (%s)"), *GetName(), *GetNameSafe(Player.PlayerState), *Key);
	return EPTInteractionOutcome::Done;
}

bool APTChestActor::IsInteractableFor(const APlayerController& Player, const UPTInteractableComponent& InInteractable) const
{
	return !bOpenedLocally;
}

void APTChestActor::OnInteractionConfirmed(APlayerController& Player, UPTInteractableComponent& InInteractable, EPTInteractionOutcome Outcome)
{
	if (Outcome == EPTInteractionOutcome::NotAvailable || bOpenedLocally || !ChoiceGroup.IsNone())
	{
		return; // a choice chest opens when the server says which one was taken (ShowChoice)
	}
	// Opened now, or earlier (e.g. before a reconnect): either way it is open for this player.
	if (APTPlayerController* Viewer = Cast<APTPlayerController>(&Player))
	{
		Viewer->NoteChestRecord(GetRecordId());
	}
	OpenLid();
}

FName APTChestActor::GetRecordId() const
{
	return MakeRecordId(FPackageName::GetShortName(UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName())), GetName());
}

void APTChestActor::BeginPlay()
{
	Super::BeginPlay();
	// A chest built again (a reload, a level that streamed back) looks at what the local player is known to have.
	if (GetNetMode() != NM_DedicatedServer)
	{
		if (const APTPlayerController* Viewer = Cast<APTPlayerController>(GetWorld()->GetFirstPlayerController()))
		{
			ShowKnownState(*Viewer);
		}
	}
}

void APTChestActor::ShowKnownState(const APTPlayerController& Viewer)
{
	if (!ChoiceGroup.IsNone())
	{
		const int32 NumOptions = GetDefault<UPTChestSettings>()->GetGroup(ChoiceGroup).Num();
		const int32 Chosen = NumOptions > 0 ? PTChests::FindChosen(ChoiceGroup, NumOptions, [&Viewer](FName Record) { return Viewer.KnowsChestRecord(Record); }) : INDEX_NONE;
		if (Chosen != INDEX_NONE)
		{
			ShowChoice(Chosen);
		}
		return;
	}
	if (Viewer.KnowsChestRecord(GetRecordId()))
	{
		OpenLid();
	}
}

void APTChestActor::OpenLid()
{
	if (bOpenedLocally)
	{
		return;
	}
	bOpenedLocally = true;
	if (Lid)
	{
		Lid->AddRelativeLocation(LidOpenOffset);
		Lid->AddRelativeRotation(LidOpenRotation);
	}
}

void APTChestActor::ShowChoice(int32 Chosen)
{
	if (Chosen != ChoiceIndex)
	{
		// The others go for this character (only here: every machine sees its own player's choice). Their collision
		// stays: the server's copy still stands there, and the walk must agree with it.
		SetActorHiddenInGame(true);
		bOpenedLocally = true;
		return;
	}
	OpenLid();
}

FText APTChestActor::GetResultMessage(const UPTInteractableComponent& InInteractable, EPTInteractionOutcome Outcome) const
{
	if (!ChoiceGroup.IsNone())
	{
		return Outcome == EPTInteractionOutcome::AlreadyUsed ? FText::FromStringTable(PTGameplayStringTables::World, TEXT("Chest.Choice.Taken"))
			: Outcome == EPTInteractionOutcome::Done ? FText::GetEmpty() : IPTInteractionHandler::GetResultMessage(InInteractable, Outcome);
	}
	switch (Outcome)
	{
	case EPTInteractionOutcome::Done:        return FText::FromStringTable(PTGameplayStringTables::World, TEXT("Chest.Opened"));
	case EPTInteractionOutcome::AlreadyUsed: return FText::FromStringTable(PTGameplayStringTables::World, TEXT("Chest.AlreadyOpened"));
	default:                                 return IPTInteractionHandler::GetResultMessage(InInteractable, Outcome);
	}
}

// --- NPC (test) ---

APTNpcActor::APTNpcActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	// A plain root at floor level, so scaling the meshes in the Blueprint never moves the interaction point.
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetRootComponent());

	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	Head->SetupAttachment(GetRootComponent());

	LocalModel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LocalModel"));
	LocalModel->SetupAttachment(GetRootComponent());
	LocalModel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LocalModel->SetGenerateOverlapEvents(false);
	LocalModel->SetCanEverAffectNavigation(false);
	LocalModel->SetVisibility(false);

	// In front of the NPC (+X), off the floor so the line-of-sight trace doesn't end on the floor's surface.
	Interactable = CreateDefaultSubobject<UPTInteractableComponent>(TEXT("Interactable"));
	Interactable->SetupAttachment(GetRootComponent());
	Interactable->SetRelativeLocation(FVector(60.f, 0.f, 90.f));
	Interactable->SetInteractionType(PTTags::Interaction_Talk);

	// The person: hidden until BeginPlay finds this NPC's look. A character mesh faces +Y, the NPC faces +X.
	Figure = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Figure"));
	Figure->SetupAttachment(GetRootComponent());
	Figure->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Figure->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Figure->SetCanEverAffectNavigation(false);
	Figure->SetVisibility(false);
	Appearance = CreateDefaultSubobject<UPTAppearanceComponent>(TEXT("Appearance"));

	NameLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("NameLabel"));
	NameLabel->SetupAttachment(GetRootComponent());
	NameLabel->SetRelativeLocation(FVector(0.f, 0.f, 215.f));
	NameLabel->SetUsingAbsoluteRotation(true); // it faces the camera, whatever way the NPC faces
	NameLabel->SetHorizontalAlignment(EHTA_Center);
	NameLabel->SetVerticalAlignment(EVRTA_TextCenter);
	NameLabel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	NameLabel->SetCastShadow(false);
	NameLabel->SetWorldSize(22.f);
	NameLabel->SetTextRenderColor(FColor::White);
	NameLabel->SetVisibility(false);
}

FRotator APTNpcActor::LabelRotation(const FRotator& CameraRotation)
{
	return FRotator(-CameraRotation.Pitch, CameraRotation.Yaw + 180.f, 0.f);
}

void APTNpcActor::ShowName(FName NameKey)
{
	if (NameKey.IsNone())
	{
		return;
	}
	NameLabel->SetText(FText::FromStringTable(PTGameplayStringTables::World, NameKey.ToString()));
	NameLabel->SetVisibility(true);
	// The camera may not exist yet: try until it does, then stop (it never turns: ADR-002).
	GetWorldTimerManager().SetTimer(NameTimer, this, &ThisClass::FaceNameToCamera, 0.5f, true, 0.f);
}

void APTNpcActor::FaceNameToCamera()
{
	const APlayerController* Local = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (Local && Local->PlayerCameraManager && Local->GetPawn())
	{
		NameLabel->SetWorldRotation(LabelRotation(Local->PlayerCameraManager->GetCameraRotation()));
		GetWorldTimerManager().ClearTimer(NameTimer);
	}
}

void APTNpcActor::BeginPlay()
{
	Super::BeginPlay();
	if (IsNetMode(NM_DedicatedServer))
	{
		return; // nothing is drawn there
	}
	const bool bHasLocalModel = AskForLocalModel();
	// Its name: a trainer's, else who speaks in its conversation (the conversations load on demand: rule 6).
	if (const FPTTrainerDef* Trainer = GetDefault<UPTTrainerSettings>()->Find(GetTrainerId()))
	{
		ShowName(FName(*Trainer->NameKey));
	}
	else if (const FSoftObjectPath Dialogues = GetDefault<UPTInteractionSettings>()->Dialogues.ToSoftObjectPath(); !DialogueId.IsNone() && !Dialogues.IsNull())
	{
		UAssetManager::GetStreamableManager().RequestAsyncLoad(Dialogues, FStreamableDelegate::CreateWeakLambda(this, [this, Dialogues]()
		{
			const UPTDialogueSet* Set = Cast<UPTDialogueSet>(Dialogues.ResolveObject());
			if (const FPTDialogueNode* Start = Set ? Set->FindNode(DialogueId, UPTDialogueSet::StartNode) : nullptr)
			{
				ShowName(Start->SpeakerKey);
			}
		}));
	}
	if (bHasLocalModel)
	{
		// The authored model wins before either asynchronous load starts. In particular, never ask Appearance to
		// build the catalog figure: its completion would be allowed to make its meshes visible again.
		GetWorldTimerManager().SetTimer(LookTimer, this, &ThisClass::LookAround, 0.25f, true, FMath::FRandRange(0.f, 0.25f));
		return;
	}
	const UPTAppearanceSettings* Settings = GetDefault<UPTAppearanceSettings>();
	const UPTAppearanceCatalog* Catalog = Settings->GetCatalog();
	const FPTNpcLook* Look = Catalog ? Catalog->FindNpcLook(LookKey.IsNone() ? DialogueId : LookKey) : nullptr;
	const FPTAppearance Dressed = Look ? PTCharacterCreation::MakeNpcAppearance(*Catalog, Settings->GetBodyParts(), *Look) : FPTAppearance();
	if (Dressed.BodyId == 0)
	{
		return;
	}
	// The shapes keep their collision (the NPC still blocks the way); only what is seen changes.
	Body->SetVisibility(false);
	Head->SetVisibility(false);
	Figure->SetVisibility(true);
	Appearance->SetIdleOverride(Look->Idle);
	Appearance->SetLocalAppearance(Dressed);
	GetWorldTimerManager().SetTimer(LookTimer, this, &ThisClass::LookAround, 0.25f, true, FMath::FRandRange(0.f, 0.25f));
}

void APTNpcActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (LocalModelHandle.IsValid())
	{
		LocalModelHandle->CancelHandle();
		LocalModelHandle.Reset();
	}
	GetWorldTimerManager().ClearTimer(LookTimer);
	GetWorldTimerManager().ClearTimer(TurnTimer);
	GetWorldTimerManager().ClearTimer(BreathTimer);
	GetWorldTimerManager().ClearTimer(NameTimer);
	Super::EndPlay(EndPlayReason);
}

bool APTNpcActor::AskForLocalModel()
{
	const FName VisualKey = LookKey.IsNone() ? DialogueId : LookKey;
	if (VisualKey.IsNone())
	{
		return false;
	}
	const FString AssetName = FString::Printf(TEXT("SM_Npc_%s"), *VisualKey.ToString());
	const FString PackageName = FString::Printf(TEXT("/Game/_LocalNpcModels/%s"), *AssetName);
	if (!FPackageName::DoesPackageExist(PackageName))
	{
		return false;
	}
	// Decide precedence from the package's existence, not from which asynchronous request happens to finish first.
	// Keep the blocking shapes and their collision; only their rendering is replaced.
	Body->SetVisibility(false);
	Head->SetVisibility(false);
	Figure->SetVisibility(false, true);
	const FSoftObjectPath AssetPath(FString::Printf(TEXT("%s.%s"), *PackageName, *AssetName));
	LocalModelHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(AssetPath, FStreamableDelegate::CreateWeakLambda(this, [this, AssetPath]()
	{
		UStaticMesh* Mesh = Cast<UStaticMesh>(AssetPath.ResolveObject());
		if (!Mesh || !LocalModel)
		{
			return;
		}
		LocalModel->SetStaticMesh(Mesh);
		LocalModel->SetRelativeRotation(FRotator(0.f, FigureYaw, 0.f));
		LocalModel->SetVisibility(true);
		// A still model breathes, each at its own moment (the owner, 18/10: the NPCs looked frozen).
		if (BreathAmount > 0.f)
		{
			BreathPhase = FMath::FRand();
			BreathBase = LocalModel->GetRelativeScale3D();
			GetWorldTimerManager().SetTimer(BreathTimer, this, &ThisClass::StepBreath, 0.1f, true);
		}
		Body->SetVisibility(false);
		Head->SetVisibility(false);
		Figure->SetVisibility(false, true);
	}));
	return true;
}

float APTNpcActor::WantedYaw(const FVector& Npc, float NpcYaw, const FVector* Visitor, float FaceDistance, float MaxTurn, float Glance)
{
	if (Visitor && FVector::DistSquared2D(Npc, *Visitor) <= FMath::Square(FaceDistance) && !Npc.Equals(*Visitor, 1.f))
	{
		const float Toward = FRotator::NormalizeAxis((*Visitor - Npc).Rotation().Yaw - NpcYaw);
		return FMath::Clamp(Toward, -MaxTurn, MaxTurn);
	}
	return FMath::Clamp(Glance, -MaxTurn, MaxTurn);
}

void APTNpcActor::LookAround()
{
	// Whoever plays on this machine: the figure turns to them when they are close, and glances around when alone.
	const UWorld* World = GetWorld();
	const APlayerController* Local = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Visitor = Local ? Local->GetPawn() : nullptr;
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	if (Now >= NextGlanceTime)
	{
		// Cosmetic and local: nothing depends on it, so the engine's own random is right here.
		Glance = FMath::FRandRange(-GlanceAngle, GlanceAngle);
		NextGlanceTime = Now + FMath::FRandRange(GlanceSeconds.X, FMath::Max(GlanceSeconds.X, GlanceSeconds.Y));
	}
	const FVector VisitorAt = Visitor ? Visitor->GetActorLocation() : FVector::ZeroVector;
	GoalYaw = WantedYaw(GetActorLocation(), GetActorRotation().Yaw, Visitor ? &VisitorAt : nullptr, FaceDistance, MaxTurn, Glance);
	if (!FMath::IsNearlyEqual(GoalYaw, FigureYaw, 1.f) && !GetWorldTimerManager().IsTimerActive(TurnTimer))
	{
		GetWorldTimerManager().SetTimer(TurnTimer, this, &ThisClass::StepTurn, 1.f / 30.f, true);
	}
}

void APTNpcActor::StepTurn()
{
	// Eased toward the goal, never faster than TurnSpeed: it starts and stops softly.
	const float Step = FMath::FInterpTo(FigureYaw, GoalYaw, 1.f / 30.f, TurnEase) - FigureYaw;
	FigureYaw += FMath::Clamp(Step, -TurnSpeed / 30.f, TurnSpeed / 30.f);
	// A character mesh faces +Y: -90 is the figure looking where the NPC looks.
	Figure->SetRelativeRotation(FRotator(0.f, -90.f + FigureYaw, 0.f));
	LocalModel->SetRelativeRotation(FRotator(0.f, FigureYaw, 0.f));
	if (FMath::IsNearlyEqual(FigureYaw, GoalYaw, 0.5f))
	{
		GetWorldTimerManager().ClearTimer(TurnTimer);
	}
}

void APTNpcActor::StepBreath()
{
	if (!LocalModel || !LocalModel->IsVisible())
	{
		return;
	}
	BreathPhase = FMath::Fmod(BreathPhase + 0.1f / FMath::Max(BreathSeconds, 0.5f), 1.f);
	const float Rise = 0.5f - 0.5f * FMath::Cos(BreathPhase * 2.f * PI);
	LocalModel->SetRelativeScale3D(BreathBase * FVector(1.f - 0.3f * BreathAmount * Rise, 1.f - 0.3f * BreathAmount * Rise, 1.f + BreathAmount * Rise));
}

FText APTNpcActor::GetPhrase() const
{
	if (!Phrase.IsEmpty())
	{
		return Phrase;
	}
	if (!PhraseKey.IsNone())
	{
		return FText::FromStringTable(PTGameplayStringTables::World, PhraseKey.ToString());
	}
	return FText::FromStringTable(PTGameplayStringTables::World, bHealsTeam ? TEXT("Npc.Healer") : bOpensDepot ? TEXT("Npc.Depot") : bOffersStarter ? TEXT("Npc.Professor") : !ShopId.IsNone() ? TEXT("Npc.Shop") : TEXT("Npc.Default"));
}

EPTInteractionOutcome APTNpcActor::ServerInteract(APlayerController& Player, UPTInteractableComponent& InInteractable)
{
	UE_LOG(LogPTGameplay, Verbose, TEXT("%s talked to %s"), *GetNameSafe(Player.PlayerState), *GetName());
	if (APTPlayerController* Talker = !DialogueId.IsNone() ? Cast<APTPlayerController>(&Player) : nullptr)
	{
		const APTPlayerState* TalkerState = Talker->GetPlayerState<APTPlayerState>();
		// It only talks; an answer asks for the rest. A trainer this character already beat says its line of after the fight.
		const FName Trainer = GetTrainerId();
		const bool bBeaten = TalkerState && !Trainer.IsNone() && TalkerState->HasRecord(PTTrainerBattle::RecordName(Trainer));
		Talker->ClientStartDialogue(this, DialogueId, bBeaten ? PTTrainerBattle::AfterNode : UPTDialogueSet::StartNode);
		if (TalkerState && TalkerState->GetQuests())
		{
			TalkerState->GetQuests()->NotifyTalk(DialogueId);
		}
		return EPTInteractionOutcome::Done;
	}
	if (bHealsTeam)
	{
		PTPartner::HealTeam(Player);
		NoteHealed(Player);
	}
	if (APTPlayerController* Controller = bOpensDepot ? Cast<APTPlayerController>(&Player) : nullptr)
	{
		Controller->ServerOpenDepot(this);
	}
	if (APTPlayerController* Controller = bOffersStarter ? Cast<APTPlayerController>(&Player) : nullptr)
	{
		Controller->ServerOfferStarter(this);
	}
	if (APTPlayerController* Controller = !ShopId.IsNone() ? Cast<APTPlayerController>(&Player) : nullptr)
	{
		Controller->ServerOpenShop(this, ShopId);
	}
	if (APTPlayerController* Controller = !DungeonId.IsNone() ? Cast<APTPlayerController>(&Player) : nullptr)
	{
		ServerRunAction(*Controller, TEXT("Dungeon"));
	}
	if (APTPlayerController* Controller = !GetTrainerId().IsNone() ? Cast<APTPlayerController>(&Player) : nullptr)
	{
		ServerRunAction(*Controller, TEXT("Battle"));
	}
	return EPTInteractionOutcome::Done;
}

void APTNpcActor::NoteHealed(APlayerController& Player) const
{
	// Only citizenship moves where a faint comes back (the owner, 20/10), unless the data says a heal does too.
	if (!GetDefault<UPTCitizenshipSettings>()->bHealSetsRespawn)
	{
		return;
	}
	if (APTGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<APTGameMode>() : nullptr)
	{
		GameMode->NoteHealedAt(Player, *this);
	}
}

FName APTNpcActor::GetTrainerId() const
{
	const FName Id = TrainerId.IsNone() ? DialogueId : TrainerId;
	return GetDefault<UPTTrainerSettings>()->Find(Id) ? Id : NAME_None;
}

bool APTNpcActor::ServerRunAction(APTPlayerController& Player, FName Action)
{
	if (Action == TEXT("Heal") && bHealsTeam)
	{
		PTPartner::HealTeam(Player);
		NoteHealed(Player);
		return true;
	}
	if (Action == TEXT("Depot") && bOpensDepot)
	{
		Player.ServerOpenDepot(this);
		return true;
	}
	if (Action == TEXT("Market") && bOpensMarket)
	{
		Player.ClientOpenMarket();
		return true;
	}
	if (Action == TEXT("Shop") && !ShopId.IsNone())
	{
		Player.ServerOpenShop(this, ShopId);
		return true;
	}
	if (Action == TEXT("Starter") && bOffersStarter)
	{
		Player.ServerOfferStarter(this);
		return true;
	}
	if (Action == TEXT("Dungeon") && !DungeonId.IsNone())
	{
		// The entrance first asks how hard (the owner, 2026-10-13); the choice comes back as Net.Action.EnterDungeon.
		if (!GetDefault<UPTDungeonSettings>()->Find(DungeonId))
		{
			return false;
		}
		const APTPlayerState* Asking = Player.GetPlayerState<APTPlayerState>();
		Player.ClientOfferDungeon(this, DungeonId, Asking ? Asking->GetEnergy() : 0);
		return true;
	}
	if (Action == TEXT("Battle") && !GetTrainerId().IsNone())
	{
		UPTTrainerBattleSubsystem* Battles = UPTTrainerBattleSubsystem::Get(this);
		// An honest refusal (already won, no creature) is told to the player by the fight itself.
		return Battles && Battles->TryStart(Player, *this, GetTrainerId()) != EPTTrainerBattleCheck::UnknownTrainer;
	}
	if (Action == TEXT("Rival") && bRival)
	{
		Player.ServerAskRival();
		return true;
	}
	if (Action == TEXT("Citizenship") && !CitizenshipCity.IsNone())
	{
		// Bought again every time (the owner, 20/10): the money, then this city's Center is where a faint comes back.
		const FPTCitizenshipCity* City = GetDefault<UPTCitizenshipSettings>()->Find(CitizenshipCity);
		APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
		UPTWalletComponent* Wallet = PS ? PS->GetWallet() : nullptr;
		APTGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<APTGameMode>() : nullptr;
		const EPTCitizenshipCheck Check = PTCitizenship::Check(City, CitizenshipCenter != nullptr && GameMode, Wallet ? Wallet->GetBalance() : 0);
		if (Check == EPTCitizenshipCheck::UnknownCity || !Wallet)
		{
			return false;
		}
		if (Check == EPTCitizenshipCheck::NotEnoughMoney || (City->Price > 0 && !Wallet->Spend(City->Price, TEXT("citizenship"))))
		{
			Player.ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::CitizenNoMoney));
			return true;
		}
		GameMode->NoteHealedAt(Player, *CitizenshipCenter);
		Player.ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::CitizenBought));
		UE_LOG(LogPTGameplay, Log, TEXT("%s is a citizen of %s (%lld)"), *PS->GetPlayerName(), *CitizenshipCity.ToString(), City->Price);
		return true;
	}
	return false;
}

FText APTNpcActor::GetResultMessage(const UPTInteractableComponent& InInteractable, EPTInteractionOutcome Outcome) const
{
	if (!DialogueId.IsNone() && Outcome == EPTInteractionOutcome::Done)
	{
		return FText::GetEmpty(); // the conversation box speaks
	}
	return Outcome == EPTInteractionOutcome::Done ? GetPhrase() : IPTInteractionHandler::GetResultMessage(InInteractable, Outcome);
}
