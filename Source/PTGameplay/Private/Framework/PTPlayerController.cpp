// Copyright TamerOnline. All Rights Reserved.

#include "Framework/PTPlayerController.h"
#include "SeasonPass/PTSeasonPass.h"
#include "World/PTMount.h"
#include "Combat/PTKillCredit.h"
#include "Trainers/PTTrainerBattle.h"
#include "Dungeons/PTDungeon.h"
#include "Combat/PTMoveVfxSettings.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Creatures/PTDexComponent.h"
#include "Interaction/PTNpcActor.h"
#include "Quests/PTQuests.h"
#include "Items/PTQuickItems.h"
#include "Appearance/PTBodyParts.h"
#include "Abilities/PTCombatEffects.h"
#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTAppearanceComponent.h"
#include "Appearance/PTAppearanceRules.h"
#include "Appearance/PTAppearanceSettings.h"
#include "Appearance/PTLookDefinition.h"
#include "Appearance/PTOutfitDefinition.h"
#include "Characters/PTTrainerCharacter.h"
#include "Combat/PTCombatLibrary.h"
#include "Combat/PTCombatResolution.h"
#include "Combat/PTCombatSettings.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTCreatureStats.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTGrowth.h"
#include "Creatures/PTSpeciesData.h"
#include "PTGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Emote/PTEmoteComponent.h"
#include "Emote/PTEmoteSet.h"
#include "Creatures/PTWildAIController.h"
#include "World/PTCapabilities.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTItemUse.h"
#include "Items/PTShop.h"
#include "Localization/PTLocalization.h"
#include "Interaction/PTDialogueData.h"
#include "Interaction/PTNpcActor.h"
#include "World/PTPortal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Combat/PTStatus.h"
#include "Attributes/PTVitalSet.h"
#include "Items/PTWalletComponent.h"
#include "Net/UnrealNetwork.h"
#include "Framework/PTPlayerState.h"
#include "Input/PTClickToMoveComponent.h"
#include "Input/PTInputConfig.h"
#include "Interaction/PTInteractableComponent.h"
#include "Interaction/PTInteractionChecks.h"
#include "Interaction/PTInteractionSettings.h"
#include "Items/PTLootSubsystem.h"
#include "Targeting/PTFocusComponent.h"
#include "Targeting/PTFocusSubsystem.h"
#include "Targeting/PTTargetSelectionComponent.h"
#include "Characters/PTCreatureCharacter.h"
#include "Creatures/PTPartner.h"
#include "Creatures/PTPartnerAIController.h"
#include "Camera/PTCameraMath.h"
#include "GameFramework/SpringArmComponent.h"
#include "Creatures/PTStarter.h"
#include "Systems/PTRandomSubsystem.h"
#include "Spawning/PTSpawnTable.h"
#include "Framework/PTHudSettings.h"
#include "Framework/PTSessionNotice.h"
#include "Creatures/PTMoveData.h"
#include "Combat/PTMoveShapes.h"
#include "Abilities/PTGA_Move.h"
#include "Attributes/PTManaSet.h"
#include "Combat/PTHostility.h"
#include "Net/PTNetTags.h"
#include "Net/PTServerRpcGuardComponent.h"
#include "PTGameplay.h"
#include "Staff/PTStaffChecks.h"
#include "Blueprint/UserWidget.h"
#include "CommonInputSubsystem.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StreamableManager.h"
#include "EngineUtils.h"
#include "Interaction/PTChestActor.h"
#include "Interaction/PTChestChoice.h"
#include "Interaction/PTMirrorActor.h"
#include "Framework/PTPersistence.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "HAL/IConsoleManager.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "PTOptionsSubsystem.h"
#include "PTInputRemap.h"

namespace PTPlayerControllerPrivate
{
	const FName ForceTouchLockReason(TEXT("PTForceTouch"));

	void OnForceTouchChanged(IConsoleVariable* /*Var*/)
	{
		if (!GEngine)
		{
			return;
		}
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (UWorld* World = Context.World())
			{
				for (TActorIterator<APTPlayerController> It(World); It; ++It)
				{
					if (It->IsLocalController())
					{
						It->ApplyForceTouch();
					}
				}
			}
		}
	}

	TAutoConsoleVariable<bool> CVarForceTouch(
		TEXT("pt.Input.ForceTouch"),
		false,
		TEXT("Forces touch input mode (touch mapping context and on-screen controls) on every local player. For testing touch on PC."),
		FConsoleVariableDelegate::CreateStatic(&OnForceTouchChanged),
		ECVF_Cheat);
}

APTPlayerController::APTPlayerController()
{
	// Tick stays on (exception to the tick-off rule): the engine processes input and retries ClientRestart from
	// PlayerTick. Without it Enhanced Input never fires and a client can stay stuck in Spectating.

	// Top-down PC game: the cursor is part of the gameplay. ApplyCursorFor hides it for gamepad and touch.
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;

	ClickToMove = CreateDefaultSubobject<UPTClickToMoveComponent>(TEXT("ClickToMove"));
	Focus = CreateDefaultSubobject<UPTFocusComponent>(TEXT("Focus"));
	TargetSelection = CreateDefaultSubobject<UPTTargetSelectionComponent>(TEXT("TargetSelection"));
	RpcGuard = CreateDefaultSubobject<UPTServerRpcGuardComponent>(TEXT("RpcGuard"));
}

void APTPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	if (UCommonInputSubsystem* CommonInput = UCommonInputSubsystem::Get(GetLocalPlayer()))
	{
		InputMethodChangedHandle = CommonInput->OnInputMethodChangedNative.AddUObject(this, &ThisClass::HandleInputMethodChanged);
		ApplyForceTouch();
		ApplyMappingContextFor(CommonInput->GetCurrentInputType());
		ApplyCursorFor(CommonInput->GetCurrentInputType());
	}
	else
	{
		UE_LOG(LogPTGameplay, Warning, TEXT("%s: no CommonInput subsystem; defaulting to keyboard and mouse"), *GetName());
		ApplyMappingContextFor(ECommonInputType::MouseAndKeyboard);
		ApplyCursorFor(ECommonInputType::MouseAndKeyboard);
	}

	CreateTouchControls();
	UpdateBodySelectScreen();
	CreateInteractionWidget();
	CreateMoveBarWidget();
	CreateHudWidget(PartyBarWidgetClass, &ThisClass::PartyBarWidget);
	CreateHudWidget(EmoteWheelWidgetClass, &ThisClass::EmoteWheelWidget);
	CreateHudWidget(BagWidgetClass, &ThisClass::BagWidget);
	CreateHudWidget(DexWidgetClass, &ThisClass::DexWidget);
	CreateHudWidget(LootWindowWidgetClass, &ThisClass::LootWindowWidget);
	CreateHudWidget(MovesWidgetClass, &ThisClass::MovesWidget);
	if (IsLocalController())
	{
		const UPTHudSettings* HudWidgets = GetDefault<UPTHudSettings>();
		const auto AddLayer = [this](const TArray<TSoftClassPtr<UUserWidget>>& Classes, int32 ZOrder)
		{
			for (const TSoftClassPtr<UUserWidget>& Extra : Classes)
			{
				if (Extra.IsNull())
				{
					continue;
				}
				UAssetManager::GetStreamableManager().RequestAsyncLoad(Extra.ToSoftObjectPath(), FStreamableDelegate::CreateWeakLambda(this, [this, Extra, ZOrder]()
				{
					if (UUserWidget* Widget = Extra.Get() ? CreateWidget<UUserWidget>(this, Extra.Get()) : nullptr)
					{
						Widget->AddToViewport(ZOrder);
						RegisterHudWidget(Widget);
					}
				}));
			}
		};
		AddLayer(HudWidgets->ExtraWidgets, HudLayer);   // above the game's HUD
		AddLayer(HudWidgets->FrontWidgets, FrontLayer); // a box that asks something: in front of all of it
	}

	if (ClickToMove)
	{
		ClickToMove->OnInteractClicked.BindUObject(this, &ThisClass::InteractOrWalk);
		ClickToMove->OnActorGoalReached.AddUObject(this, &ThisClass::HandleActorGoalReached);
		ClickToMove->OnSelectClicked.BindUObject(this, &ThisClass::HandleSelectClicked);
		ClickToMove->OnPointerOverride.BindUObject(this, &ThisClass::HandleAimClick);
	}
	if (Focus)
	{
		Focus->Start();
		TargetSelection->StartLocal(Focus);
	}
}

void APTPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority())
	{
		SetDirectControl(false);
	}
	if (APTPlayerState* PS = BodyChosenSource.Get())
	{
		PS->OnBodyChosenChanged.Remove(BodyChosenHandle);
	}
	BodyChosenSource.Reset();
	BodyChosenHandle.Reset();

	if (UCommonInputSubsystem* CommonInput = UCommonInputSubsystem::Get(GetLocalPlayer()))
	{
		CommonInput->OnInputMethodChangedNative.Remove(InputMethodChangedHandle);
		CommonInput->AddOrRemoveInputTypeLock(PTPlayerControllerPrivate::ForceTouchLockReason, ECommonInputType::Touch, false);
	}
	InputMethodChangedHandle.Reset();

	// The contexts live on the local player, which outlives this controller: take ours out so a new one starts clean.
	if (ActiveContext)
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			Subsystem->RemoveMappingContext(ActiveContext);
		}
		ActiveContext = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void APTPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Input)
	{
		UE_LOG(LogPTGameplay, Error, TEXT("%s: InputComponent is not an EnhancedInputComponent (check DefaultInput.ini)"), *GetName());
		return;
	}
	if (!InputConfig)
	{
		UE_LOG(LogPTGameplay, Warning, TEXT("%s: no InputConfig set; input is disabled"), *GetName());
		return;
	}

	if (InputConfig->Move)
	{
		Input->BindAction(InputConfig->Move, ETriggerEvent::Triggered, this, &ThisClass::HandleMove);
		Input->BindAction(InputConfig->Move, ETriggerEvent::Completed, this, &ThisClass::HandleMoveReleased);
	}
	if (InputConfig->Zoom)
	{
		Input->BindAction(InputConfig->Zoom, ETriggerEvent::Triggered, this, &ThisClass::HandleZoom);
	}

	// The pointer (LMB in IMC_KBM): select what is under the cursor, or click-to-move / hold-to-move there.
	if (InputConfig->SelectTarget && ClickToMove)
	{
		Input->BindAction(InputConfig->SelectTarget, ETriggerEvent::Started, ClickToMove.Get(), &UPTClickToMoveComponent::OnPointerPressed);
		Input->BindAction(InputConfig->SelectTarget, ETriggerEvent::Triggered, ClickToMove.Get(), &UPTClickToMoveComponent::OnPointerHeld);
		Input->BindAction(InputConfig->SelectTarget, ETriggerEvent::Completed, ClickToMove.Get(), &UPTClickToMoveComponent::OnPointerReleased);
		Input->BindAction(InputConfig->SelectTarget, ETriggerEvent::Canceled, ClickToMove.Get(), &UPTClickToMoveComponent::OnPointerReleased);
	}

	if (InputConfig->Emote)
	{
		// A tap = the quick emote (on release); held = the emote wheel (emotes.md §2). No Hold trigger on the action:
		// the release must reach us in both cases.
		Input->BindAction(InputConfig->Emote, ETriggerEvent::Started, this, &ThisClass::HandleEmotePressed);
		Input->BindAction(InputConfig->Emote, ETriggerEvent::Completed, this, &ThisClass::HandleEmoteReleased);
		Input->BindAction(InputConfig->Emote, ETriggerEvent::Canceled, this, &ThisClass::HandleEmoteReleased);
	}
	if (InputConfig->ItemWheel)
	{
		Input->BindAction(InputConfig->ItemWheel, ETriggerEvent::Started, this, &ThisClass::HandleItemWheelPressed);
		Input->BindAction(InputConfig->ItemWheel, ETriggerEvent::Completed, this, &ThisClass::HandleItemWheelReleased);
		Input->BindAction(InputConfig->ItemWheel, ETriggerEvent::Canceled, this, &ThisClass::HandleItemWheelReleased);
	}
	if (InputConfig->Bag)
	{
		Input->BindAction(InputConfig->Bag, ETriggerEvent::Started, this, &ThisClass::HandleBag);
	}
	if (InputConfig->Menu)
	{
		Input->BindAction(InputConfig->Menu, ETriggerEvent::Started, this, &ThisClass::HandleMenu);
	}
	if (InputConfig->Map)
	{
		Input->BindAction(InputConfig->Map, ETriggerEvent::Started, this, &ThisClass::HandleMap);
	}
	if (InputConfig->Dex)
	{
		// A tap = the index (on release); held = the map. No Hold trigger on the action, like the emote.
		Input->BindAction(InputConfig->Dex, ETriggerEvent::Started, this, &ThisClass::HandleDexPressed);
		Input->BindAction(InputConfig->Dex, ETriggerEvent::Completed, this, &ThisClass::HandleDexReleased);
		Input->BindAction(InputConfig->Dex, ETriggerEvent::Canceled, this, &ThisClass::HandleDexCanceled);
	}
	if (InputConfig->Moves)
	{
		Input->BindAction(InputConfig->Moves, ETriggerEvent::Started, this, &ThisClass::HandleMoves);
	}
	if (InputConfig->TeamPrevious)
	{
		Input->BindAction(InputConfig->TeamPrevious, ETriggerEvent::Started, this, &ThisClass::HandleTeamPrevious);
	}
	if (InputConfig->TeamNext)
	{
		Input->BindAction(InputConfig->TeamNext, ETriggerEvent::Started, this, &ThisClass::HandleTeamNext);
	}
	if (InputConfig->Interact)
	{
		Input->BindAction(InputConfig->Interact, ETriggerEvent::Started, this, &ThisClass::HandleInteract);
	}
	if (InputConfig->SwitchTarget)
	{
		Input->BindAction(InputConfig->SwitchTarget, ETriggerEvent::Started, this, &ThisClass::HandleSwitchTarget);
	}

	if (InputConfig->PartnerStay)
	{
		Input->BindAction(InputConfig->PartnerStay, ETriggerEvent::Started, this, &ThisClass::HandlePartnerStay);
	}

	if (InputConfig->ToggleCamera)
	{
		Input->BindAction(InputConfig->ToggleCamera, ETriggerEvent::Started, this, &ThisClass::HandleToggleCamera);
	}

	if (InputConfig->DirectControl)
	{
		Input->BindAction(InputConfig->DirectControl, ETriggerEvent::Started, this, &ThisClass::HandleDirectControl);
	}

	// Everything else is a placeholder until its system exists: log once per press.
	if (InputConfig->TogglePartner)
	{
		Input->BindAction(InputConfig->TogglePartner, ETriggerEvent::Started, this, &ThisClass::HandleTogglePartner);
	}

	if (InputConfig->QuickItem)
	{
		Input->BindAction(InputConfig->QuickItem, ETriggerEvent::Started, this, &ThisClass::HandleQuickItem);
	}
	if (InputConfig->ThrowBall)
	{
		Input->BindAction(InputConfig->ThrowBall, ETriggerEvent::Started, this, &ThisClass::HandleThrowBall);
	}
	if (InputConfig->CycleBall)
	{
		Input->BindAction(InputConfig->CycleBall, ETriggerEvent::Started, this, &ThisClass::CycleBall);
	}
	TArray<const UInputAction*> Placeholders;
	// Skills 1-6 command the partner's moves (M2 S6): the trainer never attacks (combate.md §7).
	for (int32 Slot = 0; Slot < InputConfig->Skills.Num(); ++Slot)
	{
		if (InputConfig->Skills[Slot])
		{
			Input->BindAction(InputConfig->Skills[Slot], ETriggerEvent::Started, this, &ThisClass::HandleSkill, Slot);
			// A move that charges fires when the key is let go (the same action, on every device).
			Input->BindAction(InputConfig->Skills[Slot], ETriggerEvent::Completed, this, &ThisClass::HandleSkillReleased, Slot);
		}
	}
	// F1-F6: release that team slot (the party bar's keys; gamepad and touch use the bar or, later, the wheel).
	for (int32 Slot = 0; Slot < InputConfig->PartySlots.Num(); ++Slot)
	{
		if (InputConfig->PartySlots[Slot])
		{
			Input->BindAction(InputConfig->PartySlots[Slot], ETriggerEvent::Started, this, &ThisClass::HandlePartySlot, Slot);
		}
	}

	for (const UInputAction* Action : Placeholders)
	{
		if (Action)
		{
			Input->BindAction(Action, ETriggerEvent::Started, this, &ThisClass::LogPlaceholderAction, Action);
		}
	}
}

void APTPlayerController::PlayerTick(float DeltaTime)
{
	// Input is processed in Super, then the click-to-move steers; both run before the pawn's movement tick.
	Super::PlayerTick(DeltaTime);

	if (ClickToMove)
	{
		ClickToMove->UpdateMove(DeltaTime);
	}
	UpdateCameraTurn();
	if (IsFullPanelOpen())
	{
		UpdateHudVisibility(); // HUD widgets with their own refresh timers stay behind the Full panel
	}
}

void APTPlayerController::SetPawn(APawn* InPawn)
{
	if (ClickToMove && InPawn != GetPawn())
	{
		ClickToMove->Cancel();
	}
	Super::SetPawn(InPawn);
	if (TrainerBody)
	{
		OnRep_TrainerBody();
	}
}

APTTrainerCharacter* APTPlayerController::GetTrainerBody() const
{
	APTTrainerCharacter* Current = GetPawn<APTTrainerCharacter>();
	return IsValid(Current) ? Current : (IsValid(TrainerBody) ? TrainerBody.Get() : nullptr);
}

void APTPlayerController::OnRep_TrainerBody()
{
	if (APTTrainerCharacter* Trainer = TrainerBody.Get(); IsValid(Trainer) && Trainer->GetRidden())
	{
		Trainer->RefreshPassengerCamera();
		if (IsLocalController())
		{
			SetViewTarget(Trainer);
		}
	}
}

void APTPlayerController::AutoManageActiveCameraTarget(AActor* SuggestedTarget)
{
	APTTrainerCharacter* Passenger = TrainerBody.Get();
	Super::AutoManageActiveCameraTarget(IsValid(Passenger) && Passenger->GetRidden() ? Passenger : SuggestedTarget);
}

void APTPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	UpdateBodySelectScreen();
}

void APTPlayerController::UpdateBodySelectScreen()
{
	if (!IsLocalController())
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (PS && BodyChosenSource.Get() != PS)
	{
		if (APTPlayerState* Old = BodyChosenSource.Get())
		{
			Old->OnBodyChosenChanged.Remove(BodyChosenHandle);
		}
		BodyChosenSource = PS;
		BodyChosenHandle = PS->OnBodyChosenChanged.AddUObject(this, &ThisClass::UpdateBodySelectScreen);
	}

	const bool bWanted = WantsBodySelectScreen(PS != nullptr, PS && PS->HasChosenBody(), !BodySelectClass.IsNull(), bAccountScreensOpen);
	if (!bWanted)
	{
		if (BodySelect)
		{
			BodySelect->RemoveFromParent();
			BodySelect = nullptr;
		}
		return;
	}
	if (BodySelect || bLoadingBodySelect)
	{
		return;
	}

	bLoadingBodySelect = true;
	TWeakObjectPtr<ThisClass> WeakThis(this);
	UAssetManager::GetStreamableManager().RequestAsyncLoad(BodySelectClass.ToSoftObjectPath(), [WeakThis]()
	{
		ThisClass* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}
		Self->bLoadingBodySelect = false;
		const APTPlayerState* State = Self->GetPlayerState<APTPlayerState>();
		UClass* WidgetClass = Self->BodySelectClass.Get();
		if (Self->BodySelect || !WidgetClass || !State || State->HasChosenBody() || Self->bAccountScreensOpen)
		{
			return;
		}
		Self->BodySelect = CreateWidget<UUserWidget>(Self, WidgetClass);
		if (Self->BodySelect)
		{
			Self->BodySelect->AddToViewport(10);
			Self->RegisterHudWidget(Self->BodySelect); // it leaves the picture behind a screen that covers the game
		}
	});
}

bool APTPlayerController::WantsBodySelectScreen(bool bHasPlayerState, bool bBodyChosen, bool bHasClass, bool bAccountScreensOpen)
{
	return bHasPlayerState && !bBodyChosen && bHasClass && !bAccountScreensOpen;
}

void APTPlayerController::SetAccountScreensOpen(bool bOpen)
{
	if (bAccountScreensOpen != bOpen)
	{
		bAccountScreensOpen = bOpen;
		UpdateBodySelectScreen();
	}
}

void APTPlayerController::RequestSelectBody(uint8 BodyId)
{
	ServerSelectBody(BodyId);
}

void APTPlayerController::ServerSelectBody_Implementation(uint8 BodyId)
{
	const FGameplayTag Action = PTNetTags::Net_Action_SelectBody;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (!PS)
	{
		return; // honest race: no record right now
	}
	if (PS->HasChosenBody())
	{
		// The pick screen closes once the choice replicates; a second pick is not an honest request (M5 login owns it).
		RpcGuard->Reject(Action, TEXT("body already chosen"));
		return;
	}
	FString Reason;
	switch (PS->SelectBody(BodyId, Reason))
	{
	case EPTAppearanceResult::Applied:
		UE_LOG(LogPTGameplay, Log, TEXT("%s picked body %d"), *PS->GetPlayerName(), BodyId);
		break;
	case EPTAppearanceResult::Invalid:
	case EPTAppearanceResult::NotOwned:
		RpcGuard->Reject(Action, *Reason);
		break;
	case EPTAppearanceResult::Unavailable:
		UE_LOG(LogPTGameplay, Warning, TEXT("%s: body pick unavailable: %s"), *GetName(), *Reason);
		break;
	}
}

void APTPlayerController::ApplyForceTouch()
{
	if (UCommonInputSubsystem* CommonInput = UCommonInputSubsystem::Get(GetLocalPlayer()))
	{
		const bool bForce = PTPlayerControllerPrivate::CVarForceTouch.GetValueOnGameThread();
		CommonInput->AddOrRemoveInputTypeLock(PTPlayerControllerPrivate::ForceTouchLockReason, ECommonInputType::Touch, bForce);
	}
}

void APTPlayerController::HandleInputMethodChanged(ECommonInputType NewInputType)
{
	ApplyMappingContextFor(NewInputType);
	ApplyCursorFor(NewInputType);
}

void APTPlayerController::ApplyCursorFor(ECommonInputType InputType)
{
	const bool bMouse = InputType == ECommonInputType::MouseAndKeyboard;
	SetShowMouseCursor(bMouse);

	// Click-to-move belongs to the mouse: picking up the stick or touching the screen stops it.
	if (!bMouse && ClickToMove)
	{
		ClickToMove->Cancel();
	}
}

void APTPlayerController::ApplyMappingContextFor(ECommonInputType InputType)
{
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!Subsystem || !InputConfig)
	{
		return;
	}

	if (!KeyboardContext)
	{
		RefreshKeyboardMappings();
	}
	UInputMappingContext* Wanted = nullptr;
	switch (InputType)
	{
	case ECommonInputType::Gamepad: Wanted = InputConfig->GamepadContext; break;
	case ECommonInputType::Touch:   Wanted = InputConfig->TouchContext; break;
	default:                        Wanted = KeyboardContext; break;
	}

	if (Wanted == ActiveContext)
	{
		return;
	}
	if (ActiveContext)
	{
		Subsystem->RemoveMappingContext(ActiveContext);
	}
	if (Wanted)
	{
		Subsystem->AddMappingContext(Wanted, InputConfig->ContextPriority);
	}
	ActiveContext = Wanted;
	// A key held in the old context may never report its release; the new device sets it again while moving.
	bMoveInputHeld = false;

	UE_LOG(LogPTGameplay, Log, TEXT("%s: input context -> %s"), *GetName(), *GetNameSafe(Wanted));
}

void APTPlayerController::CreateTouchControls()
{
	if (TouchControlsClass.IsNull())
	{
		return;
	}

	TWeakObjectPtr<ThisClass> WeakThis(this);
	UAssetManager::GetStreamableManager().RequestAsyncLoad(TouchControlsClass.ToSoftObjectPath(), [WeakThis]()
	{
		ThisClass* Self = WeakThis.Get();
		if (!Self || Self->TouchControls)
		{
			return;
		}
		if (UClass* WidgetClass = Self->TouchControlsClass.Get())
		{
			Self->TouchControls = CreateWidget<UUserWidget>(Self, WidgetClass);
			if (Self->TouchControls)
			{
				Self->TouchControls->AddToViewport();
				Self->RegisterHudWidget(Self->TouchControls);
			}
		}
	});
}

void APTPlayerController::SetFullScreenUi(const UObject* Screen, bool bOpen)
{
	if (bOpen)
	{
		FullScreens.Add(Screen);
	}
	else
	{
		FullScreens.Remove(Screen);
	}
	if (ClickToMove)
	{
		ClickToMove->SetWorldBlocked(IsWorldInputBlocked());
	}
}

bool APTPlayerController::ShouldClosePanel(FName OpenGroup, FName OpeningGroup)
{
	const FName Side(TEXT("Side"));
	const FName Full(TEXT("Full"));
	return (OpenGroup == Side && OpeningGroup == Side) || OpenGroup == Full || OpeningGroup == Full;
}

void APTPlayerController::NotifyPanelOpened(const UObject* Panel, FName Group)
{
	if (!Panel)
	{
		return;
	}
	OpenPanels.RemoveAll([](const TPair<TWeakObjectPtr<const UObject>, FName>& Entry) { return !Entry.Key.IsValid(); });
	TArray<const UObject*> ToClose;
	for (const TPair<TWeakObjectPtr<const UObject>, FName>& Entry : OpenPanels)
	{
		if (Entry.Key.Get() != Panel && ShouldClosePanel(Entry.Value, Group))
		{
			ToClose.Add(Entry.Key.Get());
		}
	}
	OpenPanels.RemoveAll([Panel](const TPair<TWeakObjectPtr<const UObject>, FName>& Entry) { return !Entry.Key.IsValid() || Entry.Key.Get() == Panel; });
	OpenPanels.Emplace(Panel, Group);
	for (const UObject* OpenPanel : ToClose)
	{
		OnPanelShouldClose.Broadcast(OpenPanel);
	}
	UpdateHudVisibility();
}

void APTPlayerController::NotifyPanelClosed(const UObject* Panel)
{
	OpenPanels.RemoveAll([Panel](const TPair<TWeakObjectPtr<const UObject>, FName>& Entry) { return !Entry.Key.IsValid() || Entry.Key.Get() == Panel; });
	UpdateHudVisibility();
}

bool APTPlayerController::IsFullPanelOpen() const
{
	return OpenPanels.ContainsByPredicate([](const TPair<TWeakObjectPtr<const UObject>, FName>& Entry)
	{
		return Entry.Key.IsValid() && Entry.Value == FName(TEXT("Full"));
	});
}

bool APTPlayerController::IsOpenFullPanel(const UObject* Panel) const
{
	return OpenPanels.ContainsByPredicate([Panel](const TPair<TWeakObjectPtr<const UObject>, FName>& Entry)
	{
		return Entry.Key.Get() == Panel && Entry.Value == FName(TEXT("Full"));
	});
}

void APTPlayerController::RegisterHudWidget(UUserWidget* Widget)
{
	if (Widget && !ExtraHudWidgets.Contains(Widget))
	{
		ExtraHudWidgets.Add(Widget);
	}
	UpdateHudVisibility();
}

void APTPlayerController::UpdateHudVisibility()
{
	const bool bHideHud = IsFullPanelOpen();
	if (UWorld* World = GetWorld())
	{
		if (bHideHud && !World->GetTimerManager().IsTimerActive(HudHideTimer))
		{
			World->GetTimerManager().SetTimer(HudHideTimer, this, &ThisClass::UpdateHudVisibility, 0.25f, true);
		}
		else if (!bHideHud)
		{
			World->GetTimerManager().ClearTimer(HudHideTimer);
		}
	}
	const UPTHudSettings* Settings = GetDefault<UPTHudSettings>();
	for (int32 Index = ExtraHudWidgets.Num() - 1; Index >= 0; --Index)
	{
		UUserWidget* Widget = ExtraHudWidgets[Index];
		if (!Widget)
		{
			ExtraHudWidgets.RemoveAt(Index);
			continue;
		}
		const bool bPersistent = Settings->FullScreenPersistentWidgets.ContainsByPredicate([Widget](const TSoftClassPtr<UUserWidget>& Class)
		{
			return Class.ToString() == Widget->GetClass()->GetPathName();
		});
		const TWeakObjectPtr<UUserWidget> WidgetKey(Widget);
		const bool bOpenFullPanel = IsOpenFullPanel(Widget);
		if (bOpenFullPanel)
		{
			// A newly opened full panel may have been hidden behind the previous one. Keep its new visibility,
			// but release the opacity suppression that belonged to its time in the HUD.
			if (HiddenHudVisibilities.Remove(WidgetKey) > 0)
			{
				Widget->SetRenderOpacity(1.f);
			}
		}
		const bool bShouldHide = bHideHud && !bPersistent && !bOpenFullPanel;
		if (bShouldHide)
		{
			if (!HiddenHudVisibilities.Contains(WidgetKey))
			{
				HiddenHudVisibilities.Add(WidgetKey, static_cast<uint8>(Widget->GetVisibility()));
			}
			if (Widget->GetVisibility() != ESlateVisibility::Collapsed)
			{
				Widget->SetVisibility(ESlateVisibility::Collapsed);
			}
			// A widget whose own refresh timer shows it again would be drawn for one frame before the next pass
			// hides it: transparent, that frame is never seen. Set only when it changes (each set invalidates the widget).
			if (Widget->GetRenderOpacity() != 0.f)
			{
				Widget->SetRenderOpacity(0.f);
			}
		}
		else if (!bShouldHide)
		{
			if (const uint8* Previous = HiddenHudVisibilities.Find(WidgetKey))
			{
				Widget->SetVisibility(static_cast<ESlateVisibility>(*Previous));
				Widget->SetRenderOpacity(1.f);
				HiddenHudVisibilities.Remove(WidgetKey);
			}
		}
	}
}

void APTPlayerController::HandleMove(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();
	if (IsWorldInputBlocked())
	{
		return; // a screen covers the game: the stick and the keys are its own
	}
	if (bItemWheelOpen)
	{
		ItemWheelStick = Input; // pointing at an item, not walking
		return;
	}
	if (bEmoteWheelOpen)
	{
		if (bEmoteHeld)
		{
			EmoteWheelStick = Input; // pointing at an emote, not walking
			return;
		}
		if (!Input.IsNearlyZero())
		{
			CloseEmoteWheel(); // the wheel was left open: walking closes it
		}
	}
	bMoveInputHeld = !Input.IsNearlyZero();

	// A dead trainer ignores movement input (the body is also stopped on every machine, ADR-006).
	if (UPTCombatLibrary::IsDead(GetPawn()))
	{
		return;
	}

	// Keys, stick and virtual joystick always win over click-to-move (and a walk-then-interact).
	if (ClickToMove && !Input.IsNearlyZero())
	{
		ClickToMove->Cancel();
		PendingInteract.Reset();
	}

	if (APTTrainerCharacter* Trainer = GetTrainerBody())
	{
		if (GetSteeredCreature())
		{
			// The possessed creature predicts this input through its CMC; the trainer is its passenger.
			SteerDirection(PTCameraMath::MoveDirectionFromYaw(Trainer->GetCameraArm()->GetComponentRotation().Yaw, Input));
			return;
		}
		Trainer->HandleMoveInput(Input);
	}
}

bool APTPlayerController::ShouldSendDirectMove(const FVector& LastSent, const FVector& Now, float SecondsSinceSent, float TurnDegrees, float RepeatSeconds)
{
	const bool bWas = !LastSent.IsNearlyZero();
	const bool bIs = !Now.IsNearlyZero();
	if (bWas != bIs)
	{
		return true; // started or stopped
	}
	if (!bIs)
	{
		return false; // still standing: nothing to say
	}
	const float Cos = FVector::DotProduct(LastSent.GetSafeNormal2D(), Now.GetSafeNormal2D());
	return Cos < FMath::Cos(FMath::DegreesToRadians(TurnDegrees)) || SecondsSinceSent >= RepeatSeconds;
}

void APTPlayerController::SendDirectMove(const FVector& Direction)
{
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	const double Now = GetWorld()->GetTimeSeconds();
	if (ShouldSendDirectMove(LastDirectMove, Direction, static_cast<float>(Now - LastDirectMoveTime), Settings->LeadTurnDegrees, Settings->LeadRepeatSeconds))
	{
		LastDirectMove = Direction;
		LastDirectMoveTime = Now;
		ServerDirectMove(Direction);
	}
}

void APTPlayerController::InjectMoveInput(const FVector2D& Input)
{
	HandleMove(FInputActionValue(Input));
}

bool APTPlayerController::SteerDirection(const FVector& Direction)
{
	if (!GetSteeredCreature())
	{
		return false;
	}
	GetSteeredCreature()->AddMovementInput(Direction.GetSafeNormal2D(), FMath::Min(Direction.Size2D(), 1.0));
	return true;
}

APTCreatureCharacter* APTPlayerController::GetSteeredCreature() const
{
	const APTTrainerCharacter* Trainer = GetTrainerBody();
	APTCreatureCharacter* Creature = GetPawn<APTCreatureCharacter>();
	return Creature && Trainer && Trainer->GetRidden() == Creature ? Creature : nullptr;
}

void APTPlayerController::ServerDirectMove_Implementation(FVector_NetQuantizeNormal Direction)
{
	if (!RpcGuard->CheckRateLimit(PTNetTags::Net_Action_DirectMove))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	APTCreatureCharacter* Partner = PS ? PS->GetActivePartner() : nullptr;
	APTPartnerAIController* Brain = Partner && Partner == GetSteeredCreature() ? Cast<APTPartnerAIController>(Partner->GetController()) : nullptr;
	if (Brain && !UPTCombatLibrary::IsDead(Partner))
	{
		Brain->SetLeadInput(FVector(Direction.X, Direction.Y, 0.0)); // only a direction: the creature's own speed applies
	}
}

void APTPlayerController::ServerDodge_Implementation()
{
	if (!RpcGuard->CheckRateLimit(PTNetTags::Net_Action_Dodge))
	{
		return;
	}
	const APTCreatureCharacter* Steered = GetSteeredCreature();
	if (APTPartnerAIController* Brain = Steered ? DirectControlBrain.Get() : nullptr)
	{
		Brain->Dodge();
	}
}

bool APTPlayerController::SetDirectControl(bool bOn)
{
	APTTrainerCharacter* Trainer = GetTrainerBody();
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (!HasAuthority() || !Trainer || !PS)
	{
		return false;
	}
	bDirectControlWanted = bOn;
	if (!bOn)
	{
		if (APTCreatureCharacter* Was = Trainer->GetRidden())
		{
			APTPartnerAIController* Brain = DirectControlBrain.Get();
			Possess(Trainer);
			Trainer->SetRidden(nullptr);
			if (IsValid(Was))
			{
				if (IsValid(Brain))
				{
					Brain->SetPlayerControlledBody(nullptr);
					Brain->SetLed(false);
					Brain->Possess(Was);
				}
				else
				{
					Was->SpawnDefaultController();
				}
			}
			DirectControlBrain = nullptr;
			TrainerBody = nullptr;
			UE_LOG(LogPTGameplay, Log, TEXT("%s: direct control off"), *PS->GetPlayerName());
		}
		return true;
	}
	if (GetSteeredCreature())
	{
		return true; // repeated entry is idempotent
	}
	if (UPTCombatLibrary::IsDead(Trainer))
	{
		return false;
	}
	const auto Enter = [](APTPlayerController& Self)
	{
		APTTrainerCharacter* Body = Self.GetTrainerBody();
		const APTPlayerState* State = Self.GetPlayerState<APTPlayerState>();
		APTCreatureCharacter* Partner = State ? State->GetActivePartner() : nullptr;
		APTPartnerAIController* Brain = Partner ? Cast<APTPartnerAIController>(Partner->GetController()) : nullptr;
		if (!Self.bDirectControlWanted || Self.GetSteeredCreature() || !Body || !Brain || UPTCombatLibrary::IsDead(Partner) || UPTCombatLibrary::IsDead(Body))
		{
			return false;
		}
		Brain->SetStaying(false);
		Self.TrainerBody = Body;
		Body->SetRidden(Partner);
		Self.DirectControlBrain = Brain;
		Brain->SetPlayerControlledBody(Partner);
		Partner->SetMoveSpeedScale(1.f);
		Partner->SetCombatFacing(nullptr);
		Self.Possess(Partner);
		// APawn would otherwise give the creature the trainer's PlayerState identity.
		Body->RestorePassengerIdentity(&Self);
		Self.OnRep_TrainerBody();
		UE_LOG(LogPTGameplay, Log, TEXT("%s: direct control of %s"), *State->GetPlayerName(), *Partner->GetName());
		return true;
	};
	if (PS->GetActivePartner())
	{
		return Enter(*this);
	}
	// Nobody out: the first creature able to fight comes out, then the trainer hides in it.
	PTPartner::Release(*this, [WeakThis = TWeakObjectPtr<ThisClass>(this), Enter](EPTReleaseCheck Check)
	{
		ThisClass* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}
		if (Check == EPTReleaseCheck::Ok)
		{
			Enter(*Self);
			return;
		}
		// Nobody could come out: the wish goes (a later release must not hide the trainer by surprise); an honest no is told.
		Self->bDirectControlWanted = false;
		if (Check == EPTReleaseCheck::LevelTooLow || Check == EPTReleaseCheck::NoConsciousCreature)
		{
			Self->ClientPartnerNotice(static_cast<uint8>(Check == EPTReleaseCheck::LevelTooLow ? EPTPartnerNotice::LevelTooLow : EPTPartnerNotice::NoConsciousCreature));
		}
	});
	return true;
}

void APTPlayerController::HandlePartnerReleased()
{
	if (bDirectControlWanted && !GetSteeredCreature())
	{
		SetDirectControl(true); // the creature that just came out is the one steered now
	}
}

void APTPlayerController::PTDirectControl(int32 On)
{
	ServerDebugDirectControl(On != 0);
}

void APTPlayerController::ServerDebugDirectControl_Implementation(bool bOn)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_DirectControl;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	PTStaff::LogCommand(this, TEXT("DirectControl"), bOn ? TEXT("on") : TEXT("off"));
	if (!SetDirectControl(bOn))
	{
		RpcGuard->Reject(Action, TEXT("no trainer body able to hide in a creature"));
	}
}

void APTPlayerController::HandleMoveReleased()
{
	bMoveInputHeld = false;
	if (GetSteeredCreature())
	{
		SteerDirection(FVector::ZeroVector);
	}
	EmoteWheelStick = FVector2D::ZeroVector;
	ItemWheelStick = FVector2D::ZeroVector;
}

void APTPlayerController::HandleItemWheelPressed()
{
	// Nothing listens (no widget yet), a screen covers the game, or nothing to use: the press does nothing.
	if (bItemWheelOpen || !OnItemWheel.IsBound() || IsWorldInputBlocked() || UPTCombatLibrary::IsDead(GetPawn()) || GetCarriedUsableItemIds().IsEmpty())
	{
		return;
	}
	CloseEmoteWheel();
	bItemWheelOpen = true;
	ItemWheelStick = FVector2D::ZeroVector;
	OnItemWheel.Broadcast(EPTEmoteWheelEvent::Opened);
}

void APTPlayerController::HandleItemWheelReleased()
{
	if (bItemWheelOpen)
	{
		// The widget uses the item pointed at (if any) through the normal request, then the wheel closes.
		OnItemWheel.Broadcast(EPTEmoteWheelEvent::Released);
		CloseItemWheel();
	}
}

void APTPlayerController::CloseItemWheel()
{
	if (bItemWheelOpen)
	{
		bItemWheelOpen = false;
		ItemWheelStick = FVector2D::ZeroVector;
		OnItemWheel.Broadcast(EPTEmoteWheelEvent::Closed);
	}
}

TArray<int32> APTPlayerController::GetCarriedUsableItemIds() const
{
	TArray<int32> Carried;
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	if (!Inventory || !Catalog)
	{
		return Carried;
	}
	for (const FPTItemInstance& Item : Inventory->GetItems())
	{
		const FPTItemDefinition* Def = Catalog->FindItem(Item.ItemId);
		if (Def && Def->IsUsable() && (Item.Location.Kind == EPTContainerKind::Bag || Item.Location.Kind == EPTContainerKind::Backpack))
		{
			Carried.AddUnique(Item.ItemId);
		}
	}
	return Carried;
}

void APTPlayerController::HandleEmotePressed()
{
	// LB on an open list panel turns its page (the bag's tabs) instead of an emote.
	if (const FPTUiListHandler* List = IsUsingGamepad() ? GetUiList() : nullptr; List && List->Page)
	{
		List->Page(-1);
		return;
	}
	if (bEmoteWheelOpen)
	{
		// The wheel was left open (released with nothing pointed at): this press confirms or just closes it.
		OnEmoteWheel.Broadcast(EPTEmoteWheelEvent::Confirm);
		CloseEmoteWheel();
		return;
	}
	bEmoteHeld = true;
	GetWorldTimerManager().SetTimer(EmoteHoldTimer, this, &ThisClass::OpenEmoteWheel, EmoteWheelHoldSeconds, false);
}

void APTPlayerController::HandleEmoteReleased()
{
	if (!bEmoteHeld)
	{
		return;
	}
	bEmoteHeld = false;
	EmoteWheelStick = FVector2D::ZeroVector;
	if (GetWorldTimerManager().IsTimerActive(EmoteHoldTimer))
	{
		// Released before the hold: a tap, the quick emote.
		GetWorldTimerManager().ClearTimer(EmoteHoldTimer);
		RequestEmote(EPTEmoteBody::Trainer, QuickEmoteIndex);
	}
	else if (bEmoteWheelOpen)
	{
		OnEmoteWheel.Broadcast(EPTEmoteWheelEvent::Released);
	}
}

void APTPlayerController::OpenEmoteWheel()
{
	// No wheel on this machine (no widget class, or it has not loaded yet): the hold ends as a tap would.
	if (!bEmoteHeld || !OnEmoteWheel.IsBound() || UPTCombatLibrary::IsDead(GetPawn()))
	{
		return;
	}
	bEmoteWheelOpen = true;
	EmoteWheelStick = FVector2D::ZeroVector;
	OnEmoteWheel.Broadcast(EPTEmoteWheelEvent::Opened);
}

void APTPlayerController::CloseEmoteWheel()
{
	if (bEmoteWheelOpen)
	{
		bEmoteWheelOpen = false;
		EmoteWheelStick = FVector2D::ZeroVector;
		OnEmoteWheel.Broadcast(EPTEmoteWheelEvent::Closed);
	}
}

void APTPlayerController::RequestEmote(EPTEmoteBody Body, int32 Index)
{
	// No emote RPC from a dead trainer (the server would drop it as NotAllowedNow anyway).
	if (UPTCombatLibrary::IsDead(GetPawn()))
	{
		return;
	}
	const uint8 EmoteIndex = static_cast<uint8>(FMath::Clamp(Index, 0, static_cast<int32>(MAX_uint8)));
	if (Body == EPTEmoteBody::Creature)
	{
		// The creature emotes by itself: the trainer may keep walking.
		ServerRequestEmote(EmoteIndex, Body);
		return;
	}
	// Movement wins over the emote (ADR-003): no emote while walking with keys, stick or joystick...
	if (bMoveInputHeld)
	{
		UE_LOG(LogPTGameplay, Verbose, TEXT("%s: emote ignored while move input is held"), *GetName());
		return;
	}
	// ...but pressing it stops a click-to-move: the player means "stop and emote".
	if (ClickToMove)
	{
		ClickToMove->Cancel();
	}
	ServerRequestEmote(EmoteIndex, Body);
}

void APTPlayerController::ServerRequestEmote_Implementation(uint8 EmoteIndex, EPTEmoteBody Body)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Emote;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}

	// No trainer (e.g. between death and respawn) or no creature out (just recalled) is an honest race: drop it quietly.
	const APTTrainerCharacter* Trainer = GetTrainerBody();
	UPTEmoteComponent* Emote = Trainer ? Trainer->GetEmote() : nullptr;
	if (Body == EPTEmoteBody::Creature)
	{
		// The player commands the emotes of its own active creature only (emotes.md §2).
		const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
		const APTCreatureCharacter* Partner = Trainer && PS ? PS->GetActivePartner() : nullptr;
		Emote = Partner ? Partner->GetEmote() : nullptr;
	}
	else if (Body != EPTEmoteBody::Trainer)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("emote body %d does not exist"), static_cast<int32>(Body)));
		return;
	}
	if (!Emote)
	{
		UE_LOG(LogPTGameplay, Verbose, TEXT("%s: emote dropped, no body"), *GetName());
		return;
	}

	switch (Emote->ServerStartEmote(EmoteIndex))
	{
	case EPTEmoteStartResult::Started:
		break;
	case EPTEmoteStartResult::InvalidEmote:
		RpcGuard->Reject(Action, *FString::Printf(TEXT("emote index %d does not exist"), EmoteIndex));
		break;
	case EPTEmoteStartResult::NotAllowedNow:
		UE_LOG(LogPTGameplay, Verbose, TEXT("%s: emote %d not allowed now"), *GetName(), EmoteIndex);
		break;
	}
}

// --- Interaction (Vol. 1 ch. 13, ADR-008) ---

void APTPlayerController::CreateInteractionWidget()
{
	if (InteractionWidgetClass.IsNull())
	{
		return;
	}
	TWeakObjectPtr<ThisClass> WeakThis(this);
	UAssetManager::GetStreamableManager().RequestAsyncLoad(InteractionWidgetClass.ToSoftObjectPath(), [WeakThis]()
	{
		ThisClass* Self = WeakThis.Get();
		if (!Self || Self->InteractionWidget)
		{
			return;
		}
		UClass* WidgetClass = Self->InteractionWidgetClass.Get();
		Self->InteractionWidget = WidgetClass ? CreateWidget<UUserWidget>(Self, WidgetClass) : nullptr;
		if (!Self->InteractionWidget)
		{
			UE_LOG(LogPTGameplay, Warning, TEXT("%s: interaction HUD %s could not be created"), *Self->GetName(), *Self->InteractionWidgetClass.ToString());
			return;
		}
		// Above the touch controls (0), below the pick screen (10).
		Self->InteractionWidget->AddToViewport(1);
		Self->RegisterHudWidget(Self->InteractionWidget);
		UE_LOG(LogPTGameplay, Log, TEXT("%s: interaction HUD %s created"), *Self->GetName(), *GetNameSafe(WidgetClass));
	});
}

FString APTPlayerController::FindPlayerUnderCursor() const
{
	FHitResult Hit;
	if (!bShowMouseCursor || !GetHitResultUnderCursor(ECC_Pawn, false, Hit))
	{
		return FString();
	}
	const APawn* Other = Cast<APTTrainerCharacter>(Hit.GetActor());
	const APlayerState* OtherState = Other ? Other->GetPlayerState() : nullptr;
	return OtherState && Other != GetPawn() && !UPTCombatLibrary::IsDead(Other) ? OtherState->GetPlayerName() : FString();
}

void APTPlayerController::HandleInteract()
{
	if (!Focus || UPTCombatLibrary::IsDead(GetPawn()))
	{
		return;
	}
	// Third person: the right button also turns the camera, so its click is answered on the release, if it did not drag.
	if (const APTTrainerCharacter* Trainer = GetTrainerBody(); Trainer && Trainer->IsThirdPersonCamera() && !bPointerInteractReplay
		&& IsInputKeyDown(GetPointerInteractKey()))
	{
		bPointerInteractPending = true;
		PointerInteractDrag = 0.f;
		PointerInteractAt = GetWorld()->GetTimeSeconds();
		return;
	}
	// Ctrl + the click on another player: the player menu (friend, group, trade, message; the owner, 18/10).
	if (IsInputKeyDown(EKeys::LeftControl) || IsInputKeyDown(EKeys::RightControl))
	{
		if (const FString Name = FindPlayerUnderCursor(); !Name.IsEmpty())
		{
			float MouseX = 0.f;
			float MouseY = 0.f;
			GetMousePosition(MouseX, MouseY);
			OnPlayerMenuWanted.Broadcast(Name, FVector2D(MouseX, MouseY));
			return;
		}
	}
	// Tibia habit (the user's night block 3): RMB (or E) on a hostile creature under the cursor selects it and, with a
	// partner out, commands its Skill 1 at it. Signs, chests and NPCs under the cursor still interact (below).
	if (const IPTFocusCandidate* Hostile = Cast<IPTFocusCandidate>(Focus->GetHovered(EPTFocusChannel::Target)))
	{
		TargetSelection->RequestSelect(Hostile->GetFocusActor(), /*bProvoke*/ true);
		const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
		if (PS && PS->GetActiveInstanceId().IsValid())
		{
			HandleSkill(0); // reliable RPCs keep their order: the server sees the selection first
		}
		return;
	}
	// The loot window is open: the same button takes the marked lines, or everything when none is marked.
	if (bLootOfferOpen)
	{
		RequestTakeLoot(/*bAll*/ !LootOffer.AnyMarked());
		return;
	}
	// On the gamepad an open list panel (the bag, the moves) has the pad: the button uses its line.
	if (const FPTUiListHandler* List = IsUsingGamepad() ? GetUiList() : nullptr)
	{
		if (List->Activate)
		{
			List->Activate();
		}
		return;
	}
	// With the mouse, what is under the cursor comes first (E or RMB on it); otherwise the focused one.
	UPTInteractableComponent* Target = Cast<UPTInteractableComponent>(Focus->GetHovered(EPTFocusChannel::Interact));
	if (!Target)
	{
		Target = Focus->GetFocus<UPTInteractableComponent>(EPTFocusChannel::Interact);
	}
	// Nothing to use: the contextual action is the ride (controles.md: D-pad Left "mount"). Not from the right mouse
	// button, which clicks the world (a stray click must not mount).
	if (!Target && !bPointerInteractReplay && !IsInputKeyDown(GetPointerInteractKey()))
	{
		ServerMount();
		return;
	}
	InteractOrWalk(Target);
}

void APTPlayerController::HandleSwitchTarget(const FInputActionValue& Value)
{
	// A combat button (ADR-013, decided 2026-10-02): it cycles creatures only, and selects. Signs, chests and NPCs are
	// chosen by facing them (the focus picks what is in front) and used with IA_Interact.
	if (bEmoteWheelOpen)
	{
		OnEmoteWheel.Broadcast(EPTEmoteWheelEvent::NextPage); // the wheel's other page (trainer / creature)
		return;
	}
	if (bLootOfferOpen)
	{
		// The gamepad's way through the loot window: up / down picks the line, left / right marks it.
		const FVector2D Axis = Value.Get<FVector2D>();
		if (FMath::Abs(Axis.Y) > FMath::Abs(Axis.X))
		{
			MoveLootHighlight(Axis.Y > 0.f ? -1 : 1);
		}
		else
		{
			ToggleLootMark(LootOffer.Highlight);
		}
		return;
	}
	if (const FPTUiListHandler* List = IsUsingGamepad() ? GetUiList() : nullptr)
	{
		const FVector2D Axis = Value.Get<FVector2D>();
		const bool bVertical = FMath::Abs(Axis.Y) > FMath::Abs(Axis.X);
		if (bVertical && List->Move)
		{
			List->Move(Axis.Y > 0.f ? -1 : 1);
		}
		else if (!bVertical && List->Side)
		{
			List->Side(Axis.X > 0.f ? 1 : -1);
		}
		return;
	}
	if (!Focus)
	{
		return;
	}
	Focus->CycleFocus(EPTFocusChannel::Target);
	if (const IPTFocusCandidate* Candidate = Focus->GetFocus<IPTFocusCandidate>(EPTFocusChannel::Target))
	{
		TargetSelection->RequestSelect(Candidate->GetFocusActor(), /*bProvoke*/ true);
	}
}

void APTPlayerController::InteractOrWalk(UPTInteractableComponent* Interactable)
{
	const APawn* ControlledPawn = GetPawn();
	PendingInteract.Reset();
	if (!Interactable || !ControlledPawn || UPTCombatLibrary::IsDead(ControlledPawn))
	{
		return;
	}
	const float Range = Interactable->GetEffectiveRange();
	if (FVector::Dist(ControlledPawn->GetActorLocation(), Interactable->GetComponentLocation()) <= Range)
	{
		RequestInteract(Interactable);
		return;
	}

	// Out of range (only reachable with the mouse: focus never picks something out of range). Walk there first.
	// MoveToActor measures to the actor, so take off how far the interaction point sits from it.
	AActor* TargetActor = Interactable->GetOwner();
	if (!ClickToMove || !TargetActor)
	{
		return;
	}
	const float PointOffset = FVector::Dist2D(TargetActor->GetActorLocation(), Interactable->GetComponentLocation());
	const float WalkRange = FMath::Max(Range * GetDefault<UPTInteractionSettings>()->ClickWalkRangeFactor - PointOffset, 0.f);
	if (ClickToMove->MoveToActor(TargetActor, WalkRange))
	{
		PendingInteract = Interactable;
	}
}

void APTPlayerController::HandleActorGoalReached(AActor* Target)
{
	UPTInteractableComponent* Interactable = PendingInteract.Get();
	PendingInteract.Reset();
	const APawn* ControlledPawn = GetPawn();
	if (!Interactable || !ControlledPawn || Interactable->GetOwner() != Target)
	{
		return;
	}
	if (FVector::Dist(ControlledPawn->GetActorLocation(), Interactable->GetComponentLocation()) <= Interactable->GetEffectiveRange())
	{
		RequestInteract(Interactable);
	}
}

void APTPlayerController::RequestInteract(UPTInteractableComponent* Interactable)
{
	if (ClickToMove)
	{
		ClickToMove->Cancel();
	}
	ServerInteract(Interactable);
}

void APTPlayerController::ServerInteract_Implementation(UPTInteractableComponent* Interactable)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Interact;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}

	// Gather the facts from the server's own state; nothing from the client but which component it means.
	const APawn* ControlledPawn = GetPawn();
	FPTInteractRequest Request;
	Request.bTargetExists = IsValid(Interactable) && IsValid(Interactable->GetOwner());
	Request.bHasPawn = ControlledPawn != nullptr;
	Request.bTrainerDead = ControlledPawn && UPTCombatLibrary::IsDead(ControlledPawn);
	if (Request.bTargetExists)
	{
		Request.bHasHandler = Interactable->GetHandler() != nullptr;
		Request.bEnabled = Interactable->IsEnabled();
		Request.Range = Interactable->GetEffectiveRange();
		Request.Tolerance = GetDefault<UPTInteractionSettings>()->ServerRangeTolerance;
		Request.bNeedsLineOfSight = Interactable->NeedsLineOfSight();
		if (ControlledPawn)
		{
			Request.Distance = FVector::Dist(ControlledPawn->GetActorLocation(), Interactable->GetComponentLocation());
			// Only trace when everything cheaper has passed.
			if (Request.bNeedsLineOfSight && Request.Distance <= Request.Range + Request.Tolerance)
			{
				Request.bHasLineOfSight = PTInteraction::HasLineOfSight(GetWorld(), ControlledPawn->GetPawnViewLocation(),
					Interactable->GetComponentLocation(), ControlledPawn, Interactable->GetOwner());
			}
		}
	}

	const FString Target = Request.bTargetExists ? GetNameSafe(Interactable->GetOwner()) : FString(TEXT("(none)"));
	switch (PTInteraction::CheckRequest(Request))
	{
	case EPTInteractCheck::Ok:
		break;
	case EPTInteractCheck::DropNoTarget:
	case EPTInteractCheck::DropNoPawn:
	case EPTInteractCheck::DropDead:
		UE_LOG(LogPTGameplay, Verbose, TEXT("%s: interaction with %s dropped (no target, no body or dead)"), *GetName(), *Target);
		return;
	case EPTInteractCheck::InvalidNotInteractable:
		RpcGuard->Reject(Action, *FString::Printf(TEXT("%s has no interaction handler"), *Target));
		return;
	case EPTInteractCheck::InvalidDisabled:
		RpcGuard->Reject(Action, *FString::Printf(TEXT("%s is disabled"), *Target));
		return;
	case EPTInteractCheck::InvalidOutOfRange:
		RpcGuard->Reject(Action, *FString::Printf(TEXT("%s out of range: %.0f cm > %.0f cm"), *Target, Request.Distance, Request.Range + Request.Tolerance));
		return;
	case EPTInteractCheck::BlockedLineOfSight:
		UE_LOG(LogPTGameplay, Log, TEXT("%s: interaction with %s dropped, no line of sight"), *GetName(), *Target);
		return;
	}

	const EPTInteractionOutcome Outcome = Interactable->GetHandler()->ServerInteract(*this, *Interactable);
	ClientInteractionResult(Interactable, Outcome);
}

void APTPlayerController::ClientInteractionResult_Implementation(UPTInteractableComponent* Interactable, EPTInteractionOutcome Outcome)
{
	if (!Interactable)
	{
		return;
	}
	FText Message;
	if (IPTInteractionHandler* Handler = Interactable->GetHandler())
	{
		Handler->OnInteractionConfirmed(*this, *Interactable, Outcome);
		Message = Handler->GetResultMessage(*Interactable, Outcome);
	}
	OnInteractionResult.Broadcast(Interactable, Outcome, Message);
	// What is valid may have changed (an opened chest drops out of focus).
	if (Focus)
	{
		Focus->RefreshNow();
	}
}

void APTPlayerController::PTTestInteractFarthest()
{
#if !UE_BUILD_SHIPPING
	const APawn* ControlledPawn = GetPawn();
	UPTFocusSubsystem* Registry = UWorld::GetSubsystem<UPTFocusSubsystem>(GetWorld());
	if (!ControlledPawn || !Registry)
	{
		return;
	}
	UPTInteractableComponent* Farthest = nullptr;
	double FarthestDistSq = -1.0;
	for (IPTFocusCandidate* Candidate : Registry->GetCandidates(EPTFocusChannel::Interact))
	{
		const double DistSq = FVector::DistSquared(ControlledPawn->GetActorLocation(), Candidate->GetFocusLocation());
		if (DistSq > FarthestDistSq)
		{
			FarthestDistSq = DistSq;
			Farthest = Cast<UPTInteractableComponent>(Candidate);
		}
	}
	if (Farthest)
	{
		UE_LOG(LogPTGameplay, Log, TEXT("%s: test request for %s, %.0f cm away, skipping client checks"), *GetName(),
			*GetNameSafe(Farthest->GetOwner()), FMath::Sqrt(FarthestDistSq));
		ServerInteract(Farthest);
	}
#endif
}

void APTPlayerController::PTSetTrainerLevel(int32 Level)
{
	ServerDebugSetTrainerLevel(Level);
}

bool APTPlayerController::CheckDebugPermission(const FGameplayTag& Action)
{
	if (PTStaff::HasPermission(this, EPTStaffPermission::DebugCommands))
	{
		return true;
	}
	// The client has no debug UI without the role, so an honest client never sends this.
	RpcGuard->Reject(Action, TEXT("no staff permission for debug commands"));
	return false;
}

void APTPlayerController::ServerDebugSetTrainerLevel_Implementation(int32 Level)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_SetTrainerLevel;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (!PS)
	{
		return;
	}
	PTStaff::LogCommand(this, TEXT("SetTrainerLevel"), FString::FromInt(Level));
	PS->SetTrainerLevel(Level);
}

void APTPlayerController::PTDamageSelf(float Power, const FString& Type, int32 bSpecial)
{
	ServerDebugDamage(Power, FName(*Type), bSpecial != 0);
}

void APTPlayerController::PTHeal()
{
	ServerDebugHeal();
}

void APTPlayerController::PTBuff(const FString& Attribute, float Multiplier, float Seconds)
{
	ServerDebugBuff(FName(*Attribute), Multiplier, Seconds);
}

UAbilitySystemComponent* APTPlayerController::GetTrainerAbilitySystem() const
{
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	return PS ? PS->GetAbilitySystemComponent() : nullptr;
}

void APTPlayerController::ServerDebugDamage_Implementation(float Power, FName Type, bool bSpecial)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_Damage;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	if (!FMath::IsFinite(Power) || Power <= 0.f || Power > Settings->DebugMaxPower)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("power %.1f outside (0, %.0f]"), Power, Settings->DebugMaxPower));
		return;
	}
	const FGameplayTag TypeTag = FGameplayTag::RequestGameplayTag(FName(*FString::Printf(TEXT("Type.%s"), *Type.ToString())), /*ErrorIfNotFound*/ false);
	if (!PTTags::GetAllTypeTags().Contains(TypeTag))
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("'%s' is not a type"), *Type.ToString()));
		return;
	}
	UAbilitySystemComponent* ASC = GetTrainerAbilitySystem();
	if (!ASC || UPTCombatLibrary::IsDead(GetPawn()))
	{
		return; // no body, or already dead: an honest race
	}

	PTStaff::LogCommand(this, TEXT("DamageSelf"), FString::Printf(TEXT("%.0f %s%s"), Power, *Type.ToString(), bSpecial ? TEXT(" special") : TEXT("")));

	// World damage (ADR-006): no attacker, so it never rolls accuracy and always hits for its Power (x type, x variance).
	const FGameplayEffectSpecHandle Spec = PTCombat::MakeWorldDamageSpec(*ASC, Power, TypeTag, bSpecial);
	if (Spec.IsValid())
	{
		ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	}
}

void APTPlayerController::ServerDebugHeal_Implementation()
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_Heal;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	UAbilitySystemComponent* ASC = GetTrainerAbilitySystem();
	if (!ASC || UPTCombatLibrary::IsDead(GetPawn()))
	{
		return; // healing never revives: dead trainers wait for the respawn
	}
	PTStaff::LogCommand(this, TEXT("Heal"), FString());
	PTCombat::RestoreVitals(*ASC);
}

void APTPlayerController::ServerDebugBuff_Implementation(FName Attribute, float Multiplier, float Seconds)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_Buff;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	const TArray<FGameplayAttribute>& Buffable = UPTGE_Debug_Buff::GetBuffableAttributes();
	const FGameplayAttribute* Chosen = Buffable.FindByPredicate([Attribute](const FGameplayAttribute& Candidate)
	{
		return FName(Candidate.GetName()) == Attribute;
	});
	if (!Chosen)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("'%s' can't be buffed"), *Attribute.ToString()));
		return;
	}
	if (!FMath::IsFinite(Multiplier) || Multiplier <= 0.f || Multiplier > Settings->DebugMaxBuffMultiplier
		|| !FMath::IsFinite(Seconds) || Seconds <= 0.f || Seconds > Settings->DebugMaxBuffSeconds)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("multiplier %.2f or seconds %.1f out of range"), Multiplier, Seconds));
		return;
	}
	UAbilitySystemComponent* ASC = GetTrainerAbilitySystem();
	if (!ASC)
	{
		return;
	}

	PTStaff::LogCommand(this, TEXT("Buff"), FString::Printf(TEXT("%s x%.2f %.1fs"), *Attribute.ToString(), Multiplier, Seconds));
	const FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(UPTGE_Debug_Buff::StaticClass(), 1.f, ASC->MakeEffectContext());
	if (!Spec.IsValid())
	{
		return;
	}
	for (const FGameplayAttribute& Candidate : Buffable)
	{
		Spec.Data->SetSetByCallerMagnitude(FName(Candidate.GetName()), Candidate == *Chosen ? Multiplier : 1.f);
	}
	Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Duration, Seconds);
	ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
}

void APTPlayerController::PTDye(const FString& Region, int32 PaletteIndex)
{
	ServerDebugDye(FName(*Region), PaletteIndex);
}

void APTPlayerController::PTWear(int32 OutfitId)
{
	ServerDebugOutfit(OutfitId, true);
}

void APTPlayerController::PTUnwear(int32 OutfitId)
{
	ServerDebugOutfit(OutfitId, false);
}

void APTPlayerController::PTSetBody(int32 BodyId)
{
	ServerDebugBody(BodyId);
}

void APTPlayerController::PTLook(const FString& Layer, int32 LookId)
{
	ServerDebugLook(FName(*Layer), LookId);
}

bool APTPlayerController::ApplyDebugAppearance(const FGameplayTag& Action, const FPTAppearance& Requested, const TCHAR* Command, const FString& Arguments)
{
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (!PS)
	{
		return false;
	}
	FString Reason;
	switch (PS->TryApplyAppearance(Requested, EPTAppearanceChangeSource::Staff, Reason))
	{
	case EPTAppearanceResult::Applied:
		PTStaff::LogCommand(this, Command, Arguments);
		return true;
	case EPTAppearanceResult::Unavailable:
		UE_LOG(LogPTGameplay, Warning, TEXT("%s: %s unavailable: %s"), *GetName(), Command, *Reason);
		return false;
	default:
		RpcGuard->Reject(Action, *Reason);
		return false;
	}
}

void APTPlayerController::ServerDebugDye_Implementation(FName Region, int32 PaletteIndex)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_Dye;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (!PS)
	{
		return;
	}
	if (PaletteIndex < 0 || PaletteIndex > MAX_uint8)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("palette index %d out of range"), PaletteIndex));
		return;
	}
	FPTAppearance Requested = PS->GetAppearance();
	if (Region == TEXT("Skin"))
	{
		Requested.SkinTone = static_cast<uint8>(PaletteIndex);
	}
	else
	{
		const int64 RegionValue = StaticEnum<EPTAppearanceRegion>()->GetValueByName(Region);
		if (RegionValue == INDEX_NONE || RegionValue >= FPTAppearance::NumRegions)
		{
			RpcGuard->Reject(Action, *FString::Printf(TEXT("'%s' is not a region (Head, Body, Legs, Feet, Skin)"), *Region.ToString()));
			return;
		}
		Requested.Dye[RegionValue] = static_cast<uint8>(PaletteIndex);
	}
	// Palette bounds are checked by the appearance rules (Invalid if outside).
	ApplyDebugAppearance(Action, Requested, TEXT("Dye"), FString::Printf(TEXT("%s %d"), *Region.ToString(), PaletteIndex));
}

void APTPlayerController::ServerDebugOutfit_Implementation(int32 OutfitId, bool bWear)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_Outfit;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog();
	if (!PS || !Catalog)
	{
		return;
	}
	const UPTOutfitDefinition* Outfit = (OutfitId > 0 && OutfitId <= MAX_uint16) ? Catalog->FindOutfit(static_cast<uint16>(OutfitId)) : nullptr;
	if (!Outfit)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("outfit %d does not exist"), OutfitId));
		return;
	}
	FPTAppearance Requested = PS->GetAppearance();
	const bool bChanged = bWear ? PTAppearance::Wear(Requested, *Outfit, *Catalog) : PTAppearance::Unwear(Requested, Outfit->OutfitId);
	if (!bChanged)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("outfit %d can't be %s"), OutfitId, bWear ? TEXT("worn") : TEXT("taken off (not worn)")));
		return;
	}
	ApplyDebugAppearance(Action, Requested, bWear ? TEXT("Wear") : TEXT("Unwear"), FString::FromInt(OutfitId));
}

void APTPlayerController::ServerDebugBody_Implementation(int32 BodyId)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_Body;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog();
	if (!PS || !Catalog)
	{
		return;
	}
	if (BodyId <= 0 || BodyId > MAX_uint8 || !Catalog->FindBody(static_cast<uint8>(BodyId)))
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("body %d does not exist"), BodyId));
		return;
	}
	ApplyDebugAppearance(Action, PTAppearance::WithBody(PS->GetAppearance(), static_cast<uint8>(BodyId), *Catalog, GetDefault<UPTAppearanceSettings>()->GetBodyParts()), TEXT("SetBody"), FString::FromInt(BodyId));
}

void APTPlayerController::PTSetPart(const FString& Type, int32 PartId)
{
	EPTBodyPart Part = EPTBodyPart::Hair;
	if (PTBodyParts::ParseType(Type, Part))
	{
		ServerDebugPart(0, static_cast<uint8>(Part), static_cast<uint8>(FMath::Clamp(PartId, 0, 255)));
	}
}

void APTPlayerController::PTSetPartColor(const FString& Which, int32 Index)
{
	ServerDebugPart(1, Which.Equals(TEXT("Eyes"), ESearchCase::IgnoreCase) ? 1 : 0, static_cast<uint8>(FMath::Clamp(Index, 0, 255)));
}

void APTPlayerController::PTSetSlider(int32 Slider, int32 Value)
{
	ServerDebugPart(2, static_cast<uint8>(FMath::Clamp(Slider, 0, 255)), static_cast<uint8>(FMath::Clamp(Value, 0, 255)));
}

void APTPlayerController::ServerDebugPart_Implementation(uint8 Field, uint8 Index, uint8 Value)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_Part;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (!PS)
	{
		return;
	}
	FPTAppearance Wanted = PS->GetAppearance();
	const bool bKnown = (Field == 0 && Index < static_cast<uint8>(EPTBodyPart::Count)) || (Field == 1 && Index <= 1) || (Field == 2 && Index < UE_ARRAY_COUNT(Wanted.Sliders));
	if (!bKnown)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("field %d index %d is not a part, a colour or a slider"), Field, Index));
		return;
	}
	if (Field == 0)
	{
		Wanted.Parts[Index] = Value;
	}
	else if (Field == 1)
	{
		(Index == 0 ? Wanted.HairColor : Wanted.EyeColor) = Value;
	}
	else
	{
		Wanted.Sliders[Index] = Value;
	}
	// The same door as every change of look: TryApplyAppearance validates the part against the catalog.
	ApplyDebugAppearance(Action, Wanted, TEXT("SetPart"), FString::Printf(TEXT("%d %d %d"), Field, Index, Value));
}

void APTPlayerController::ServerDebugLook_Implementation(FName Layer, int32 LookId)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_Look;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog();
	const APTTrainerCharacter* Trainer = GetTrainerBody();
	UPTAppearanceComponent* Appearance = Trainer ? Trainer->GetAppearance() : nullptr;
	if (!Catalog || !Appearance)
	{
		return; // no body right now: an honest race
	}
	const int64 LayerValue = StaticEnum<EPTAppearanceLayer>()->GetValueByName(Layer);
	const EPTAppearanceLayer TargetLayer = static_cast<EPTAppearanceLayer>(LayerValue);
	if (LayerValue == INDEX_NONE || (TargetLayer != EPTAppearanceLayer::Transform && TargetLayer != EPTAppearanceLayer::Zone))
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("'%s' is not a look layer (Transform, Zone)"), *Layer.ToString()));
		return;
	}
	if (LookId != 0)
	{
		const UPTLookDefinition* Look = (LookId > 0 && LookId <= MAX_uint16) ? Catalog->FindLook(static_cast<uint16>(LookId)) : nullptr;
		if (!Look || Look->AllowedLayer != TargetLayer)
		{
			RpcGuard->Reject(Action, *FString::Printf(TEXT("look %d does not exist or isn't a %s look"), LookId, *Layer.ToString()));
			return;
		}
	}
	PTStaff::LogCommand(this, TEXT("Look"), FString::Printf(TEXT("%s %d"), *Layer.ToString(), LookId));
	Appearance->ServerSetLayerLook(TargetLayer, static_cast<uint16>(LookId));
}

void APTPlayerController::PTGiveCreature(int32 SpeciesId, int32 PotentialTier, int32 Shiny)
{
	ServerDebugGiveCreature(SpeciesId, PotentialTier, Shiny != 0);
}

FString APTPlayerController::DescribeTeamHeader(const FString& PlayerName, int32 Creatures)
{
	return FString::Printf(TEXT("Team of %s: %d creature(s)"), *PlayerName, Creatures);
}

void APTPlayerController::PTLogin()
{
	OnLoginScreenRequested.Broadcast();
}

void APTPlayerController::PTMount()
{
	ServerMount();
}

void APTPlayerController::PTSendOut(int32 TeamSlot)
{
	if (TeamSlot > 0)
	{
		RequestSwapPartner(TeamSlot - 1);
		return;
	}
	ServerTogglePartner();
}

void APTPlayerController::PTThirdPerson(int32 On)
{
	if (APTTrainerCharacter* Trainer = GetTrainerBody())
	{
		Trainer->SetThirdPersonCamera(On != 0);
	}
}

void APTPlayerController::HandleToggleCamera()
{
	if (APTTrainerCharacter* Trainer = GetTrainerBody(); Trainer && !IsWorldInputBlocked())
	{
		Trainer->SetThirdPersonCamera(!Trainer->IsThirdPersonCamera());
	}
}

void APTPlayerController::HandleDirectControl()
{
	if (!IsWorldInputBlocked())
	{
		ServerSetDirectControl(GetSteeredCreature() == nullptr);
	}
}

void APTPlayerController::ServerSetDirectControl_Implementation(bool bOn)
{
	const FGameplayTag Action = PTNetTags::Net_Action_DirectControl;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	const UPTDungeonSubsystem* Dungeons = UPTDungeonSubsystem::Get(this);
	if (Dungeons && Dungeons->IsRunning(this))
	{
		return; // inside a dungeon the player is always its creature
	}
	SetDirectControl(bOn); // nobody able to come out is told by the release itself
}

FKey APTPlayerController::GetPointerInteractKey() const
{
	FKey PointerInteract = EKeys::RightMouseButton;
	if (KeyboardContext && InputConfig && InputConfig->KeyboardMouseContext)
	{
		const auto& Defaults = InputConfig->KeyboardMouseContext->GetMappings();
		for (int32 Index = 0; Index < Defaults.Num(); ++Index)
		{
			if (Defaults[Index].Key == EKeys::RightMouseButton)
			{
				PointerInteract = KeyboardContext->GetMapping(Index).Key;
				break;
			}
		}
	}
	return PointerInteract;
}

void APTPlayerController::UpdateCameraTurn()
{
	APTTrainerCharacter* Trainer = GetTrainerBody();
	if (!Trainer || !Trainer->IsThirdPersonCamera())
	{
		bPointerInteractPending = false;
		return;
	}
	const bool bPointerDown = IsInputKeyDown(GetPointerInteractKey());
	if (bPointerDown || IsInputKeyDown(EKeys::MiddleMouseButton))
	{
		float DeltaX = 0.f, DeltaY = 0.f;
		GetInputMouseDelta(DeltaX, DeltaY);
		Trainer->TurnThirdPersonCamera(DeltaX * Trainer->GetThirdPersonTurnRate(), DeltaY * Trainer->GetThirdPersonTurnRate());
		if (bPointerInteractPending)
		{
			PointerInteractDrag += FMath::Abs(DeltaX) + FMath::Abs(DeltaY);
		}
	}
	if (bPointerInteractPending && !bPointerDown)
	{
		bPointerInteractPending = false;
		if (Trainer->IsThirdPersonClick(PointerInteractDrag, GetWorld()->GetTimeSeconds() - PointerInteractAt))
		{
			TGuardValue<bool> Replay(bPointerInteractReplay, true);
			HandleInteract();
		}
	}
}

void APTPlayerController::PTListTeam()
{
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	if (!Team)
	{
		return;
	}
	// With several clients in one editor the console may answer for another window: the line says whose team it is.
	UE_LOG(LogPTGameplay, Display, TEXT("%s"), *DescribeTeamHeader(PS->GetPlayerName(), Team->Num()));
	for (const FPTCreatureInstance& Record : Team->GetRecords())
	{
		UE_LOG(LogPTGameplay, Display, TEXT("  %s, HP %.0f, MP %.0f, moves %d %d"), *Record.Describe(), Record.CurrentHP, Record.CurrentMP,
			Record.EquippedMoves[0], Record.EquippedMoves[1]);
	}
}

void APTPlayerController::ServerDebugGiveCreature_Implementation(int32 SpeciesId, int32 PotentialTier, bool bShiny)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_GiveCreature;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	if (PotentialTier < 0 || PotentialTier >= static_cast<int32>(EPTPotentialTier::Count))
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("potential tier %d outside 0..%d"), PotentialTier, static_cast<int32>(EPTPotentialTier::Count) - 1));
		return;
	}
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	if (!Catalog || !Team)
	{
		return;
	}
	if (!Catalog->HasSpecies(SpeciesId))
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("species %d does not exist"), SpeciesId));
		return;
	}
	if (Team->Num() >= GetDefault<UPTCreatureSettings>()->MaxTeamSize)
	{
		RpcGuard->Reject(Action, TEXT("the team is full"));
		return;
	}
	PTStaff::LogCommand(this, TEXT("GiveCreature"), FString::Printf(TEXT("%d %d%s"), SpeciesId, PotentialTier, bShiny ? TEXT(" shiny") : TEXT("")));

	// The record needs the species' moves and base numbers: load it (asynchronously), then build and add the record.
	Catalog->RequestSpecies({ SpeciesId }, [WeakThis = TWeakObjectPtr<ThisClass>(this), SpeciesId, PotentialTier, bShiny]()
	{
		ThisClass* Self = WeakThis.Get();
		UPTCreatureDataSubsystem* LoadedCatalog = Self ? UPTCreatureDataSubsystem::Get(Self) : nullptr;
		const UPTSpeciesData* Species = LoadedCatalog ? LoadedCatalog->FindLoadedSpecies(SpeciesId) : nullptr;
		const APTPlayerState* State = Self ? Self->GetPlayerState<APTPlayerState>() : nullptr;
		UPTCreatureTeamComponent* TargetTeam = State ? State->GetCreatureTeam() : nullptr;
		if (!Species || !TargetTeam)
		{
			return;
		}
		FPTCreatureInstance Record = PTCreatureStats::MakeNewRecord(*Species, static_cast<EPTPotentialTier>(PotentialTier), EPTCreatureOrigin::Debug);
		Record.bShiny = bShiny;

		const EPTTeamAddResult Result = TargetTeam->AddCreature(Record);
		UE_LOG(LogPTGameplay, Log, TEXT("%s: GiveCreature %s -> %s"), *Self->GetName(), *Record.Describe(),
			*StaticEnum<EPTTeamAddResult>()->GetNameStringByValue(static_cast<int64>(Result)));
	});
}

void APTPlayerController::HandleZoom(const FInputActionValue& Value)
{
	if (APTTrainerCharacter* Trainer = GetTrainerBody())
	{
		Trainer->AddZoomInput(Value.Get<float>());
	}
}

void APTPlayerController::LogPlaceholderAction(const FInputActionValue& Value, const UInputAction* Action)
{
	UE_LOG(LogPTGameplay, Log, TEXT("%s: input %s triggered (%s)"), *GetName(), *GetNameSafe(Action), *Value.ToString());
}

// --- Target selection (ADR-013) -------------------------------------------------------------------------------------

void APTPlayerController::HandleSelectClicked(AActor* Target)
{
	TargetSelection->RequestSelect(Target, /*bProvoke*/ true);
}

void APTPlayerController::SendSelectTarget(AActor* Target, bool bProvoke)
{
	ServerSelectTarget(Target, bProvoke);
}

void APTPlayerController::ServerSelectTarget_Implementation(AActor* Target, bool bProvoke)
{
	const FGameplayTag Action = PTNetTags::Net_Action_SelectTarget;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	if (!Target)
	{
		TargetSelection->ServerClear();
		return;
	}
	const EPTSelectCheck Check = TargetSelection->ServerTrySelect(Target);
	if (Check != EPTSelectCheck::Ok)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("%s: %s"), *GetNameSafe(Target), PTTargeting::LexToString(Check)));
		return;
	}
	// Picked on purpose to attack: a wild creature fights back at once (the partner if one is out, else the trainer).
	const APawn* Picked = Cast<APawn>(Target);
	if (APTWildAIController* Wild = bProvoke && Picked ? Cast<APTWildAIController>(Picked->GetController()) : nullptr)
	{
		Wild->Provoke(this);
	}
}

// --- Staff: wild creatures (M2 S4) ----------------------------------------------------------------------------------

void APTPlayerController::PTSpawnCreature(int32 SpeciesId, int32 Count, int32 Variant)
{
	ServerDebugSpawnCreature(SpeciesId, Count, static_cast<uint8>(FMath::Clamp(Variant, 0, 255)));
}

void APTPlayerController::PTDamageTarget(float Power, const FString& Type)
{
	ServerDebugDamageTarget(Power, FName(*Type));
}

void APTPlayerController::ServerDebugSpawnCreature_Implementation(int32 SpeciesId, int32 Count, uint8 Variant)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_SpawnCreature;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	if (!Catalog || !Catalog->HasSpecies(SpeciesId))
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("species %d does not exist"), SpeciesId));
		return;
	}
	if (Count < 1 || Count > Settings->DebugMaxSpawnCount)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("count %d outside 1..%d"), Count, Settings->DebugMaxSpawnCount));
		return;
	}
	if (!GetPawn() || Settings->WildCreatureClass.IsNull())
	{
		return;
	}
	if (Variant > static_cast<uint8>(EPTCreatureVariant::CaptainShadow) && Variant != static_cast<uint8>(EPTCreatureVariant::Ancient))
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("variant %d unknown"), Variant));
		return;
	}
	PTStaff::LogCommand(this, TEXT("SpawnCreature"), FString::Printf(TEXT("%d x%d variant %d"), SpeciesId, Count, Variant));
	// Asynchronous (rule 6): at once if the class is already in memory.
	UAssetManager::GetStreamableManager().RequestAsyncLoad(Settings->WildCreatureClass,
		FStreamableDelegate::CreateUObject(this, &ThisClass::SpawnDebugCreatures, SpeciesId, Count, Variant));
}

void APTPlayerController::SpawnDebugCreatures(int32 SpeciesId, int32 Count, uint8 Variant)
{
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	UClass* CreatureClass = Settings->WildCreatureClass.ResolveClass();
	const APawn* Trainer = GetPawn();
	if (!CreatureClass || !CreatureClass->IsChildOf<APTCreatureCharacter>() || !Trainer)
	{
		return;
	}
	const FVector Forward = Trainer->GetActorForwardVector().GetSafeNormal2D();
	const FVector Side = FVector::CrossProduct(FVector::UpVector, Forward);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		// In a row in front of the trainer, facing it.
		const float Offset = (Index - (Count - 1) * 0.5f) * 150.f;
		FVector Location = Trainer->GetActorLocation() + Forward * Settings->DebugSpawnDistance + Side * Offset;
		// Never on top of a creature that is already there (a second command): step around the trainer until the spot is free.
		// Wild ones only: a partner walks out of the way, and counting it would split a group spawned together.
		TArray<FVector> Taken;
		for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It; ++It)
		{
			if (!It->IsPartner() && !UPTCombatLibrary::IsDead(*It))
			{
				Taken.Add(It->GetActorLocation());
			}
		}
		Location = PTSpawn::FindFreeSpot(Location, Trainer->GetActorLocation(), Taken, 140.f);
		const FTransform Transform((-Forward).Rotation(), Location);
		APTCreatureCharacter* Creature = GetWorld()->SpawnActorDeferred<APTCreatureCharacter>(CreatureClass, Transform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (Creature)
		{
			Creature->SetWildSpecies(SpeciesId, static_cast<EPTCreatureVariant>(Variant), bDebugSpawnShiny);
			Creature->FinishSpawning(Transform);
			UE_LOG(LogPTGameplay, Log, TEXT("%s: spawned wild species %d as %s"), *GetNameSafe(PlayerState), SpeciesId, *Creature->GetName());
		}
	}
}

void APTPlayerController::ServerDebugDamageTarget_Implementation(float Power, FName Type)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_DamageTarget;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	if (!FMath::IsFinite(Power) || Power <= 0.f || Power > Settings->DebugMaxPower)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("power %.1f outside (0, %.0f]"), Power, Settings->DebugMaxPower));
		return;
	}
	const FGameplayTag TypeTag = FGameplayTag::RequestGameplayTag(FName(*FString::Printf(TEXT("Type.%s"), *Type.ToString())), /*ErrorIfNotFound*/ false);
	if (!PTTags::GetAllTypeTags().Contains(TypeTag))
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("'%s' is not a type"), *Type.ToString()));
		return;
	}
	AActor* Target = TargetSelection->GetSelected();
	const IAbilitySystemInterface* Body = Cast<IAbilitySystemInterface>(Target);
	UAbilitySystemComponent* ASC = Body ? Body->GetAbilitySystemComponent() : nullptr;
	if (!ASC || UPTCombatLibrary::IsDead(Target))
	{
		RpcGuard->Reject(Action, TEXT("no living selected target"));
		return;
	}

	PTStaff::LogCommand(this, TEXT("DamageTarget"), FString::Printf(TEXT("%s %.0f %s"), *Target->GetName(), Power, *Type.ToString()));
	// World damage (ADR-006): no attacker, never rolls accuracy. Staff test damage, not an attack: the trainer never
	// attacks (combate.md §7). It still counts as this staff player's share of the kill credit (F10), recorded before
	// the hit so a last hit counts too: a staff tool to try what shares decide (an Ancient's helpers).
	if (UPTKillCreditSubsystem* Credit = GetWorld()->GetSubsystem<UPTKillCreditSubsystem>(); Credit && GetPawn())
	{
		Credit->Record(Target, GetPawn(), Power);
	}
	const FGameplayEffectSpecHandle Spec = PTCombat::MakeWorldDamageSpec(*ASC, Power, TypeTag, false);
	if (Spec.IsValid())
	{
		ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	}
}

// --- The partner (M2 S5) ----------------------------------------------------------------------------------------------

void APTPlayerController::HandleTogglePartner()
{
	// Gamepad (ADR-025): with the bar's cursor on another creature, the same button swaps to it.
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	const TArray<FPTCreatureInstance> Records = Team ? Team->GetRecords() : TArray<FPTCreatureInstance>();
	if (IsUsingGamepad() && Records.IsValidIndex(PartyCursor) && Records[PartyCursor].InstanceId != PS->GetActiveInstanceId())
	{
		RequestSwapPartner(PartyCursor);
		return;
	}
	ServerTogglePartner();
}

void APTPlayerController::HandlePartnerStay()
{
	// Steering the creature there is nobody to tell "stay": the same key, button and touch button is its dodge (masmorras.md).
	if (GetSteeredCreature())
	{
		ServerDodge();
		return;
	}
	ServerPartnerStay();
}

void APTPlayerController::ServerMount_Implementation()
{
	if (!RpcGuard->CheckRateLimit(PTNetTags::Net_Action_Mount))
	{
		return;
	}
	UPTMountComponent* Mount = GetPawn() ? GetPawn()->FindComponentByClass<UPTMountComponent>() : nullptr;
	if (!Mount)
	{
		RpcGuard->Reject(PTNetTags::Net_Action_Mount, TEXT("no trainer body"));
		return;
	}
	const bool bWasMounted = Mount->IsMounted();
	EPTPartnerNotice Notice = EPTPartnerNotice::OnFoot;
	switch (Mount->ServerToggle())
	{
	case EPTMountCheck::Ride: Notice = bWasMounted ? EPTPartnerNotice::OnFoot : EPTPartnerNotice::Riding; break;
	case EPTMountCheck::Fly: Notice = EPTPartnerNotice::Flying; break;
	case EPTMountCheck::NoCreature: Notice = EPTPartnerNotice::NeedRide; break;
	case EPTMountCheck::ForbiddenHere: Notice = EPTPartnerNotice::RideForbidden; break;
	default: Notice = EPTPartnerNotice::RideBusy; break;
	}
	ClientPartnerNotice(static_cast<uint8>(Notice));
}

void APTPlayerController::ServerPartnerStay_Implementation()
{
	if (!RpcGuard->CheckRateLimit(PTNetTags::Net_Action_PartnerStay))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const APTCreatureCharacter* Partner = PS ? PS->GetActivePartner() : nullptr;
	APTPartnerAIController* Brain = Partner == GetSteeredCreature() ? DirectControlBrain.Get() : (Partner ? Cast<APTPartnerAIController>(Partner->GetController()) : nullptr);
	if (!Brain || UPTCombatLibrary::IsDead(Partner))
	{
		ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::NoPartnerOut)); // an honest request: told, not counted
		return;
	}
	if (Brain->IsStaying())
	{
		Brain->ComeBack(TargetSelection->GetSelected());
	}
	else
	{
		Brain->SetStaying(true);
	}
	ClientPartnerNotice(static_cast<uint8>(Brain->IsStaying() ? EPTPartnerNotice::Staying : EPTPartnerNotice::Following));
}

void APTPlayerController::HandleTeamPrevious()
{
	StepPartyCursor(-1);
}

void APTPlayerController::HandleTeamNext()
{
	StepPartyCursor(1);
}

void APTPlayerController::StepPartyCursor(int32 Delta)
{
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	const TArray<FPTCreatureInstance> Records = Team ? Team->GetRecords() : TArray<FPTCreatureInstance>();
	if (Records.IsEmpty())
	{
		return;
	}
	// The first press starts from the creature that is out (or the first one).
	int32 From = PartyCursor;
	if (!Records.IsValidIndex(From))
	{
		From = FMath::Max(Records.IndexOfByPredicate([PS](const FPTCreatureInstance& Record) { return Record.InstanceId == PS->GetActiveInstanceId(); }), 0);
	}
	PartyCursor = ((From + Delta) % Records.Num() + Records.Num()) % Records.Num();
	OnPartyCursorChanged.Broadcast();
}

void APTPlayerController::ServerTogglePartner_Implementation()
{
	const FGameplayTag Action = PTNetTags::Net_Action_TogglePartner;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (PS && PTPartner::Recall(*PS))
	{
		return;
	}
	PTPartner::Release(*this, [WeakThis = TWeakObjectPtr<ThisClass>(this), Action](EPTReleaseCheck Check)
	{
		ThisClass* Self = WeakThis.Get();
		if (!Self || Check == EPTReleaseCheck::Ok)
		{
			return;
		}
		// An honest player can ask for these: it is told, nothing is counted against it.
		if (Check == EPTReleaseCheck::LevelTooLow || Check == EPTReleaseCheck::NoConsciousCreature)
		{
			Self->ClientPartnerNotice(static_cast<uint8>(Check == EPTReleaseCheck::LevelTooLow ? EPTPartnerNotice::LevelTooLow : EPTPartnerNotice::NoConsciousCreature));
			return;
		}
		Self->RpcGuard->Reject(Action, PTPartner::LexToString(Check));
	});
}

void APTPlayerController::PTDamagePartner(float Power, const FString& Type)
{
	ServerDebugDamagePartner(Power, FName(*Type));
}

void APTPlayerController::PTHealTeam()
{
	ServerDebugHealTeam();
}

void APTPlayerController::ServerDebugDamagePartner_Implementation(float Power, FName Type)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_DamagePartner;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	if (!FMath::IsFinite(Power) || Power <= 0.f || Power > Settings->DebugMaxPower)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("power %.1f outside (0, %.0f]"), Power, Settings->DebugMaxPower));
		return;
	}
	const FGameplayTag TypeTag = FGameplayTag::RequestGameplayTag(FName(*FString::Printf(TEXT("Type.%s"), *Type.ToString())), /*ErrorIfNotFound*/ false);
	if (!PTTags::GetAllTypeTags().Contains(TypeTag))
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("'%s' is not a type"), *Type.ToString()));
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	APTCreatureCharacter* Partner = PS ? PS->GetActivePartner() : nullptr;
	UAbilitySystemComponent* ASC = Partner ? Partner->GetAbilitySystemComponent() : nullptr;
	if (!ASC || UPTCombatLibrary::IsDead(Partner))
	{
		RpcGuard->Reject(Action, TEXT("no living partner"));
		return;
	}
	PTStaff::LogCommand(this, TEXT("DamagePartner"), FString::Printf(TEXT("%.0f %s"), Power, *Type.ToString()));
	const FGameplayEffectSpecHandle Spec = PTCombat::MakeWorldDamageSpec(*ASC, Power, TypeTag, false);
	if (Spec.IsValid())
	{
		ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	}
}

void APTPlayerController::ServerDebugHealTeam_Implementation()
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_HealTeam;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	PTStaff::LogCommand(this, TEXT("HealTeam"), FString());
	PTPartner::HealTeam(*this); // the same service as the test healer NPC
}

// --- Items (M3, ADR-021) ---------------------------------------------------------------------------------------------

void APTPlayerController::HandleBag()
{
	OnBagToggle.Broadcast();
}

void APTPlayerController::HandleMenu()
{
	if (IsAimingItem())
	{
		CancelItemAim(); // Esc puts the item away first
		return;
	}
	OpenPanels.RemoveAll([](const TPair<TWeakObjectPtr<const UObject>, FName>& Entry) { return !Entry.Key.IsValid(); });
	if (ShouldOpenMenu(OpenPanels.Num() > 0))
	{
		OnMenuRequested.Broadcast();
	}
	else
	{
		OnPanelShouldClose.Broadcast(OpenPanels.Last().Key.Get());
	}
}

void APTPlayerController::HandleMap()
{
	OnMapRequested.Broadcast();
}

void APTPlayerController::RequestMoveItem(const FGuid& InstanceId, const FPTItemLocation& Destination, int32 Count)
{
	ServerMoveItem(InstanceId, Destination, Count);
}

bool APTPlayerController::CanReachContainer(EPTContainerKind Kind) const
{
	switch (Kind)
	{
	case EPTContainerKind::Bag:
	case EPTContainerKind::Backpack:
		return true; // always with the player
	case EPTContainerKind::Depot:
		return bDepotOpen && IsNearDepotPoint(); // only at a depot point (Vol. 3 ch. 8.3), checked on every request
	case EPTContainerKind::Mail:
		return false; // only the system writes a mail; its contents leave through ClaimMail
	}
	return false;
}

void APTPlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(APTPlayerController, TrainerBody, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(APTPlayerController, bDepotOpen, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(APTPlayerController, bCreatureDepot, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(APTPlayerController, PartnerOrder, COND_OwnerOnly);
}

void APTPlayerController::SetPartnerOrder(EPTPartnerOrder Order)
{
	if (PartnerOrder != static_cast<uint8>(Order))
	{
		PartnerOrder = static_cast<uint8>(Order);
		OnRep_PartnerOrder(); // the listen-server and standalone HUD
	}
}

void APTPlayerController::OnRep_PartnerOrder()
{
	OnPartnerOrderChanged.Broadcast();
}

bool APTPlayerController::IsNearDepotPoint() const
{
	const AActor* Point = DepotPoint.Get();
	const APawn* Trainer = GetPawn();
	return Point && Trainer && !UPTCombatLibrary::IsDead(Trainer)
		&& FVector::Dist2D(Point->GetActorLocation(), Trainer->GetActorLocation()) <= GetDefault<UPTItemSettings>()->DepotAccessDistance;
}

void APTPlayerController::ServerOpenDepot(AActor* InDepotPoint, bool bForCreatures)
{
	if (!HasAuthority() || !InDepotPoint)
	{
		return;
	}
	DepotPoint = InDepotPoint;
	if (!IsNearDepotPoint())
	{
		DepotPoint.Reset();
		return;
	}
	bDepotOpen = true;
	bCreatureDepot = bForCreatures;
	OnRep_DepotOpen();
	GetWorldTimerManager().SetTimer(DepotTimer, this, &ThisClass::CheckDepotAccess, 0.5f, true);
}

void APTPlayerController::CheckDepotAccess()
{
	if (bDepotOpen && !IsNearDepotPoint())
	{
		bDepotOpen = false;
		DepotPoint.Reset();
		GetWorldTimerManager().ClearTimer(DepotTimer);
		OnRep_DepotOpen();
	}
}

void APTPlayerController::OnRep_DepotOpen()
{
	OnDepotOpenChanged.Broadcast();
	OnCreatureDepotToggle.Broadcast();
}

void APTPlayerController::RequestClaimMail(const FGuid& MailId)
{
	ServerClaimMail(MailId);
}

void APTPlayerController::ServerClaimMail_Implementation(FGuid MailId)
{
	const FGameplayTag Action = PTNetTags::Net_Action_ClaimMail;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	if (!Inventory)
	{
		return;
	}
	const EPTItemResult Result = Inventory->ClaimMail(MailId, PS->GetWallet());
	if (Result == EPTItemResult::NoSuchContainer)
	{
		RpcGuard->Reject(Action, TEXT("no such mail"));
	}
	else if (Result != EPTItemResult::Ok)
	{
		ClientItemResult(Result); // the bag is full: what fits was taken, the rest waits in the mail
	}
}

void APTPlayerController::RequestDiscardItem(const FGuid& InstanceId, int32 Count)
{
	if (InstanceId.IsValid() && Count > 0)
	{
		ServerDiscardItem(InstanceId, Count);
	}
}

void APTPlayerController::RequestRenameCreature(const FGuid& InstanceId, const FString& Nickname)
{
	if (InstanceId.IsValid())
	{
		ServerRenameCreature(InstanceId, Nickname.TrimStartAndEnd());
	}
}

void APTPlayerController::ServerRenameCreature_Implementation(FGuid InstanceId, const FString& Nickname)
{
	const FGameplayTag Action = PTNetTags::Net_Action_RenameCreature;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	UPTCreatureTeamComponent* Depot = PS ? PS->GetCreatureDepot() : nullptr;
	UPTCreatureTeamComponent* Holder = Team && Team->FindRecord(InstanceId) ? Team : Depot && Depot->FindRecord(InstanceId) ? Depot : nullptr;
	// An honest client only sends a name it checked (letters and single spaces, empty = no nickname) for its own creature.
	if (!Holder || !PTStarter::IsValidNickname(Nickname))
	{
		RpcGuard->Reject(Action, TEXT("no such creature of this character, or a name the rules don't allow"));
		return;
	}
	FPTCreatureInstance Copy = *Holder->FindRecord(InstanceId);
	if (Copy.Nickname == Nickname)
	{
		return;
	}
	Copy.Nickname = Nickname;
	Holder->ReplaceRecord(Copy);
	if (APTCreatureCharacter* Partner = PS->GetActivePartner(); Partner && Holder == Team)
	{
		Partner->RefreshRecord(Copy); // the body out shows the new name at once (it replicates to everyone)
	}
	UE_LOG(LogPTGameplay, Log, TEXT("%s renamed %s"), *PS->GetPlayerName(), *Copy.Describe());
}

void APTPlayerController::BeginItemAim(const FGuid& InstanceId)
{
	AimItem = InstanceId;
	OnBallAimChanged.Broadcast(); // the cursor and the aim hint follow every aim
}

void APTPlayerController::CancelItemAim()
{
	if (AimItem.IsValid())
	{
		AimItem.Invalidate();
		OnBallAimChanged.Broadcast();
	}
}

void APTPlayerController::ServerDiscardItem_Implementation(FGuid InstanceId, int32 Count)
{
	const FGameplayTag Action = PTNetTags::Net_Action_DiscardItem;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	const FPTItemInstance* Item = Inventory ? Inventory->FindItem(InstanceId) : nullptr;
	const FPTItemDefinition* Definition = Item && Catalog ? Catalog->FindItem(Item->ItemId) : nullptr;
	if (!Item || !Definition)
	{
		RpcGuard->Reject(Action, TEXT("no such item instance"));
		return;
	}
	// An honest client offers this only for an item it can see and may throw away, in a reachable container.
	if (!PTItems::CanDiscard(*Definition) || !CanReachContainer(Item->Location.Kind) || Count <= 0 || Count > Item->Count)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("item %d x%d can't be thrown away here"), Item->ItemId, Count));
		return;
	}
	const int32 ItemId = Item->ItemId;
	const EPTItemResult Result = Inventory->RemoveItem(InstanceId, Count);
	if (Result == EPTItemResult::Ok)
	{
		UE_LOG(LogPTGameplay, Log, TEXT("%s threw away item %d x%d"), *PS->GetPlayerName(), ItemId, Count);
	}
	else if (Result == EPTItemResult::BackpackNotEmpty)
	{
		ClientItemResult(Result); // an honest "no": the backpack must be emptied first
	}
	else
	{
		RpcGuard->Reject(Action, PTItems::LexToString(Result));
	}
}

void APTPlayerController::RequestUseItem(const FGuid& InstanceId)
{
	if (InstanceId.IsValid())
	{
		ServerUseItem(InstanceId);
	}
}

int32 APTPlayerController::QuickSlotOfSkill(int32 SkillSlot, int32 EquippedSlots)
{
	const int32 Quick = SkillSlot - EquippedSlots + 2;
	return SkillSlot >= EquippedSlots && Quick < NumQuickSlots ? Quick : INDEX_NONE;
}

FGuid APTPlayerController::FindCarriedItem(int32 ItemId) const
{
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	for (const FPTItemInstance& Item : Inventory ? Inventory->GetItems() : TArray<FPTItemInstance>())
	{
		if (Item.ItemId == ItemId && Item.Count > 0 && (Item.Location.Kind == EPTContainerKind::Bag || Item.Location.Kind == EPTContainerKind::Backpack))
		{
			return Item.InstanceId;
		}
	}
	return FGuid();
}

void APTPlayerController::UseQuickItem(int32 QuickIndex)
{
	if (QuickIndex == 0)
	{
		HandleThrowBall();
		return;
	}
	if (QuickIndex == 1)
	{
		HandleQuickItem();
		return;
	}
	if (const int32 ItemId = GetQuickItemId(QuickIndex); ItemId != 0)
	{
		// The same request the bag sends: the server decides (Net.Action.UseItem).
		RequestUseItem(FindCarriedItem(ItemId));
	}
}

int32 APTPlayerController::GetQuickItemId(int32 QuickIndex) const
{
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const TArray<int32>& Defaults = GetDefault<UPTHudSettings>()->QuickItemIds;
	return PTQuickItems::Resolve(PS ? PS->GetQuickItem(QuickIndex) : 0, Defaults.IsValidIndex(QuickIndex - 1) ? Defaults[QuickIndex - 1] : 0);
}

void APTPlayerController::CycleQuickItem(int32 QuickIndex)
{
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (!PS || !PTQuickItems::IsValidSlot(QuickIndex))
	{
		return;
	}
	ServerSetQuickItem(static_cast<uint8>(QuickIndex), PTQuickItems::Next(PS->GetQuickItem(QuickIndex), GetCarriedUsableItemIds()));
}

void APTPlayerController::RequestSetQuickItem(int32 QuickIndex, int32 ItemId)
{
	if (PTQuickItems::IsValidSlot(QuickIndex) && ItemId > 0)
	{
		ServerSetQuickItem(static_cast<uint8>(QuickIndex), ItemId);
	}
}

void APTPlayerController::ServerSetQuickItem_Implementation(uint8 Slot, int32 ItemId)
{
	const FGameplayTag Action = PTNetTags::Net_Action_SetQuickItem;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (!PS)
	{
		return; // honest race: no record right now
	}
	if (!PTQuickItems::IsValidSlot(Slot))
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("quick slot %d does not exist"), Slot));
		return;
	}
	// The choice is a kind of item, not an item of the bag: it may run out and come back. It must be one that is used.
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	const FPTItemDefinition* Def = Catalog && ItemId != 0 ? Catalog->FindItem(ItemId) : nullptr;
	if (ItemId != 0 && (!Def || !Def->IsUsable()))
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("item %d is not a usable item"), ItemId));
		return;
	}
	PS->SetQuickItem(Slot, ItemId);
	UE_LOG(LogPTGameplay, Log, TEXT("%s: quick slot %d is now item %d"), *GetNameSafe(PS), Slot, ItemId);
}

FGuid APTPlayerController::FindQuickItem() const
{
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	if (!Inventory || !Catalog)
	{
		return FGuid();
	}
	// The character chose what the first quick slot holds: that item, when one is carried (never another in its place).
	if (const int32 Chosen = PS->GetQuickItem(1); Chosen != 0)
	{
		return FindCarriedItem(Chosen);
	}
	// The partner's bars as this client sees them (Health replicates to everyone, Mana to the owner).
	const APTCreatureCharacter* Partner = nullptr;
	for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It; ++It)
	{
		if (It->IsPartner() && It->GetOwner() == this)
		{
			Partner = *It;
			break;
		}
	}
	const UAbilitySystemComponent* ASC = Partner ? Partner->GetAbilitySystemComponent() : nullptr;
	const bool bNeedsHealth = ASC && ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) < ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute());
	const bool bNeedsMana = ASC && ASC->GetNumericAttribute(UPTManaSet::GetManaAttribute()) < ASC->GetNumericAttribute(UPTManaSet::GetMaxManaAttribute());
	// In the order the bag shows them: the bag's slots, then the backpacks'.
	TArray<const FPTItemInstance*> Usable;
	for (const FPTItemInstance& Item : Inventory->GetItems())
	{
		const FPTItemDefinition* Def = Catalog->FindItem(Item.ItemId);
		if (Def && Def->IsUsable() && (Item.Location.Kind == EPTContainerKind::Bag || Item.Location.Kind == EPTContainerKind::Backpack))
		{
			Usable.Add(&Item);
		}
	}
	Usable.Sort([](const FPTItemInstance& A, const FPTItemInstance& B)
	{
		return A.Location.Kind != B.Location.Kind ? A.Location.Kind == EPTContainerKind::Bag : A.Location.Slot < B.Location.Slot;
	});
	const auto FirstOf = [&](EPTItemUse Use) -> FGuid
	{
		for (const FPTItemInstance* Item : Usable)
		{
			if (Catalog->FindItem(Item->ItemId)->Use == Use)
			{
				return Item->InstanceId;
			}
		}
		return FGuid();
	};
	if (const FGuid Health = bNeedsHealth ? FirstOf(EPTItemUse::RestoreHealth) : FGuid(); Health.IsValid())
	{
		return Health;
	}
	if (const FGuid Mana = bNeedsMana ? FirstOf(EPTItemUse::RestoreMana) : FGuid(); Mana.IsValid())
	{
		return Mana;
	}
	return Usable.IsEmpty() ? FGuid() : Usable[0]->InstanceId;
}

void APTPlayerController::HandleQuickItem()
{
	RequestUseItem(FindQuickItem());
}

void APTPlayerController::ServerUseItem_Implementation(FGuid InstanceId)
{
	const FGameplayTag Action = PTNetTags::Net_Action_UseItem;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	if (!Inventory || !Catalog)
	{
		return;
	}
	// The item: this player's, with it (bag or backpack), and with a use.
	const FPTItemInstance* Item = Inventory->FindItem(InstanceId);
	const FPTItemDefinition* Def = Item ? Catalog->FindItem(Item->ItemId) : nullptr;
	if (!Item || !Def || !CanReachContainer(Item->Location.Kind) || Item->Location.Kind == EPTContainerKind::Depot)
	{
		RpcGuard->Reject(Action, TEXT("no such item with the player"));
		return;
	}
	if (Def->Use == EPTItemUse::Revive)
	{
		UseRevive(*Def, InstanceId);
		return;
	}
	// The target: the player's own active creature. A dead trainer uses nothing.
	APTCreatureCharacter* Partner = UPTCombatLibrary::IsDead(GetPawn()) || !GetPawn() ? nullptr : PS->GetActivePartner();
	UAbilitySystemComponent* ASC = Partner ? Partner->GetAbilitySystemComponent() : nullptr;
	FPTItemUseContext Context;
	Context.bHasTarget = ASC != nullptr;
	Context.bTargetDead = Partner && UPTCombatLibrary::IsDead(Partner);
	if (ASC)
	{
		Context.Health = ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute());
		Context.MaxHealth = ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute());
		Context.Mana = ASC->GetNumericAttribute(UPTManaSet::GetManaAttribute());
		Context.MaxMana = ASC->GetNumericAttribute(UPTManaSet::GetMaxManaAttribute());
	}
	Context.SecondsSinceLastUse = GetWorld()->GetTimeSeconds() - LastItemUseTime;
	Context.Cooldown = GetDefault<UPTItemSettings>()->ItemUseCooldown;
	const EPTItemResult Check = PTItemUse::Check(*Def, Context);
	if (Check == EPTItemResult::NotUsable)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("item %d has no use"), Def->ItemId));
		return;
	}
	if (Check != EPTItemResult::Ok)
	{
		ClientItemResult(Check); // an honest "no": nothing is consumed
		return;
	}
	// The effect first, then the unit: an effect that could not be applied consumes nothing.
	if (!PTItemUse::Apply(*ASC, *Def) || Inventory->RemoveItem(InstanceId, 1) != EPTItemResult::Ok)
	{
		return;
	}
	LastItemUseTime = GetWorld()->GetTimeSeconds();
	ClientItemUsed(GetDefault<UPTItemSettings>()->ItemUseCooldown);
	UE_LOG(LogPTGameplay, Log, TEXT("%s used item %d on %s"), *PS->GetPlayerName(), Def->ItemId, *Partner->GetName());
}

void APTPlayerController::UseRevive(const FPTItemDefinition& Def, const FGuid& ItemInstanceId)
{
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	if (!Team || !Catalog)
	{
		return;
	}
	// The creature: the team's first fainted one in its ball (the one out comes back by itself). A dead trainer uses nothing.
	const APTCreatureCharacter* Out = PS->GetActivePartner();
	const FGuid ActiveId = Out && Out->GetRecord() ? Out->GetRecord()->InstanceId : FGuid();
	const int32 Index = PTItemUse::PickRevive(Team->GetRecords(), ActiveId);
	FPTItemUseContext Context;
	Context.bHasTarget = Index != INDEX_NONE && GetPawn() && !UPTCombatLibrary::IsDead(GetPawn());
	Context.SecondsSinceLastUse = GetWorld()->GetTimeSeconds() - LastItemUseTime;
	Context.Cooldown = GetDefault<UPTItemSettings>()->ItemUseCooldown;
	const EPTItemResult Check = PTItemUse::Check(Def, Context);
	if (Check != EPTItemResult::Ok)
	{
		ClientItemResult(Check);
		return;
	}
	const FGuid RecordId = Team->GetRecords()[Index].InstanceId;
	const int32 ItemId = Def.ItemId;
	const float Percent = Def.UseAmount;
	// Its full health comes from data (species x record): the species first (at once when already loaded).
	Catalog->RequestSpecies({ Team->GetRecords()[Index].SpeciesId }, [WeakThis = TWeakObjectPtr<ThisClass>(this), RecordId, ItemInstanceId, ItemId, Percent]()
	{
		ThisClass* Self = WeakThis.Get();
		APTPlayerState* State = Self ? Self->GetPlayerState<APTPlayerState>() : nullptr;
		UPTCreatureTeamComponent* TargetTeam = State ? State->GetCreatureTeam() : nullptr;
		UPTInventoryComponent* Inventory = State ? State->GetInventory() : nullptr;
		UPTCreatureDataSubsystem* Loaded = Self ? UPTCreatureDataSubsystem::Get(Self) : nullptr;
		const FPTCreatureInstance* Record = TargetTeam ? TargetTeam->FindRecord(RecordId) : nullptr;
		const UPTSpeciesData* Species = Record && Loaded ? Loaded->FindLoadedSpecies(Record->SpeciesId) : nullptr;
		if (!Species || !Inventory || Record->CurrentHP > 0.f)
		{
			return; // left, healed meanwhile or no data: nothing is consumed
		}
		float MaxHealth = 0.f;
		float MaxMana = 0.f;
		PTCreatureStats::ComputeMaxVitals(*Species, *Record, MaxHealth, MaxMana);
		const float CurrentMP = Record->CurrentMP;
		TargetTeam->UpdateRecordVitals(RecordId, PTItemUse::ReviveHealth(MaxHealth, Percent), CurrentMP);
		TargetTeam->UpdateRecordStatuses(RecordId, {}); // a faint already ended them; nothing comes back with it
		if (Inventory->RemoveItem(ItemInstanceId, 1) != EPTItemResult::Ok)
		{
			TargetTeam->UpdateRecordVitals(RecordId, 0.f, CurrentMP); // the unit was gone: the revive is undone
			return;
		}
		Self->LastItemUseTime = Self->GetWorld()->GetTimeSeconds();
		Self->ClientItemUsed(GetDefault<UPTItemSettings>()->ItemUseCooldown);
		UE_LOG(LogPTGameplay, Log, TEXT("%s used item %d: record %s revived"), *State->GetPlayerName(), ItemId, *RecordId.ToString());
	});
}

void APTPlayerController::ClientLootReceived_Implementation(const TArray<FPTItemGrant>& Items, int64 Money, int32 MailedUnits)
{
	OnLootReceived.Broadcast(Items, Money, MailedUnits);
}

// --- List panels on the gamepad (controles.md) ------------------------------------------------------------------------

void APTPlayerController::HandleMoves()
{
	OnMovesToggle.Broadcast();
}

void APTPlayerController::PushUiList(const UObject* Panel, FPTUiListHandler Handler)
{
	PopUiList(Panel);
	UiLists.Emplace(Panel, MoveTemp(Handler));
}

void APTPlayerController::PopUiList(const UObject* Panel)
{
	UiLists.RemoveAll([Panel](const TPair<TWeakObjectPtr<const UObject>, FPTUiListHandler>& Entry) { return !Entry.Key.IsValid() || Entry.Key.Get() == Panel; });
}

const FPTUiListHandler* APTPlayerController::GetUiList() const
{
	for (int32 Index = UiLists.Num() - 1; Index >= 0; --Index)
	{
		if (UiLists[Index].Key.IsValid())
		{
			return &UiLists[Index].Value;
		}
	}
	return nullptr;
}

bool APTPlayerController::IsUsingGamepad() const
{
	const UCommonInputSubsystem* CommonInput = UCommonInputSubsystem::Get(GetLocalPlayer());
	return CommonInput && CommonInput->GetCurrentInputType() == ECommonInputType::Gamepad;
}

// --- The loot window (ui.md 2.5) --------------------------------------------------------------------------------------

void APTPlayerController::ClientLootOffered_Implementation(APTCreatureCharacter* Body, const TArray<FPTItemGrant>& Items, int64 Money)
{
	if (!Body || (Items.IsEmpty() && Money <= 0))
	{
		CloseLootOffer(); // nothing left there
		return;
	}
	LootOffer = FPTLootOffer();
	LootOffer.Body = Body;
	LootOffer.Items = Items;
	LootOffer.Money = Money;
	LootOffer.Marked.Init(false, LootOffer.NumLines());
	bLootOfferOpen = true;
	OnLootOfferChanged.Broadcast();
}

void APTPlayerController::ToggleLootMark(int32 Line)
{
	if (bLootOfferOpen && LootOffer.Marked.IsValidIndex(Line))
	{
		LootOffer.Marked[Line] = !LootOffer.Marked[Line];
		LootOffer.Highlight = Line;
		OnLootOfferChanged.Broadcast();
	}
}

void APTPlayerController::MoveLootHighlight(int32 Delta)
{
	const int32 Lines = bLootOfferOpen ? LootOffer.NumLines() : 0;
	if (Lines > 0)
	{
		LootOffer.Highlight = ((LootOffer.Highlight + Delta) % Lines + Lines) % Lines;
		OnLootOfferChanged.Broadcast();
	}
}

void APTPlayerController::RequestTakeLoot(bool bAll)
{
	APTCreatureCharacter* Body = bLootOfferOpen ? LootOffer.Body.Get() : nullptr;
	if (!Body)
	{
		CloseLootOffer();
		return;
	}
	TArray<int32> ItemIds;
	bool bMoney = false;
	for (int32 Line = 0; !bAll && Line < LootOffer.NumLines(); ++Line)
	{
		if (!LootOffer.Marked[Line])
		{
			continue;
		}
		if (LootOffer.IsMoneyLine(Line))
		{
			bMoney = true;
		}
		else if (ItemIds.Num() < PTLoot::MaxTakeItems)
		{
			ItemIds.Add(LootOffer.Items[Line].ItemId);
		}
	}
	if (bAll || bMoney || ItemIds.Num() > 0)
	{
		ServerTakeLoot(Body, ItemIds, bMoney, bAll);
	}
}

void APTPlayerController::CloseLootOffer()
{
	if (bLootOfferOpen)
	{
		bLootOfferOpen = false;
		LootOffer = FPTLootOffer();
		OnLootOfferChanged.Broadcast();
	}
}

void APTPlayerController::ValidateLootOffer()
{
	if (!bLootOfferOpen)
	{
		return;
	}
	const APTCreatureCharacter* Body = LootOffer.Body.Get();
	const APawn* ControlledPawn = GetPawn();
	const UPTInteractableComponent* Point = Body ? Body->GetLootPoint() : nullptr;
	if (!Point || !ControlledPawn || !Body->HasBodyLoot() || UPTCombatLibrary::IsDead(ControlledPawn)
		|| FVector::Dist(ControlledPawn->GetActorLocation(), Point->GetComponentLocation()) > Point->GetEffectiveRange())
	{
		CloseLootOffer();
	}
}

void APTPlayerController::ServerTakeLoot_Implementation(APTCreatureCharacter* Body, const TArray<int32>& ItemIds, bool bMoney, bool bAll)
{
	const FGameplayTag Action = PTNetTags::Net_Action_TakeLoot;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	if (ItemIds.Num() > PTLoot::MaxTakeItems)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("%d items named, at most %d"), ItemIds.Num(), PTLoot::MaxTakeItems));
		return;
	}
	const APawn* ControlledPawn = GetPawn();
	APTPlayerState* Looter = GetPlayerState<APTPlayerState>();
	UPTLootSubsystem* Loot = UPTLootSubsystem::Get(this);
	const UPTInteractableComponent* Point = IsValid(Body) ? Body->GetLootPoint() : nullptr;
	if (!ControlledPawn || !Looter || !Loot || UPTCombatLibrary::IsDead(ControlledPawn))
	{
		return;
	}
	// The body went away, was emptied or is being caught meanwhile: an honest race. The window closes.
	if (!Point || !Body->IsInteractableFor(*this, *Point))
	{
		ClientLootOffered(nullptr, TArray<FPTItemGrant>(), 0);
		return;
	}
	const float Reach = Point->GetEffectiveRange() + GetDefault<UPTInteractionSettings>()->ServerRangeTolerance;
	const float Distance = FVector::Dist(ControlledPawn->GetActorLocation(), Point->GetComponentLocation());
	if (Distance > Reach)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("%s is %.0f cm away, reach %.0f"), *GetNameSafe(Body), Distance, Reach));
		return;
	}
	Loot->TakeLoot(*Body, *Looter, ItemIds, bMoney, bAll);
}

void APTPlayerController::PTStatusTarget(const FString& Status)
{
	ServerDebugStatus(FName(*Status));
}

void APTPlayerController::ServerDebugStatus_Implementation(FName Status)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_Status;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const FGameplayTag StatusTag = FGameplayTag::RequestGameplayTag(FName(*FString::Printf(TEXT("Status.%s"), *Status.ToString())), /*ErrorIfNotFound*/ false);
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	AActor* Target = TargetSelection->GetSelected() ? TargetSelection->GetSelected() : (PS ? static_cast<AActor*>(PS->GetActivePartner()) : nullptr);
	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Target);
	if (!StatusTag.IsValid() || !PTStatus::GetAll().HasTagExact(StatusTag) || !ASC)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("status '%s': unknown, or no target"), *Status.ToString()));
		return;
	}
	const EPTStatusResult Result = PTStatus::Apply(nullptr, nullptr, *ASC, StatusTag); // from the world: no attacker, no credit
	PTStaff::LogCommand(this, TEXT("Status"), FString::Printf(TEXT("%s on %s: %s"), *Status.ToString(), *Target->GetName(),
		Result == EPTStatusResult::Applied ? TEXT("applied") : Result == EPTStatusResult::Immune ? TEXT("immune") : TEXT("not applied")));
}

void APTPlayerController::PTClearItems()
{
	ServerDebugClearItems();
}

void APTPlayerController::ServerDebugClearItems_Implementation()
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_ClearItems;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr)
	{
		Inventory->ClearAll();
		PTStaff::LogCommand(this, TEXT("ClearItems"), FString());
	}
}

void APTPlayerController::PTSendMail(int32 ItemId, int32 Count, int64 Money)
{
	ServerDebugSendMail(ItemId, Count, Money);
}

void APTPlayerController::ServerDebugSendMail_Implementation(int32 ItemId, int32 Count, int64 Money)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_SendMail;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	const UPTItemSettings* Settings = GetDefault<UPTItemSettings>();
	if (!Inventory || !Catalog || !Catalog->FindItem(ItemId) || Count < 1 || Count > Settings->DebugMaxGiveCount || Money < 0 || Money > Settings->WalletMax)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("item %d x%d, money %lld: unknown item, or a number out of range"), ItemId, Count, Money));
		return;
	}
	Inventory->SendSystemMail(TEXT("Reward"), { FPTItemGrant(ItemId, Count) }, Money);
	PTStaff::LogCommand(this, TEXT("SendMail"), FString::Printf(TEXT("item %d x%d, money %lld"), ItemId, Count, Money));
}

void APTPlayerController::ServerMoveItem_Implementation(FGuid InstanceId, FPTItemLocation Destination, int32 Count)
{
	const FGameplayTag Action = PTNetTags::Net_Action_MoveItem;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	if (!Inventory)
	{
		return;
	}
	// The item must be this player's (it is looked up in this player's own items only) and both ends reachable now.
	const FPTItemInstance* Item = Inventory->FindItem(InstanceId);
	if (!Item)
	{
		RpcGuard->Reject(Action, TEXT("no such item instance"));
		return;
	}
	if (!CanReachContainer(Item->Location.Kind) || !CanReachContainer(Destination.Kind))
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("container not reachable (%d -> %d)"), static_cast<int32>(Item->Location.Kind), static_cast<int32>(Destination.Kind)));
		return;
	}
	const EPTItemResult Result = Inventory->MoveItem(InstanceId, Destination, Count);
	switch (Result)
	{
	case EPTItemResult::Ok:
	case EPTItemResult::NothingToDo:
		break;
	case EPTItemResult::ContainerFull:
	case EPTItemResult::SlotOccupied:
	case EPTItemResult::BackpackNotEmpty:
	case EPTItemResult::NestingNotAllowed:
		// An honest "no": the player tried something the rules don't allow. Tell them; never a rejection.
		ClientItemResult(Result);
		break;
	default:
		// An honest client never asks for these (it only offers what it sees): counted as Invalid.
		RpcGuard->Reject(Action, PTItems::LexToString(Result));
		break;
	}
}

void APTPlayerController::ClientItemResult_Implementation(EPTItemResult Result)
{
	OnItemResult.Broadcast(Result);
}

void APTPlayerController::ClientItemUsed_Implementation(float CooldownSeconds)
{
	ItemCooldownWhole = FMath::Max(CooldownSeconds, 0.f);
	ItemCooldownEndsAt = GetWorld() ? GetWorld()->GetTimeSeconds() + ItemCooldownWhole : 0.0;
}

float APTPlayerController::GetItemCooldownLeft() const
{
	return GetWorld() ? FMath::Max(0.f, static_cast<float>(ItemCooldownEndsAt - GetWorld()->GetTimeSeconds())) : 0.f;
}

void APTPlayerController::PTGiveItem(int32 ItemId, int32 Count)
{
	ServerDebugGiveItem(ItemId, Count);
}

void APTPlayerController::PTGiveMoney(int64 Amount)
{
	ServerDebugGiveMoney(Amount);
}

void APTPlayerController::PTSetMoney(int64 Amount)
{
	ServerDebugSetMoney(Amount);
}

void APTPlayerController::ServerDebugSetMoney_Implementation(int64 Amount)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_SetMoney;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTWalletComponent* Wallet = PS ? PS->GetWallet() : nullptr;
	if (!Wallet || Amount < 0)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("amount %lld below 0"), Amount));
		return;
	}
	// Through the wallet's own two moves (never a direct write): all of it out, then the amount in.
	const int64 Have = Wallet->GetBalance();
	if ((Have > 0 && !Wallet->Spend(Have, TEXT("staff SetMoney"))) || (Amount > 0 && !Wallet->Add(Amount, TEXT("staff SetMoney"))))
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("amount %lld: above the wallet's cap"), Amount));
		return;
	}
	PTStaff::LogCommand(this, TEXT("SetMoney"), FString::Printf(TEXT("%lld"), Amount));
}

void APTPlayerController::PTGiveXp(int64 Amount)
{
	ServerDebugGiveXp(Amount);
}

void APTPlayerController::ServerDebugGiveXp_Implementation(int64 Amount)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_GiveXp;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (!PS || Amount <= 0)
	{
		RpcGuard->Reject(Action, TEXT("an amount above 0"));
		return;
	}
	PTStaff::LogCommand(this, TEXT("GiveXp"), FString::Printf(TEXT("%lld"), Amount));
	PS->AddTrainerXp(Amount, TEXT("staff GiveXp"));
}

void APTPlayerController::PTTrainerFight(const FString& TrainerId, int32 Mode)
{
	ServerDebugTrainerFight(FName(*TrainerId), static_cast<uint8>(FMath::Clamp(Mode, 0, 255)));
}

void APTPlayerController::ServerDebugTrainerFight_Implementation(FName TrainerId, uint8 Mode)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_TrainerFight;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTTrainerBattleSubsystem* Battles = UPTTrainerBattleSubsystem::Get(this);
	APawn* Body = GetPawn();
	if (!PS || !Battles || !Body || !GetDefault<UPTTrainerSettings>()->Find(TrainerId) || Mode > 2)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("trainer '%s' does not exist, or mode %d is not 0, 1 or 2"), *TrainerId.ToString(), Mode));
		return;
	}
	PTStaff::LogCommand(this, TEXT("TrainerFight"), FString::Printf(TEXT("%s mode %d"), *TrainerId.ToString(), Mode));
	if (Mode == 2)
	{
		// World damage (ADR-006), as PTDamageTarget: staff test damage, not an attack.
		APTCreatureCharacter* Out = Battles->GetCurrentCreature(this);
		UAbilitySystemComponent* ASC = Out ? Out->GetAbilitySystemComponent() : nullptr;
		for (int32 Hit = 0; ASC && Hit < 100 && !UPTCombatLibrary::IsDead(Out) && ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) > 0.f; ++Hit)
		{
			const FGameplayEffectSpecHandle Spec = PTCombat::MakeWorldDamageSpec(*ASC, GetDefault<UPTCombatSettings>()->DebugMaxPower, PTTags::Type_Normal, false);
			if (!Spec.IsValid())
			{
				break;
			}
			ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
		}
		return;
	}
	const bool bForget = Mode == 1;
	if (bForget)
	{
		PS->RemoveRecord(PTTrainerBattle::RecordName(TrainerId));
	}
	Battles->TryStart(*this, *Body, TrainerId); // the place of the trainer is where the staff member stands
}

void APTPlayerController::PTQuestEvent(const FString& Goal, const FString& Target, int32 Amount)
{
	ServerDebugQuestEvent(Goal, Target, Amount);
}

void APTPlayerController::ServerDebugQuestEvent_Implementation(const FString& Goal, const FString& Target, int32 Amount)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_QuestEvent;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const int64 GoalValue = StaticEnum<EPTQuestGoal>()->GetValueByNameString(Goal);
	if (!PS || GoalValue == INDEX_NONE || Amount < 1 || Amount > 1000)
	{
		RpcGuard->Reject(Action, TEXT("a goal (Talk, Defeat, Event, Deliver, Reach), a target and an amount from 1 to 1000"));
		return;
	}
	PTStaff::LogCommand(this, TEXT("QuestEvent"), FString::Printf(TEXT("%s %s %d"), *Goal, *Target, Amount));
	const EPTQuestGoal Which = static_cast<EPTQuestGoal>(GoalValue);
	if (Which == EPTQuestGoal::Talk || Which == EPTQuestGoal::Deliver)
	{
		PS->GetQuests()->NotifyTalk(FName(*Target));
	}
	else
	{
		PS->GetQuests()->Notify(Which, FName(*Target), Amount);
	}
}

void APTPlayerController::PTAnnounce(int32 Kind, const FString& Message)
{
	ServerDebugAnnounce(static_cast<uint8>(FMath::Clamp(Kind, 0, 255)), Message);
}

FString APTPlayerController::CleanAnnouncement(const FString& Message)
{
	FString Clean = Message.Replace(TEXT("\r"), TEXT(" ")).Replace(TEXT("\n"), TEXT(" ")).TrimStartAndEnd();
	return Clean.Left(MaxAnnouncementLength);
}

void APTPlayerController::ServerDebugAnnounce_Implementation(uint8 Kind, const FString& Message)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_Announce;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const FString Clean = CleanAnnouncement(Message);
	if (Clean.IsEmpty() || Kind >= static_cast<uint8>(EPTAnnounceKind::Count))
	{
		RpcGuard->Reject(Action, TEXT("a kind from 0 to 3 and a message"));
		return;
	}
	PTStaff::LogCommand(this, TEXT("Announce"), FString::Printf(TEXT("%d \"%s\""), Kind, *Clean));
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (APTPlayerController* Listener = Cast<APTPlayerController>(It->Get()))
		{
			Listener->ClientAnnounce(Kind, Clean);
		}
	}
}

void APTPlayerController::ClientAnnounce_Implementation(uint8 Kind, const FString& Message)
{
	if (Kind < static_cast<uint8>(EPTAnnounceKind::Count))
	{
		OnAnnouncement.Broadcast(static_cast<EPTAnnounceKind>(Kind), FText::AsCultureInvariant(Message));
	}
}

void APTPlayerController::ClientAncientFallen_Implementation(uint8 Step, int32 SpeciesId)
{
	OnAnnouncement.Broadcast(EPTAnnounceKind::Event, FText::Format(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Ancient.Fallen")),
		FText::AsNumber(Step)));
}

void APTPlayerController::ClientAncientReward_Implementation(uint8 Step, int64 Xp)
{
	PushToast(EPTToastKind::Achievement, FText::FromStringTable(PTGameplayStringTables::World, TEXT("Ancient.Reward.Title")),
		FText::Format(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Ancient.Reward.Body")), FText::AsNumber(Step), FText::AsNumber(Xp)));
}

void APTPlayerController::PushToast(EPTToastKind Kind, const FText& Title, const FText& Body)
{
	FPTToast Toast;
	Toast.Kind = Kind;
	Toast.Title = Title;
	Toast.Body = Body;
	OnToast.Broadcast(Toast);
}

void APTPlayerController::ServerDebugGiveItem_Implementation(int32 ItemId, int32 Count)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_GiveItem;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	const int32 MaxCount = GetDefault<UPTItemSettings>()->DebugMaxGiveCount;
	if (!Inventory || !Catalog || !Catalog->FindItem(ItemId) || Count < 1 || Count > MaxCount)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("item %d x%d: unknown item or count outside 1..%d"), ItemId, Count, MaxCount));
		return;
	}
	int32 Mailed = 0;
	const int32 Placed = Inventory->GrantItem(ItemId, Count, TEXT("staff GiveItem"), &Mailed);
	PTStaff::LogCommand(this, TEXT("GiveItem"), FString::Printf(TEXT("item %d x%d (%d in the bag, %d to the mail)"), ItemId, Count, Placed, Mailed));
	if (Mailed > 0)
	{
		ClientItemResult(EPTItemResult::SentToMail);
	}
}

void APTPlayerController::ServerDebugGiveMoney_Implementation(int64 Amount)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_GiveMoney;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTWalletComponent* Wallet = PS ? PS->GetWallet() : nullptr;
	if (!Wallet || !Wallet->Add(Amount, TEXT("staff GiveMoney")))
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("amount %lld: not above 0, or the wallet would pass its cap"), Amount));
		return;
	}
	PTStaff::LogCommand(this, TEXT("GiveMoney"), FString::Printf(TEXT("%lld"), Amount));
}

// --- Moves (M2 S6, ADR-016) -----------------------------------------------------------------------------------------

bool APTPlayerController::ShouldFaceButtonInteract(bool bGamepad, int32 Slot, int32 ContextSlot, bool bHasInteractable, bool bInCombat)
{
	return bGamepad && ContextSlot >= 0 && Slot == ContextSlot && bHasInteractable && !bInCombat;
}

void APTPlayerController::UseSkillSlot(int32 Slot)
{
	HandleSkill(Slot);
}

void APTPlayerController::HandleSkill(int32 Slot)
{
	// The gamepad's A answers an open list panel or choice box (the same button that would interact).
	if (const FPTUiListHandler* List = IsUsingGamepad() && Slot == GetDefault<UPTInteractionSettings>()->GamepadInteractSkillSlot ? GetUiList() : nullptr)
	{
		if (List->Activate)
		{
			List->Activate();
		}
		return;
	}
	// The gamepad's A: with something usable in front and no fight going on it is the interact button.
	if (ShouldFaceButtonInteract(IsUsingGamepad(), Slot, GetDefault<UPTInteractionSettings>()->GamepadInteractSkillSlot,
		Focus && Focus->GetFocus<UPTInteractableComponent>(EPTFocusChannel::Interact) != nullptr, UPTCombatLibrary::IsInCombat(GetPawn())))
	{
		HandleInteract();
		return;
	}
	if (const int32 Quick = QuickSlotOfSkill(Slot, UPTMoveUpgradeSettings::NumEquippedSlots()); Quick != INDEX_NONE)
	{
		UseQuickItem(Quick); // the keys of the moves that left the bar use the quick items (2026-10-21)
		return;
	}
	if (Slot >= 0 && Slot < UPTMoveUpgradeSettings::NumEquippedSlots())
	{
		// A move that charges (UPTMoveData::ChargeSeconds) starts charging on the press and fires on the release.
		const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
		const APTCreatureCharacter* Partner = PS ? PS->GetActivePartner() : nullptr;
		const UPTMoveData* Move = Partner ? Partner->GetMoveInSlot(Slot) : nullptr;
		if (Move && Move->ChargeSeconds > 0.f)
		{
			ChargingSlot = Slot;
			ServerChargeMove(static_cast<uint8>(Slot));
			return;
		}
		// Gamepad and touch: an attack with nothing selected picks the creature in front first (reliable RPCs keep the order).
		TargetSelection->SelectFocusedIfNone();
		ServerUseMove(static_cast<uint8>(Slot));
	}
}

void APTPlayerController::HandleSkillReleased(int32 Slot)
{
	if (ChargingSlot != Slot)
	{
		return;
	}
	ChargingSlot = INDEX_NONE;
	TargetSelection->SelectFocusedIfNone();
	ServerUseMove(static_cast<uint8>(Slot));
}

void APTPlayerController::ServerChargeMove_Implementation(uint8 Slot)
{
	const FGameplayTag Action = PTNetTags::Net_Action_ChargeMove;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	APTCreatureCharacter* Partner = PS ? PS->GetActivePartner() : nullptr;
	const UPTMoveData* Move = Partner && Slot < UPTMoveUpgradeSettings::NumEquippedSlots() ? Partner->GetMoveInSlot(Slot) : nullptr;
	if (!Move || Move->ChargeSeconds <= 0.f)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("slot %d holds no move that charges"), Slot));
		return;
	}
	ServerChargeSlot = Slot;
	ServerChargeStart = GetWorld()->GetTimeSeconds();
	if (UAbilitySystemComponent* ASC = Partner->GetAbilitySystemComponent())
	{
		FGameplayCueParameters Cue;
		Cue.SourceObject = Move;
		Cue.RawMagnitude = Move->ChargeSeconds;
		ASC->ExecuteGameplayCue(PTTags::GameplayCue_Move_Charge, Cue);
	}
}

void APTPlayerController::ServerUseMove_Implementation(uint8 Slot)
{
	const FGameplayTag Action = PTNetTags::Net_Action_UseMove;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	if (Slot >= UPTMoveUpgradeSettings::NumEquippedSlots())
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("slot %d outside 0..%d"), Slot, UPTMoveUpgradeSettings::NumEquippedSlots() - 1));
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	APTCreatureCharacter* Partner = PS ? PS->GetActivePartner() : nullptr;
	const UAbilitySystemComponent* ASC = Partner ? Partner->GetAbilitySystemComponent() : nullptr;
	const UPTMoveData* Move = Partner ? Partner->GetMoveInSlot(Slot) : nullptr;
	// A Self move and an Area around the creature need no target; everything else is aimed at the selected one.
	const bool bNeedsTarget = !Move || PTMoveShapes::NeedsTarget(*Move);
	AActor* Target = bNeedsTarget ? TargetSelection->GetSelected() : nullptr;
	const EPTMoveCheck Check = PTMoves::CheckUse(Partner != nullptr, Partner && UPTCombatLibrary::IsDead(Partner), Move != nullptr,
		Target != nullptr || !bNeedsTarget, Target && UPTCombatLibrary::IsDead(Target), !bNeedsTarget || (Partner && Target && UPTHostility::CanDamage(Partner, Target)),
		ASC ? ASC->GetNumericAttribute(UPTManaSet::GetManaAttribute()) : 0.f, Move ? Partner->GetMoveStats(*Move).ManaCost : 0.f,
		ASC && (ASC->HasMatchingGameplayTag(PTTags::GetMoveSlotCooldownTag(Slot)) || ASC->HasMatchingGameplayTag(PTTags::Cooldown_Move_Global)));
	APTPartnerAIController* Brain = Partner == GetSteeredCreature() ? DirectControlBrain.Get() : (Partner ? Cast<APTPartnerAIController>(Partner->GetController()) : nullptr);
	if (Check != EPTMoveCheck::Ok || !Brain)
	{
		RpcGuard->Reject(Action, Check != EPTMoveCheck::Ok ? PTMoves::LexToString(Check) : TEXT("the partner has no brain"));
		return;
	}
	// A move that charges: as charged as the server's own clock says it was held (never more than full).
	const float Charge = ServerChargeSlot == Slot ? PTMoves::ChargeFraction(static_cast<float>(GetWorld()->GetTimeSeconds() - ServerChargeStart), Move->ChargeSeconds) : 0.f;
	ServerChargeSlot = INDEX_NONE;
	if (!bNeedsTarget)
	{
		Partner->UseMoveOn(Slot, nullptr, Charge); // where it stands, at once
		return;
	}
	// The partner carries it out: in range at once, else it walks there first (ADR-015's brain).
	Brain->CommandMove(Slot, Target, Charge);
}

void APTPlayerController::CreateMoveBarWidget()
{
	// Same layer as the interaction HUD; it hides itself while no partner is out.
	CreateHudWidget(MoveBarWidgetClass, &ThisClass::MoveBarWidget);
}

void APTPlayerController::CreateHudWidget(const TSoftClassPtr<UUserWidget>& WidgetClass, TObjectPtr<UUserWidget> ThisClass::* Member)
{
	if (WidgetClass.IsNull() || !IsLocalController())
	{
		return;
	}
	TWeakObjectPtr<ThisClass> WeakThis(this);
	UAssetManager::GetStreamableManager().RequestAsyncLoad(WidgetClass.ToSoftObjectPath(), [WeakThis, WidgetClass, Member]()
	{
		ThisClass* Self = WeakThis.Get();
		if (!Self || Self->*Member)
		{
			return;
		}
		UClass* Loaded = WidgetClass.Get();
		Self->*Member = Loaded ? CreateWidget<UUserWidget>(Self, Loaded) : nullptr;
		if (UUserWidget* Widget = Self->*Member)
		{
			Widget->AddToViewport(1);
			Self->RegisterHudWidget(Widget);
		}
	});
}

void APTPlayerController::HandlePartySlot(int32 Slot)
{
	RequestSwapPartner(Slot);
}

void APTPlayerController::RequestSwapPartner(int32 Slot)
{
	ServerSwapPartner(Slot);
}

void APTPlayerController::ServerSwapPartner_Implementation(int32 Slot)
{
	const FGameplayTag Action = PTNetTags::Net_Action_SwapPartner;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	const TArray<FPTCreatureInstance> Records = Team ? Team->GetRecords() : TArray<FPTCreatureInstance>();
	if (!Records.IsValidIndex(Slot))
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("slot %d outside the team (%d)"), Slot, Records.Num()));
		return;
	}
	const FPTCreatureInstance& Wanted = Records[Slot];
	// The bar shows a fainted creature and the one that is out: pressing them is honest, never a rejection.
	if (Wanted.CurrentHP <= 0.f)
	{
		ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::Fainted));
		return;
	}
	const APTCreatureCharacter* Active = PS->GetActivePartner();
	if (Active && Active->GetRecord() && Active->GetRecord()->InstanceId == Wanted.InstanceId)
	{
		// Pressing the one that is out calls it back (the user, 2026-10-18): the bar is a toggle for its own slot.
		PTPartner::Recall(*PS);
		return;
	}
	// Checked before the partner that is out goes back: a creature above the trainer's level must not cost the one out.
	UPTCreatureDataSubsystem* SwapCatalog = UPTCreatureDataSubsystem::Get(this);
	const UPTSpeciesData* WantedSpecies = SwapCatalog ? SwapCatalog->FindLoadedSpecies(Wanted.SpeciesId) : nullptr;
	if (WantedSpecies && PS->GetTrainerLevel() < WantedSpecies->MinTrainerLevel)
	{
		ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::LevelTooLow));
		return;
	}
	// equipe.md §2: a request during the cooldown is an honest "not now", never an invalid request.
	const double Now = GetWorld()->GetTimeSeconds();
	if (!PTPartner::CanSwap(Now, PS->GetLastSwapTime(), GetDefault<UPTCreatureSettings>()->PartnerSwapCooldown, PS->HasPartnerFaintedSinceSwap()))
	{
		UE_LOG(LogPTGameplay, Log, TEXT("%s: swap to slot %d ignored, the swap cooldown runs (%.1f s left)"), *GetName(), Slot,
			GetDefault<UPTCreatureSettings>()->PartnerSwapCooldown - (Now - PS->GetLastSwapTime()));
		ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::SwapCooldown));
		return;
	}
	PTPartner::Recall(*PS); // the partner out, if any, goes back first (its vitals into its record)
	PS->NoteSwap(Now);
	PTPartner::Release(*this, [WeakThis = TWeakObjectPtr<ThisClass>(this), Action](EPTReleaseCheck Check)
	{
		ThisClass* Self = WeakThis.Get();
		if (!Self || Check == EPTReleaseCheck::Ok)
		{
			return;
		}
		if (Check == EPTReleaseCheck::LevelTooLow)
		{
			Self->ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::LevelTooLow)); // its species wasn't loaded for the check above
			return;
		}
		Self->RpcGuard->Reject(Action, PTPartner::LexToString(Check));
	}, Wanted.InstanceId);
}

// --- Capture (M4, Vol. 2 ch. 11) ---------------------------------------------------------------------------------------

void APTPlayerController::HandleThrowBall()
{
	// RB on an open list panel turns its page (the bag's tabs) instead of a throw.
	if (const FPTUiListHandler* List = IsUsingGamepad() ? GetUiList() : nullptr; List && List->Page)
	{
		List->Page(1);
		return;
	}
	if (bAimingBall)
	{
		SetAimingBall(false); // the key again puts the ball away
		return;
	}
	if (!ShouldAimBall(GetDefault<UPTCreatureSettings>()->bBallAimWithMouse, IsUsingGamepad(), bShowMouseCursor))
	{
		RequestCapture();
		return;
	}
	if (!FindBall().IsValid())
	{
		OnCaptureResult.Broadcast(EPTCaptureResult::NoBall, 0);
		return;
	}
	SetAimingBall(true);
}

bool APTPlayerController::ShouldAimBall(bool bOption, bool bGamepad, bool bMouseCursor)
{
	return bOption && !bGamepad && bMouseCursor;
}

APTPlayerController::EAimClick APTPlayerController::ResolveAimClick(bool bFaintedBody, bool bBallOnIt, float Distance, float Range)
{
	if (!bFaintedBody || bBallOnIt)
	{
		return EAimClick::Cancel;
	}
	return Distance <= Range ? EAimClick::Throw : EAimClick::TooFar;
}

void APTPlayerController::SetAimingBall(bool bAiming)
{
	if (bAimingBall != bAiming)
	{
		bAimingBall = bAiming;
		OnBallAimChanged.Broadcast();
	}
}

bool APTPlayerController::HandleAimClick(AActor* UnderCursor)
{
	if (IsAimingItem())
	{
		// The item goes to the creature clicked: only the active one can take it (the server checks again).
		const FGuid Item = AimItem;
		CancelItemAim();
		const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
		if (UnderCursor && PS && UnderCursor == PS->GetActivePartner())
		{
			RequestUseItem(Item);
		}
		return true;
	}
	if (!bAimingBall)
	{
		return false;
	}
	SetAimingBall(false);
	APTCreatureCharacter* Body = Cast<APTCreatureCharacter>(UnderCursor);
	const APawn* Trainer = GetPawn();
	const float Distance = Body && Trainer ? FVector::Dist(Trainer->GetActorLocation(), Body->GetActorLocation()) : 0.f;
	switch (ResolveAimClick(Body && Body->IsBody(), Body && Body->IsBeingCaptured(), Distance, GetDefault<UPTCreatureSettings>()->CaptureRange))
	{
	case EAimClick::Throw:
		if (const FGuid Ball = FindBall(); Ball.IsValid())
		{
			ServerCapture(Body, Ball);
		}
		else
		{
			OnCaptureResult.Broadcast(EPTCaptureResult::NoBall, Body->GetSpeciesId());
		}
		break;
	case EAimClick::TooFar:
		OnCaptureResult.Broadcast(EPTCaptureResult::TooFar, Body->GetSpeciesId());
		break;
	default:
		break; // a click anywhere else only puts the ball away
	}
	return true;
}

APTCreatureCharacter* APTPlayerController::FindCaptureBody() const
{
	const APawn* Trainer = GetPawn();
	if (!Trainer)
	{
		return nullptr;
	}
	const float Range = GetDefault<UPTCreatureSettings>()->CaptureRange;
	const auto DistanceTo = [Trainer](const APTCreatureCharacter& Body) { return FVector::Dist(Trainer->GetActorLocation(), Body.GetActorLocation()); };
	const auto IsCandidate = [&](const APTCreatureCharacter* Body) { return Body && Body->IsBody() && !Body->IsBeingCaptured() && DistanceTo(*Body) <= Range; };

	// What the player means (ADR-008): the focused body, on every device.
	const UPTInteractableComponent* Focused = Focus ? Focus->GetFocus<UPTInteractableComponent>(EPTFocusChannel::Interact) : nullptr;
	APTCreatureCharacter* FocusedBody = Focused ? Cast<APTCreatureCharacter>(Focused->GetOwner()) : nullptr;
	if (IsCandidate(FocusedBody))
	{
		return FocusedBody;
	}
	// Else the nearest body this player may use; else the nearest one (the server says "not yours yet").
	APTCreatureCharacter* Best = nullptr;
	bool bBestOpen = false;
	float BestDistance = 0.f;
	for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It; ++It)
	{
		if (!IsCandidate(*It))
		{
			continue;
		}
		const bool bOpen = It->IsBodyCaptureOpenTo(PlayerState);
		const float Distance = DistanceTo(**It);
		if (!Best || (bOpen && !bBestOpen) || (bOpen == bBestOpen && Distance < BestDistance))
		{
			Best = *It;
			bBestOpen = bOpen;
			BestDistance = Distance;
		}
	}
	return Best;
}

TArray<int32> APTPlayerController::GetOwnedBallKinds() const
{
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	TArray<int32> Kinds;
	for (const FPTItemInstance& Item : Inventory && Catalog ? Inventory->GetItems() : TArray<FPTItemInstance>())
	{
		const FPTItemDefinition* Def = Catalog->FindItem(Item.ItemId);
		if (Def && Def->IsBall() && (Item.Location.Kind == EPTContainerKind::Bag || Item.Location.Kind == EPTContainerKind::Backpack))
		{
			Kinds.AddUnique(Item.ItemId);
		}
	}
	Kinds.Sort();
	return Kinds;
}

int32 APTPlayerController::GetSelectedBallKind() const
{
	return PTCapture::PickBallKind(GetOwnedBallKinds(), SelectedBallKind);
}

int32 APTPlayerController::CountBallsOfKind(int32 ItemId) const
{
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	int32 Count = 0;
	for (const FPTItemInstance& Item : Inventory && ItemId > 0 ? Inventory->GetItems() : TArray<FPTItemInstance>())
	{
		Count += Item.ItemId == ItemId && (Item.Location.Kind == EPTContainerKind::Bag || Item.Location.Kind == EPTContainerKind::Backpack) ? Item.Count : 0;
	}
	return Count;
}

void APTPlayerController::SelectBallKind(int32 BallItemId)
{
	if (BallItemId > 0 && BallItemId != SelectedBallKind && GetOwnedBallKinds().Contains(BallItemId))
	{
		SelectedBallKind = BallItemId;
		OnSelectedBallChanged.Broadcast();
	}
}

void APTPlayerController::ThrowBallKind(int32 BallItemId)
{
	SelectBallKind(BallItemId);
	if (bAimingBall)
	{
		return; // already aiming: the click picks the body
	}
	HandleThrowBall();
}

void APTPlayerController::CycleBall()
{
	const int32 Next = PTCapture::NextBallKind(GetOwnedBallKinds(), GetSelectedBallKind());
	if (Next != SelectedBallKind)
	{
		SelectedBallKind = Next;
		OnSelectedBallChanged.Broadcast();
	}
}

FGuid APTPlayerController::FindBall() const
{
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	const int32 Kind = GetSelectedBallKind();
	if (!Inventory || Kind <= 0)
	{
		return FGuid();
	}
	// Pointers into the component's own array (never into a temporary copy: a pointer kept past the loop of a copy
	// read freed memory, and a packaged game sent a garbage ball id).
	const FPTItemInstance* Best = nullptr;
	for (const FPTItemInstance& Item : Inventory->GetItems())
	{
		const bool bWithPlayer = Item.Location.Kind == EPTContainerKind::Bag || Item.Location.Kind == EPTContainerKind::Backpack;
		if (Item.ItemId != Kind || !bWithPlayer)
		{
			continue;
		}
		// The order the bag shows them: the bag's slots, then the backpacks'.
		const bool bBefore = !Best || (Item.Location.Kind != Best->Location.Kind ? Item.Location.Kind == EPTContainerKind::Bag : Item.Location.Slot < Best->Location.Slot);
		if (bBefore)
		{
			Best = &Item;
		}
	}
	return Best ? Best->InstanceId : FGuid();
}

void APTPlayerController::RequestCapture()
{
	APTCreatureCharacter* Body = FindCaptureBody();
	if (!Body)
	{
		OnCaptureResult.Broadcast(EPTCaptureResult::NoBody, 0);
		return;
	}
	const FGuid Ball = FindBall();
	if (!Ball.IsValid())
	{
		OnCaptureResult.Broadcast(EPTCaptureResult::NoBall, Body->GetSpeciesId());
		return;
	}
	ServerCapture(Body, Ball);
}

void APTPlayerController::ServerCapture_Implementation(APTCreatureCharacter* Body, FGuid BallInstanceId)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Capture;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	UPTCaptureSubsystem* Capture = UPTCaptureSubsystem::Get(this);
	if (!Capture)
	{
		return;
	}
	const EPTCaptureResult Result = Capture->TryCapture(*this, Body, BallInstanceId);
	if (Result == EPTCaptureResult::Invalid)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("%s is no fainted wild body, or no such ball with the player"), *GetNameSafe(Body)));
		return;
	}
	if (Result != EPTCaptureResult::Ok)
	{
		ClientCaptureResult(Result, IsValid(Body) ? Body->GetSpeciesId() : 0); // an honest "no": nothing was consumed
	}
}

void APTPlayerController::ClientPartnerNotice_Implementation(uint8 Notice)
{
	OnPartnerNotice.Broadcast(static_cast<EPTPartnerNotice>(Notice));
}

// --- The choice box (local) ---------------------------------------------------------------------------------------

bool APTPlayerController::ShouldLingerOnLogout(bool bInCombat, bool bDead, float StaySeconds)
{
	return bInCombat && !bDead && StaySeconds > 0.f;
}

void APTPlayerController::PawnLeavingGame()
{
	SetDirectControl(false);
	// Pulling the cable is no way out of a fight: the body stays where it is for a while (it was saved as it was at the
	// moment the connection ended; nothing that happens to the empty body changes the character).
	APawn* Body = GetPawn();
	const float Linger = GetDefault<UPTCombatSettings>()->CombatLogoutLingerSeconds;
	if (Body && HasAuthority() && ShouldLingerOnLogout(UPTCombatLibrary::IsInCombat(Body), UPTCombatLibrary::IsDead(Body), Linger))
	{
		const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
		UE_LOG(LogPTGameplay, Log, TEXT("%s left in combat: the body stays for %.0f s"), *GetNameSafe(PS), Linger);
		Body->Tags.Add(MakeLingerTag(PS ? PS->GetCharacterId() : FGuid()));
		UnPossess();
		Body->SetLifeSpan(Linger);
		return;
	}
	Super::PawnLeavingGame();
}

FName APTPlayerController::MakeLingerTag(const FGuid& CharacterId)
{
	return FName(*FString::Printf(TEXT("PTLinger_%s"), *CharacterId.ToString(EGuidFormats::Digits)));
}

void APTPlayerController::ClientWasKicked_Implementation(const FText& KickReason)
{
	UE_LOG(LogPTGameplay, Log, TEXT("Sent away by the server: %s"), *KickReason.ToString());
	if (UPTSessionNotice* Notice = UPTSessionNotice::Get(this))
	{
		Notice->Set(KickReason);
	}
	Super::ClientWasKicked_Implementation(KickReason);
}

bool APTPlayerController::ShouldCloseDialogue(float DistanceWalked, float MaxDistance)
{
	return MaxDistance > 0.f && DistanceWalked > MaxDistance;
}

void APTPlayerController::CheckDialogueDistance()
{
	const APawn* Body = GetPawn();
	const float Walked = Body ? FVector::Dist2D(Body->GetActorLocation(), DialogueOpenedAt) : 0.f;
	if (!bDialogueOpen || !Body || ShouldCloseDialogue(Walked, GetDefault<UPTInteractionSettings>()->DialogueWalkAwayDistance))
	{
		GetWorldTimerManager().ClearTimer(DialogueWalkTimer);
		CloseDialogue();
	}
}

void APTPlayerController::OpenDialogue(const FPTDialogue& InDialogue, TFunction<void(int32)> OnPick)
{
	// Where the talk began: walking away from there closes the box (a box that follows another keeps the first place).
	if (const APawn* Body = GetPawn(); Body && !GetWorldTimerManager().IsTimerActive(DialogueWalkTimer))
	{
		DialogueOpenedAt = Body->GetActorLocation();
		GetWorldTimerManager().SetTimer(DialogueWalkTimer, this, &ThisClass::CheckDialogueDistance, 0.2f, true);
	}
	DialogueText = InDialogue.InitialText;
	Dialogue = InDialogue;
	DialoguePick = MoveTemp(OnPick);
	bDialogueOpen = true;
	OnDialogueChanged.Broadcast();
}

void APTPlayerController::CloseDialogue()
{
	if (bDialogueOpen)
	{
		bDialogueOpen = false;
		DialoguePick = nullptr;
		OnDialogueChanged.Broadcast();
	}
}

void APTPlayerController::PickDialogueOption(int32 Index)
{
	if (!bDialogueOpen || !Dialogue.Options.IsValidIndex(Index))
	{
		return;
	}
	// The box closes first: the answer may open the next one.
	const TFunction<void(int32)> Pick = MoveTemp(DialoguePick);
	CloseDialogue();
	if (Pick)
	{
		Pick(Index);
	}
}

// --- The first creature (equipe.md section 8) ---------------------------------------------------------------------

namespace PTStarterPrivate
{
	int32 OwnedCreatures(const APTPlayerState* PS)
	{
		return PS ? (PS->GetCreatureTeam() ? PS->GetCreatureTeam()->Num() : 0) + (PS->GetCreatureDepot() ? PS->GetCreatureDepot()->Num() : 0) : 0;
	}

	FText World(const TCHAR* Key)
	{
		return FText::FromStringTable(PTGameplayStringTables::World, Key);
	}
}

void APTPlayerController::ServerOfferStarter(AActor* Source)
{
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	if (!HasAuthority() || !Source || !PS || Settings->StarterSpecies.IsEmpty())
	{
		return;
	}
	StarterPoint = Source;
	if (PTStarter::Check(Settings->StarterSpecies, Settings->StarterSpecies[0], PS->HasCharacterFlag(PTStarter::ChosenFlag), PTStarterPrivate::OwnedCreatures(PS),
		/*bAtProfessor*/ true, PS->GetTrainerLevel(), Settings->StarterMaxTrainerLevel, FString()) == EPTStarterCheck::Ok)
	{
		ClientOfferStarter();
	}
	else
	{
		ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::StarterAlreadyHave));
	}
}

void APTPlayerController::ClientOfferStarter_Implementation()
{
	ShowStarterChoice();
}

void APTPlayerController::ShowStarterChoice()
{
	// The names are data: the species are loaded first (asynchronously), then the box opens.
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	const TArray<int32> Offered = GetDefault<UPTCreatureSettings>()->StarterSpecies;
	if (!Catalog || Offered.IsEmpty())
	{
		return;
	}
	Catalog->RequestSpecies(Offered, [WeakThis = TWeakObjectPtr<ThisClass>(this), Offered]()
	{
		ThisClass* Self = WeakThis.Get();
		UPTCreatureDataSubsystem* Loaded = Self ? UPTCreatureDataSubsystem::Get(Self) : nullptr;
		if (!Loaded)
		{
			return;
		}
		FPTDialogue Box;
		Box.Speaker = PTStarterPrivate::World(TEXT("Name.Npc_Professor"));
		Box.Body = PTStarterPrivate::World(TEXT("Starter.Choose"));
		for (const int32 SpeciesId : Offered)
		{
			const UPTSpeciesData* Species = Loaded->FindLoadedSpecies(SpeciesId);
			Box.Options.Add(FText::Format(PTStarterPrivate::World(TEXT("Starter.Option")), Species ? Species->GetDisplayName() : FText::AsNumber(SpeciesId)));
		}
		Box.Options.Add(PTStarterPrivate::World(TEXT("Starter.NotNow")));
		Self->OpenDialogue(Box, [WeakThis, Offered](int32 Index)
		{
			if (ThisClass* Picker = WeakThis.Get(); Picker && Offered.IsValidIndex(Index))
			{
				Picker->ShowStarterConfirm(Offered[Index]);
			}
		});
	});
}

void APTPlayerController::ShowStarterConfirm(int32 SpeciesId, bool bBadNickname)
{
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	const UPTSpeciesData* Species = Catalog ? Catalog->FindLoadedSpecies(SpeciesId) : nullptr;
	const FText Name = Species ? Species->GetDisplayName() : FText::AsNumber(SpeciesId);
	FPTDialogue Box;
	Box.Speaker = PTStarterPrivate::World(TEXT("Name.Npc_Professor"));
	Box.Body = bBadNickname ? PTStarterPrivate::World(TEXT("Starter.BadNickname")) : FText::Format(PTStarterPrivate::World(TEXT("Starter.Confirm")), Name);
	Box.bAskText = true;
	Box.TextHint = PTStarterPrivate::World(TEXT("Starter.NicknameHint"));
	Box.Options.Add(FText::Format(PTStarterPrivate::World(TEXT("Starter.Yes")), Name));
	Box.Options.Add(PTStarterPrivate::World(TEXT("Starter.Back")));
	OpenDialogue(Box, [WeakThis = TWeakObjectPtr<ThisClass>(this), SpeciesId](int32 Index)
	{
		ThisClass* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}
		if (Index == 0)
		{
			// Checked here first so a typo is answered in the box; the server checks it again.
			const FString Nickname = Self->GetDialogueText().TrimStartAndEnd();
			if (!PTStarter::IsValidNickname(Nickname))
			{
				Self->ShowStarterConfirm(SpeciesId, /*bBadNickname*/ true);
				return;
			}
			Self->ServerChooseStarter(SpeciesId, Nickname);
		}
		else
		{
			Self->ShowStarterChoice();
		}
	});
}

void APTPlayerController::PTLanguage(const FString& Culture)
{
	if (!PTLocalization::SetCulture(Culture))
	{
		UE_LOG(LogPTGameplay, Warning, TEXT("PTLanguage: '%s' is not one of the game's languages"), *Culture);
	}
}

void APTPlayerController::PTChooseStarter(int32 SpeciesId, const FString& Nickname)
{
	ServerChooseStarter(SpeciesId, Nickname);
}

void APTPlayerController::ServerChooseStarter_Implementation(int32 SpeciesId, const FString& Nickname)
{
	const FGameplayTag Action = PTNetTags::Net_Action_ChooseStarter;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	const AActor* Point = StarterPoint.Get();
	const APawn* Trainer = GetPawn();
	const bool bAtProfessor = Point && Trainer && !UPTCombatLibrary::IsDead(Trainer)
		&& FVector::Dist2D(Point->GetActorLocation(), Trainer->GetActorLocation()) <= Settings->StarterAccessDistance;
	const EPTStarterCheck Check = PS ? PTStarter::Check(Settings->StarterSpecies, SpeciesId, PS->HasCharacterFlag(PTStarter::ChosenFlag),
		PTStarterPrivate::OwnedCreatures(PS), bAtProfessor, PS->GetTrainerLevel(), Settings->StarterMaxTrainerLevel, Nickname) : EPTStarterCheck::NotOffered;
	if (Check == EPTStarterCheck::AlreadyChosen || Check == EPTStarterCheck::HasCreatures)
	{
		ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::StarterAlreadyHave)); // an honest "no": nothing changes
		return;
	}
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	if (Check != EPTStarterCheck::Ok || !Catalog || !Catalog->HasSpecies(SpeciesId))
	{
		RpcGuard->Reject(Action, PTStarter::LexToString(Check));
		return;
	}
	Catalog->RequestSpecies({ SpeciesId }, [WeakThis = TWeakObjectPtr<ThisClass>(this), SpeciesId, Nickname]()
	{
		ThisClass* Self = WeakThis.Get();
		APTPlayerState* State = Self ? Self->GetPlayerState<APTPlayerState>() : nullptr;
		UPTCreatureDataSubsystem* Loaded = Self ? UPTCreatureDataSubsystem::Get(Self) : nullptr;
		const UPTSpeciesData* Species = Loaded ? Loaded->FindLoadedSpecies(SpeciesId) : nullptr;
		// Checked again: two requests may have been waiting for the same load.
		if (!State || !Species || State->HasCharacterFlag(PTStarter::ChosenFlag) || PTStarterPrivate::OwnedCreatures(State) > 0)
		{
			return;
		}
		// The potential of every stat is rolled on the server and logged (F15), as for a capture.
		const UPTCreatureSettings* Config = GetDefault<UPTCreatureSettings>();
		UPTRandomSubsystem* Random = UPTRandomSubsystem::Get(Self);
		TArray<EPTPotentialTier> Potential;
		for (int32 Stat = 0; Stat < static_cast<int32>(EPTPotentialStat::Count); ++Stat)
		{
			const int32 Index = Random ? Random->RollWeighted(TEXT("Starter.Potential"), Config->CapturePotentialWeights,
				FString::Printf(TEXT("%s, species %d, stat %d"), *State->GetPlayerName(), SpeciesId, Stat)) : INDEX_NONE;
			Potential.Add(Index == INDEX_NONE ? EPTPotentialTier::Regular : static_cast<EPTPotentialTier>(FMath::Min(Index, static_cast<int32>(EPTPotentialTier::Count) - 1)));
		}
		const int32 Rival = PTStarter::Give(*State, *Species, Potential, Nickname, Config->StarterSpecies);
		if (Rival >= 0)
		{
			Self->ClientStarterResult(SpeciesId, Rival);
			State->GetQuests()->Notify(EPTQuestGoal::Event, TEXT("Starter"));
		}
	});
}

void APTPlayerController::ClientStarterResult_Implementation(int32 SpeciesId, int32 RivalSpeciesId)
{
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	if (!Catalog)
	{
		return;
	}
	TArray<int32> Wanted = { SpeciesId };
	if (RivalSpeciesId > 0)
	{
		Wanted.Add(RivalSpeciesId);
	}
	Catalog->RequestSpecies(Wanted, [WeakThis = TWeakObjectPtr<ThisClass>(this), SpeciesId, RivalSpeciesId]()
	{
		ThisClass* Self = WeakThis.Get();
		UPTCreatureDataSubsystem* Loaded = Self ? UPTCreatureDataSubsystem::Get(Self) : nullptr;
		if (!Loaded)
		{
			return;
		}
		const UPTSpeciesData* Mine = Loaded->FindLoadedSpecies(SpeciesId);
		const UPTSpeciesData* Theirs = Loaded->FindLoadedSpecies(RivalSpeciesId);
		FPTDialogue Box;
		Box.Speaker = PTStarterPrivate::World(TEXT("Name.Npc_Professor"));
		Box.Body = FText::Format(PTStarterPrivate::World(TEXT("Starter.Done")), Mine ? Mine->GetDisplayName() : FText::AsNumber(SpeciesId),
			PTStarterPrivate::World(TEXT("Name.Npc_Rival")), Theirs ? Theirs->GetDisplayName() : FText::GetEmpty());
		Box.Options.Add(FText::FromStringTable(FName(TEXT("PTUI")), TEXT("Dialogue.Ok")));
		Self->OpenDialogue(Box, [](int32) {});
	});
}

void APTPlayerController::ClientCaptureResult_Implementation(EPTCaptureResult Result, int32 CapturedSpeciesId)
{
	OnCaptureResult.Broadcast(Result, CapturedSpeciesId);
}

void APTPlayerController::PTForceCapture(int32 Result)
{
	ServerDebugForceCapture(Result);
}

void APTPlayerController::ServerDebugForceCapture_Implementation(int32 Result)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_ForceCapture;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	UPTCaptureSubsystem* Capture = UPTCaptureSubsystem::Get(this);
	if (!Capture || Result < 0 || Result > 2)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("forced capture result %d: 0, 1 or 2"), Result));
		return;
	}
	Capture->SetForcedResult(*this, Result);
	PTStaff::LogCommand(this, TEXT("ForceCapture"), Result == 1 ? TEXT("always succeed") : Result == 2 ? TEXT("always fail") : TEXT("roll as usual"));
}

// --- Evolution (M4, Vol. 2 ch. 12.3) -----------------------------------------------------------------------------------

void APTPlayerController::RequestEvolve(const FGuid& ItemInstanceId, const FGuid& CreatureInstanceId)
{
	ServerEvolve(ItemInstanceId, CreatureInstanceId);
}

void APTPlayerController::ServerEvolve_Implementation(FGuid ItemInstanceId, FGuid CreatureInstanceId)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Evolve;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	PTEvolution::TryEvolve(*this, ItemInstanceId, CreatureInstanceId, [WeakThis = TWeakObjectPtr<ThisClass>(this), Action](EPTEvolveResult Result, int32 FromSpeciesId, int32 ToSpeciesId)
	{
		ThisClass* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}
		if (Result == EPTEvolveResult::Invalid)
		{
			Self->RpcGuard->Reject(Action, TEXT("no such item or creature with the player"));
			return;
		}
		Self->ClientEvolveResult(Result, FromSpeciesId, ToSpeciesId); // Evolved, or an honest "no" that consumed nothing
	});
}

void APTPlayerController::RequestGrowCreature(const FGuid& InstanceId)
{
	ServerGrowCreature(InstanceId);
}

void APTPlayerController::ClientGrowthNotice_Implementation(uint8 Notice, int32 SpeciesId, int32 Step, int32 Missing)
{
	const EPTGrowthNotice Result = static_cast<EPTGrowthNotice>(Notice);
	OnGrowthNotice.Broadcast(Result, SpeciesId, Step, Missing);
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	const UPTSpeciesData* Species = Catalog ? Catalog->FindLoadedSpecies(SpeciesId) : nullptr;
	const FText Title = Species ? Species->GetDisplayName() : FText::FromStringTable(PTGameplayStringTables::World, TEXT("Growth.Title"));
	const TCHAR* Key = Result == EPTGrowthNotice::Grew ? TEXT("Growth.Grew")
		: Result == EPTGrowthNotice::AtMaximum ? TEXT("Growth.AtMaximum") : TEXT("Growth.NotEnoughCubes");
	FFormatNamedArguments Args;
	Args.Add(TEXT("Step"), FText::AsNumber(Step));
	Args.Add(TEXT("Missing"), FText::AsNumber(Missing));
	PushToast(EPTToastKind::Info, Title, FText::Format(FText::FromStringTable(PTGameplayStringTables::World, Key), Args));
}

void APTPlayerController::ServerGrowCreature_Implementation(const FGuid& InstanceId)
{
	const FGameplayTag Action = PTNetTags::Net_Action_GrowCreature;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	const FPTCreatureInstance* Found = Team ? Team->FindRecord(InstanceId) : nullptr;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	if (!Found || !Catalog)
	{
		RpcGuard->Reject(Action, TEXT("no such creature in the team"));
		return;
	}
	Catalog->RequestSpecies({ static_cast<int32>(Found->SpeciesId) }, [WeakThis = TWeakObjectPtr<ThisClass>(this), InstanceId]()
	{
		ThisClass* Self = WeakThis.Get();
		APTPlayerState* State = Self ? Self->GetPlayerState<APTPlayerState>() : nullptr;
		UPTCreatureTeamComponent* LoadedTeam = State ? State->GetCreatureTeam() : nullptr;
		UPTInventoryComponent* Inventory = State ? State->GetInventory() : nullptr;
		UPTCreatureDataSubsystem* Loaded = Self ? UPTCreatureDataSubsystem::Get(Self) : nullptr;
		const FPTCreatureInstance* Stored = LoadedTeam ? LoadedTeam->FindRecord(InstanceId) : nullptr;
		const UPTSpeciesData* Species = Stored && Loaded ? Loaded->FindLoadedSpecies(Stored->SpeciesId) : nullptr;
		if (!Self || !Stored || !Species || !Inventory)
		{
			return; // the player or creature left while its species loaded
		}
		const UPTGrowthSettings* Settings = GetDefault<UPTGrowthSettings>();
		const int32 Element = PTGrowth::ElementIndex(Species->Types, Settings->ElementOrder);
		if (Element == INDEX_NONE)
		{
			UE_LOG(LogPTGameplay, Error, TEXT("Growth: first type of species %d has no cube element"), Species->SpeciesId);
			return;
		}
		const int32 Cost = PTGrowth::CostOfNextStep(Stored->GrowthStep, *Settings);
		const int32 Tier = PTGrowth::BandOf(static_cast<int32>(Stored->GrowthStep) + 1, Settings->StepsPerBand);
		const int32 Cube = PTGrowth::CubeItemId(Element, Tier, Settings->FirstCubeItemId);
		const int32 Held = Inventory->CountCarried(Cube);
		const EPTGrowthCheck Check = PTGrowth::Check(true, Stored->GrowthStep, Settings->MaxSteps, Held, Cost);
		if (Check != EPTGrowthCheck::Ok)
		{
			const EPTGrowthNotice Notice = Check == EPTGrowthCheck::AtMaximum ? EPTGrowthNotice::AtMaximum : EPTGrowthNotice::NotEnoughCubes;
			Self->ClientGrowthNotice(static_cast<uint8>(Notice), Stored->SpeciesId, Stored->GrowthStep, FMath::Max(Cost - Held, 0));
			return;
		}
		if (Inventory->RemoveCarried(Cube, Cost) != EPTItemResult::Ok)
		{
			Self->ClientGrowthNotice(static_cast<uint8>(EPTGrowthNotice::NotEnoughCubes), Stored->SpeciesId, Stored->GrowthStep, Cost);
			return;
		}
		FPTCreatureInstance Copy = *Stored;
		++Copy.GrowthStep;
		Copy.CurrentHP *= PTGrowth::StatMultiplier(Copy.GrowthStep, Settings->StatBonusPerStep)
			/ PTGrowth::StatMultiplier(Stored->GrowthStep, Settings->StatBonusPerStep);
		LoadedTeam->ReplaceRecord(Copy);
		if (APTCreatureCharacter* Partner = State->GetActivePartner(); Partner && Partner->GetRecord() && Partner->GetRecord()->InstanceId == InstanceId)
		{
			Partner->RefreshRecord(Copy);
		}
		UE_LOG(LogPTGameplay, Log, TEXT("Growth: %s raised %s to step %d with %d of item %d"), *State->GetPlayerName(), *Copy.Describe(), Copy.GrowthStep, Cost, Cube);
		Self->ClientGrowthNotice(static_cast<uint8>(EPTGrowthNotice::Grew), Copy.SpeciesId, Copy.GrowthStep, 0);
	});
}

void APTPlayerController::ClientEvolveResult_Implementation(EPTEvolveResult Result, int32 FromSpeciesId, int32 ToSpeciesId)
{
	OnEvolveResult.Broadcast(Result, FromSpeciesId, ToSpeciesId);
}

// --- Move upgrades and the six equipped moves (M4) ---------------------------------------------------------------------

FGuid APTPlayerController::GetTeamSlotId(int32 TeamSlot) const
{
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const TArray<FPTCreatureInstance> Records = PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->GetRecords() : TArray<FPTCreatureInstance>();
	return Records.IsValidIndex(TeamSlot - 1) ? Records[TeamSlot - 1].InstanceId : FGuid();
}

void APTPlayerController::RequestUpgradeMove(const FGuid& CreatureInstanceId, int32 MoveId, EPTMovePath Path)
{
	ServerUpgradeMove(CreatureInstanceId, MoveId, Path);
}

void APTPlayerController::RequestRefundMove(const FGuid& CreatureInstanceId, int32 MoveId)
{
	ServerRefundMove(CreatureInstanceId, MoveId);
}

void APTPlayerController::RequestEquipMove(const FGuid& CreatureInstanceId, int32 Slot, int32 MoveId)
{
	ServerEquipMove(CreatureInstanceId, Slot, MoveId);
}

void APTPlayerController::PTUpgradeMove(int32 TeamSlot, int32 MoveId, const FString& Path)
{
	RequestUpgradeMove(GetTeamSlotId(TeamSlot), MoveId, Path.Equals(TEXT("A"), ESearchCase::IgnoreCase) ? EPTMovePath::A
		: Path.Equals(TEXT("B"), ESearchCase::IgnoreCase) ? EPTMovePath::B : EPTMovePath::None);
}

void APTPlayerController::PTRefundMove(int32 TeamSlot, int32 MoveId)
{
	RequestRefundMove(GetTeamSlotId(TeamSlot), MoveId);
}

void APTPlayerController::PTSetGuild(const FString& GuildId, const FString& Tag)
{
	ServerDebugSetGuild(GuildId.Equals(TEXT("none"), ESearchCase::IgnoreCase) ? FString() : GuildId, Tag);
}

void APTPlayerController::ServerDebugSetGuild_Implementation(const FString& GuildId, const FString& Tag)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_SetGuild;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	if (GuildId.Len() > 64 || Tag.Len() > 8)
	{
		RpcGuard->Reject(Action, TEXT("a guild id above 64 or a tag above 8 characters"));
		return;
	}
	if (APTPlayerState* PS = GetPlayerState<APTPlayerState>())
	{
		PTStaff::LogCommand(this, TEXT("SetGuild"), GuildId.IsEmpty() ? TEXT("none") : GuildId + TEXT(" ") + Tag);
		PS->SetGuild(GuildId, Tag, GuildId.IsEmpty() ? 0 : 1);
	}
}

void APTPlayerController::PTSetMove(int32 TeamSlot, int32 MoveSlot, int32 MoveId)
{
	RequestEquipMove(GetTeamSlotId(TeamSlot), MoveSlot - 1, MoveId);
}

void APTPlayerController::PTGiveMovePoints(int32 TeamSlot, int32 Points)
{
	ServerDebugGiveMovePoints(GetTeamSlotId(TeamSlot), Points);
}

void APTPlayerController::ClientMoveChangeResult_Implementation(EPTMoveChangeResult Result, int32 MoveId)
{
	OnMoveChangeResult.Broadcast(Result, MoveId);
}

void APTPlayerController::ChangeCreatureMoves(const FGameplayTag& Action, const FGuid& CreatureInstanceId, int32 MoveId, bool bMovesInPlay,
	TFunction<EPTMoveChangeResult(FPTCreatureInstance&, FPTMoveChangeRequest&)> Change)
{
	const APTPlayerState* OwnState = GetPlayerState<APTPlayerState>();
	const UPTCreatureTeamComponent* OwnTeam = OwnState ? OwnState->GetCreatureTeam() : nullptr;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	const FPTCreatureInstance* Found = OwnTeam ? OwnTeam->FindRecord(CreatureInstanceId) : nullptr;
	if (!Found || !Catalog)
	{
		RpcGuard->Reject(Action, TEXT("no such creature in the team"));
		return;
	}
	Catalog->RequestSpecies({ static_cast<int32>(Found->SpeciesId) }, [WeakThis = TWeakObjectPtr<ThisClass>(this), Action, CreatureInstanceId, MoveId, bMovesInPlay, Change]()
	{
		ThisClass* Self = WeakThis.Get();
		APTPlayerState* PS = Self ? Self->GetPlayerState<APTPlayerState>() : nullptr;
		UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
		UPTCreatureDataSubsystem* Loaded = Self ? UPTCreatureDataSubsystem::Get(Self) : nullptr;
		const FPTCreatureInstance* Stored = Team ? Team->FindRecord(CreatureInstanceId) : nullptr;
		const UPTSpeciesData* Species = Stored && Loaded ? Loaded->FindLoadedSpecies(Stored->SpeciesId) : nullptr;
		if (!Stored || !Species)
		{
			return; // the player or the creature left meanwhile
		}
		const UPTMoveUpgradeSettings* Settings = GetDefault<UPTMoveUpgradeSettings>();
		APTCreatureCharacter* Partner = PS->GetActivePartner();
		const bool bIsOut = Partner && Partner->GetRecord() && Partner->GetRecord()->InstanceId == CreatureInstanceId;
		const int32 MinLevel = PTMoveUpgrades::FindMoveMinLevel(*Species, *Stored, MoveId);
		FPTMoveChangeRequest Request;
		Request.bHasRecord = true;
		Request.bKnowsMove = MinLevel != INDEX_NONE;
		Request.MoveMinTrainerLevel = FMath::Max(MinLevel, 1);
		Request.TrainerLevel = PS->GetTrainerLevel();
		Request.bInCombat = UPTCombatLibrary::IsInCombat(Self->GetPawn()) || (bIsOut && UPTCombatLibrary::IsInCombat(Partner));
		Request.CurrentLevel = PTMoveUpgrades::GetLevel(*Stored, MoveId);
		Request.MaxLevel = Settings->MaxLevel;
		Request.AvailablePoints = PTMoveUpgrades::AvailablePoints(*Stored, Request.TrainerLevel, *Settings);

		FPTCreatureInstance Copy = *Stored;
		const EPTMoveChangeResult Result = Change(Copy, Request);
		if (Result == EPTMoveChangeResult::Invalid)
		{
			Self->RpcGuard->Reject(Action, *FString::Printf(TEXT("move %d: the creature doesn't know it, or the request makes no sense"), MoveId));
			return;
		}
		if (Result == EPTMoveChangeResult::Ok)
		{
			Team->ReplaceRecord(Copy);
			if (bIsOut)
			{
				// The creature that is out keeps fighting: its copy of the record follows and, when the moves in play
				// changed, its move abilities are granted again (no recall; the owner, F12 of 18/10).
				Partner->RefreshRecord(Copy);
				if (bMovesInPlay)
				{
					Partner->RegrantRecordMoves();
				}
			}
			UE_LOG(LogPTGameplay, Log, TEXT("%s: %s on move %d of %s"), *PS->GetPlayerName(), *Action.ToString(), MoveId, *Copy.Describe());
		}
		Self->ClientMoveChangeResult(Result, MoveId); // Ok, or an honest "no" that changed nothing
	});
}

void APTPlayerController::ServerUpgradeMove_Implementation(FGuid CreatureInstanceId, int32 MoveId, EPTMovePath Path)
{
	const FGameplayTag Action = PTNetTags::Net_Action_UpgradeMove;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	ChangeCreatureMoves(Action, CreatureInstanceId, MoveId, /*bMovesInPlay*/ false, [MoveId, Path](FPTCreatureInstance& Record, FPTMoveChangeRequest& Request)
	{
		const UPTMoveUpgradeSettings* Settings = GetDefault<UPTMoveUpgradeSettings>();
		Request.Path = Path;
		Request.bNextLevelHasChoice = PTMoveUpgrades::HasChoice(Request.CurrentLevel + 1, *Settings);
		const EPTMoveChangeResult Result = PTMoveUpgrades::CheckUpgrade(Request);
		if (Result == EPTMoveChangeResult::Ok)
		{
			PTMoveUpgrades::ApplyUpgrade(Record, MoveId, Path, *Settings);
		}
		return Result;
	});
}

void APTPlayerController::ServerRefundMove_Implementation(FGuid CreatureInstanceId, int32 MoveId)
{
	const FGameplayTag Action = PTNetTags::Net_Action_RefundMove;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	ChangeCreatureMoves(Action, CreatureInstanceId, MoveId, /*bMovesInPlay*/ false, [WeakThis = TWeakObjectPtr<ThisClass>(this), MoveId](FPTCreatureInstance& Record, FPTMoveChangeRequest& Request)
	{
		const ThisClass* Self = WeakThis.Get();
		const APTPlayerState* PS = Self ? Self->GetPlayerState<APTPlayerState>() : nullptr;
		UPTWalletComponent* Wallet = PS ? PS->GetWallet() : nullptr;
		Request.RefundCost = GetDefault<UPTMoveUpgradeSettings>()->RefundCostPerLevel * Request.CurrentLevel;
		Request.Money = Wallet ? Wallet->GetBalance() : 0;
		const EPTMoveChangeResult Result = PTMoveUpgrades::CheckRefund(Request);
		if (Result != EPTMoveChangeResult::Ok)
		{
			return Result;
		}
		// The money first: a refund that could not be paid changes nothing.
		if (Request.RefundCost > 0 && (!Wallet || !Wallet->Spend(Request.RefundCost, TEXT("move refund"))))
		{
			return EPTMoveChangeResult::NoMoney;
		}
		PTMoveUpgrades::ApplyRefund(Record, MoveId);
		return EPTMoveChangeResult::Ok;
	});
}

void APTPlayerController::ServerEquipMove_Implementation(FGuid CreatureInstanceId, int32 Slot, int32 MoveId)
{
	const FGameplayTag Action = PTNetTags::Net_Action_EquipMove;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	ChangeCreatureMoves(Action, CreatureInstanceId, MoveId, /*bMovesInPlay*/ true, [Slot, MoveId](FPTCreatureInstance& Record, FPTMoveChangeRequest& Request)
	{
		Request.Slot = Slot;
		Request.bEmptySlot = MoveId == 0;
		Request.bFirstSlotFixed = GetDefault<UPTMoveUpgradeSettings>()->bFirstSlotFixed;
		Request.bFirstSlotEmpty = Record.EquippedMoves[0] == 0;
		Request.bMoveInFirstSlot = MoveId != 0 && Record.EquippedMoves[0] == MoveId;
		const EPTMoveChangeResult Result = PTMoveUpgrades::CheckEquip(Request);
		if (Result == EPTMoveChangeResult::Ok)
		{
			PTMoveUpgrades::ApplyEquip(Record, Slot, MoveId);
		}
		return Result;
	});
}

void APTPlayerController::ServerDebugGiveMovePoints_Implementation(FGuid CreatureInstanceId, int32 Points)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_GiveMovePoints;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	const FPTCreatureInstance* Stored = Team ? Team->FindRecord(CreatureInstanceId) : nullptr;
	const int32 MaxBonus = GetDefault<UPTMoveUpgradeSettings>()->MaxBonusPoints;
	if (!Stored || Points < 1 || Points > MaxBonus)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("%d points: no such creature in the team, or outside 1..%d"), Points, MaxBonus));
		return;
	}
	FPTCreatureInstance Copy = *Stored;
	Copy.BonusMovePoints = static_cast<uint16>(FMath::Min<int32>(Copy.BonusMovePoints + Points, MaxBonus));
	Team->ReplaceRecord(Copy);
	if (APTCreatureCharacter* Partner = PS->GetActivePartner())
	{
		Partner->RefreshRecord(Copy);
	}
	PTStaff::LogCommand(this, TEXT("GiveMovePoints"), FString::Printf(TEXT("%d to %s (now %d bonus points)"), Points, *Copy.Describe(), Copy.BonusMovePoints));
}

// --- The creature index and shiny (M4) ---------------------------------------------------------------------------------

void APTPlayerController::MakeDungeonNotice(uint8 Notice, FName DungeonId, int32 Wave, int32 Waves, int64 Xp, int32 ItemCount, FText& OutTitle, FText& OutBody)
{
	const FPTDungeonDef* Dungeon = GetDefault<UPTDungeonSettings>()->Find(DungeonId);
	OutTitle = Dungeon ? FText::FromStringTable(PTGameplayStringTables::World, Dungeon->NameKey) : FText::GetEmpty();
	const TCHAR* Key = TEXT("Dungeon.Wave");
	switch (static_cast<EPTDungeonNotice>(Notice))
	{
	case EPTDungeonNotice::Wave: Key = Wave >= Waves ? TEXT("Dungeon.Boss") : TEXT("Dungeon.Wave"); break;
	case EPTDungeonNotice::Won: Key = ItemCount > 0 ? TEXT("Dungeon.WonItem") : TEXT("Dungeon.Won"); break;
	case EPTDungeonNotice::Lost: Key = TEXT("Dungeon.Lost"); break;
	case EPTDungeonNotice::NoCreature: Key = TEXT("Trainer.NoCreature"); break;
	case EPTDungeonNotice::NoEnergy: Key = TEXT("Dungeon.NoEnergy"); break;
	case EPTDungeonNotice::NextRoom: Key = TEXT("Dungeon.NextRoom"); break;
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Wave"), FText::AsNumber(Wave));
	Args.Add(TEXT("Waves"), FText::AsNumber(Waves));
	Args.Add(TEXT("Xp"), FText::AsNumber(Xp));
	OutBody = FText::Format(FText::FromStringTable(PTGameplayStringTables::World, Key), Args);
}

void APTPlayerController::ClientDungeonNotice_Implementation(uint8 Notice, FName DungeonId, int32 Wave, int32 Waves, int64 Xp, int32 ItemCount)
{
	LastDungeonNotice = Notice;
	FText Title;
	FText Body;
	MakeDungeonNotice(Notice, DungeonId, Wave, Waves, Xp, ItemCount, Title, Body);
	PushToast(static_cast<EPTDungeonNotice>(Notice) == EPTDungeonNotice::Won ? EPTToastKind::Quest : EPTToastKind::Info, Title, Body);
}

void APTPlayerController::ClientDungeonRoom_Implementation(FVector_NetQuantize Location, bool bShow)
{
	if (DungeonRoomMarkerLoad.IsValid())
	{
		DungeonRoomMarkerLoad->CancelHandle();
		DungeonRoomMarkerLoad.Reset();
	}
	if (DungeonRoomMarker)
	{
		DungeonRoomMarker->SetAutoDestroy(true);
		DungeonRoomMarker->Deactivate();
		DungeonRoomMarker = nullptr;
	}
	const FPTMoveVfxKindSystem* KindSystem = GetDefault<UPTMoveVfxSettings>()->FindSystem(EPTMoveVfxKind::Aura);
	if (!bShow || !KindSystem || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// A column of rising light on the room's middle, in the dungeon's marker colour: the Aura effect, bigger.
	const TSoftObjectPtr<UNiagaraSystem> System = KindSystem->System;
	const FVector Where = Location;
	DungeonRoomMarkerLoad = UAssetManager::GetStreamableManager().RequestAsyncLoad(System.ToSoftObjectPath(),
		FStreamableDelegate::CreateWeakLambda(this, [this, System, Where]()
		{
			UWorld* World = GetWorld();
			if (!World || World->bIsTearingDown || !System.Get())
			{
				return;
			}
			DungeonRoomMarker = UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, System.Get(), Where, FRotator::ZeroRotator,
				FVector(3.f, 3.f, 2.f), /*bAutoDestroy*/ false);
			if (DungeonRoomMarker)
			{
				DungeonRoomMarker->SetVariableLinearColor(TEXT("User.Color"), GetDefault<UPTDungeonSettings>()->RoomMarkerColor);
			}
		}));
}

void APTPlayerController::RequestDexRegister(int32 SpeciesId)
{
	ServerDexRegister(SpeciesId);
}

void APTPlayerController::ServerDexRegister_Implementation(int32 SpeciesId)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_DexRegister;
	if (!RpcGuard->CheckRateLimit(Tag))
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTDexComponent* Dex = PS ? PS->GetDex() : nullptr;
	// Only a species this character caught pays (the owner, 18/10: seeing it is not enough).
	if (!Dex || !Dex->IsCaught(SpeciesId))
	{
		RpcGuard->Reject(Tag, *FString::Printf(TEXT("species %d was never caught by this character"), SpeciesId));
		return;
	}
	if (Dex->MarkRegistered(SpeciesId))
	{
		PS->GetSeasonPass()->Notify(TEXT("Dex"), FName(*FString::FromInt(SpeciesId)));
		const int64 Xp = GetDefault<UPTDexSettings>()->GetRegisterXp(SpeciesId);
		UE_LOG(LogPTGameplay, Log, TEXT("Dex: %s registered species %d (+%lld experience)"), *PS->GetPlayerName(), SpeciesId, Xp);
		if (Xp > 0)
		{
			PS->AddTrainerXp(Xp, TEXT("dex"));
		}
	}
}

void APTPlayerController::RequestChat(EPTChatChannel Channel, const FString& Target, const FString& Text)
{
	ServerChat(static_cast<uint8>(Channel), Target, Text);
}

void APTPlayerController::RequestChatLine(EPTChatChannel Channel, const FString& Line)
{
	FString Name;
	FString Text;
	const FString Trimmed = Line.TrimStartAndEnd();
	// The party's commands of the box, until the group panel has its buttons (ui.md 9.1).
	if (Trimmed.StartsWith(TEXT("/invite "), ESearchCase::IgnoreCase))
	{
		RequestPartyInvite(Trimmed.RightChop(8));
	}
	else if (Trimmed.StartsWith(TEXT("/kick "), ESearchCase::IgnoreCase))
	{
		RequestPartyKick(Trimmed.RightChop(6));
	}
	else if (Trimmed.StartsWith(TEXT("/lead "), ESearchCase::IgnoreCase))
	{
		RequestPartyLead(Trimmed.RightChop(6));
	}
	else if (Trimmed.Equals(TEXT("/leave"), ESearchCase::IgnoreCase))
	{
		RequestPartyLeave();
	}
	// Megaphones (ui.md 2.8), until the compose screen is built: "/shout" the simple one, "/announce" the region's.
	else if (Trimmed.StartsWith(TEXT("/gold "), ESearchCase::IgnoreCase))
	{
		const TArray<FPTMegaphoneTier>& Tiers = GetDefault<UPTMegaphoneSettings>()->Tiers;
		const FPTMegaphoneTier* Tier = Tiers.FindByPredicate([](const FPTMegaphoneTier& Each) { return Each.bServerWide; });
		ServerAnnounce(Tier ? Tier->ItemId : 0, Trimmed.RightChop(6));
	}
	else if (Trimmed.StartsWith(TEXT("/shout "), ESearchCase::IgnoreCase) || Trimmed.StartsWith(TEXT("/announce "), ESearchCase::IgnoreCase))
	{
		const bool bRegion = Trimmed.StartsWith(TEXT("/announce "), ESearchCase::IgnoreCase);
		const TArray<FPTMegaphoneTier>& Tiers = GetDefault<UPTMegaphoneSettings>()->Tiers;
		const FPTMegaphoneTier* Tier = Tiers.FindByPredicate([bRegion](const FPTMegaphoneTier& Each) { return (Each.RibbonSeconds > 0.f) == bRegion && !Each.bServerWide; });
		ServerAnnounce(Tier ? Tier->ItemId : 0, Trimmed.RightChop(bRegion ? 10 : 7));
	}
	// The Market (night item 7), until its screen: /sell <item> <count> <price>, /market [item], /mine, /buy <n>, /unsell <n>.
	else if (Trimmed.StartsWith(TEXT("/sell "), ESearchCase::IgnoreCase))
	{
		TArray<FString> Words;
		Trimmed.RightChop(6).ParseIntoArrayWS(Words);
		const int32 ItemId = Words.Num() >= 3 ? ResolveTypedItem(FString::Join(TArrayView<const FString>(Words).Slice(0, Words.Num() - 2), TEXT(" "))) : 0;
		ServerMarketSell(ItemId, Words.Num() >= 3 ? FCString::Atoi(*Words[Words.Num() - 2]) : 0, Words.Num() >= 3 ? FCString::Atoi64(*Words.Last()) : 0);
	}
	else if (Trimmed.Equals(TEXT("/market"), ESearchCase::IgnoreCase) || Trimmed.StartsWith(TEXT("/market "), ESearchCase::IgnoreCase))
	{
		const FString Typed = Trimmed.RightChop(7).TrimStartAndEnd();
		ServerMarketSearch(Typed.IsEmpty() ? 0 : ResolveTypedItem(Typed), false);
	}
	else if (Trimmed.Equals(TEXT("/mine"), ESearchCase::IgnoreCase))
	{
		ServerMarketSearch(0, true);
	}
	else if (Trimmed.StartsWith(TEXT("/buy "), ESearchCase::IgnoreCase))
	{
		ServerMarketBuy(FCString::Atoi(*Trimmed.RightChop(5)));
	}
	else if (Trimmed.StartsWith(TEXT("/unsell "), ESearchCase::IgnoreCase))
	{
		ServerMarketCancel(FCString::Atoi(*Trimmed.RightChop(8)));
	}
	else if (Trimmed.StartsWith(TEXT("/g "), ESearchCase::IgnoreCase))
	{
		RequestChat(EPTChatChannel::Guild, FString(), Trimmed.RightChop(3));
	}
	else if (PTSocial::ParseWhisper(Line, Name, Text))
	{
		RequestChat(EPTChatChannel::Whisper, Name, Text);
	}
	else if (!Line.TrimStartAndEnd().IsEmpty())
	{
		RequestChat(Channel, FString(), Line);
	}
}

void APTPlayerController::OpenMegaphoneCompose(int32 MegaphoneItemId)
{
	const UPTMegaphoneSettings* Settings = GetDefault<UPTMegaphoneSettings>();
	const FPTMegaphoneTier* Tier = Settings->FindTier(MegaphoneItemId);
	if (!Tier)
	{
		return;
	}
	const TCHAR* Reach = Tier->bServerWide ? TEXT("Megaphone.Compose.ReachServer") : Tier->RibbonSeconds > 0.f ? TEXT("Megaphone.Compose.ReachRegion") : TEXT("Megaphone.Compose.ReachChat");
	FPTDialogue Box;
	Box.Speaker = FText::FromStringTable(PTGameplayStringTables::World, TEXT("Megaphone.Compose.Title"));
	Box.Body = FText::Format(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Megaphone.Compose.Body")),
		FText::FromStringTable(PTGameplayStringTables::World, Reach), FText::AsNumber(Tier->MaxLetters), FText::AsNumber(FMath::RoundToInt(Settings->CooldownSeconds / 60.f)));
	Box.bAskText = true;
	Box.TextHint = FText::Format(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Megaphone.Compose.Hint")), FText::AsNumber(Tier->MaxLetters));
	Box.Options = { FText::FromStringTable(PTGameplayStringTables::World, TEXT("Megaphone.Compose.Send")),
		FText::FromStringTable(PTGameplayStringTables::World, TEXT("Megaphone.Compose.Cancel")) };
	OpenDialogue(Box, [WeakThis = TWeakObjectPtr<ThisClass>(this), MegaphoneItemId](int32 Pick)
	{
		ThisClass* Self = WeakThis.Get();
		const FString Text = Self ? Self->GetDialogueText().TrimStartAndEnd() : FString();
		if (Self && Pick == 0 && !Text.IsEmpty())
		{
			Self->ServerAnnounce(MegaphoneItemId, Text); // the server checks the rules and answers with a notice
		}
	});
}

int32 APTPlayerController::ResolveTypedItem(const FString& Typed) const
{
	const FString Clean = Typed.TrimStartAndEnd();
	if (Clean.IsNumeric())
	{
		return FCString::Atoi(*Clean);
	}
	const UPTItemSubsystem* Items = UPTItemSubsystem::Get(this);
	const UPTItemCatalog* Catalog = Items ? Items->GetCatalog() : nullptr;
	if (!Catalog)
	{
		return 0;
	}
	for (const FPTItemDefinition& Item : Catalog->Items)
	{
		if (Item.Key.ToString().Equals(Clean, ESearchCase::IgnoreCase) || Item.GetDisplayName().ToString().Equals(Clean, ESearchCase::IgnoreCase))
		{
			return Item.ItemId;
		}
	}
	return 0;
}

void APTPlayerController::ServerMarketSell_Implementation(int32 ItemId, int32 Count, int64 Price)
{
	if (!RpcGuard->CheckRateLimit(PTNetTags::Net_Action_MarketSell))
	{
		return;
	}
	UPTMarketSubsystem* Market = UPTMarketSubsystem::Get(this);
	if (!Market)
	{
		ClientMarket(static_cast<uint8>(EPTMarketNotice::NotTradeable), TArray<FPTMarketLine>());
		return;
	}
	Market->Sell(*this, ItemId, Count, Price, [WeakThis = TWeakObjectPtr<APTPlayerController>(this)](EPTMarketNotice Answer)
	{
		if (WeakThis.IsValid())
		{
			WeakThis->ClientMarket(static_cast<uint8>(Answer), TArray<FPTMarketLine>());
		}
	});
}

void APTPlayerController::ServerMarketSearch_Implementation(int32 ItemId, bool bMine)
{
	if (!RpcGuard->CheckRateLimit(PTNetTags::Net_Action_MarketSearch))
	{
		return;
	}
	UPTMarketSubsystem* Market = UPTMarketSubsystem::Get(this);
	const auto Answer = [WeakThis = TWeakObjectPtr<APTPlayerController>(this), bMine](const TArray<FPTMarketLine>& Lines)
	{
		if (APTPlayerController* Self = WeakThis.Get())
		{
			Self->LastMarketLines = Lines;
			Self->ClientMarket(static_cast<uint8>(bMine ? EPTMarketNotice::Mine : EPTMarketNotice::Results), Lines);
		}
	};
	if (!Market)
	{
		Answer(TArray<FPTMarketLine>());
		return;
	}
	if (bMine)
	{
		Market->LinesOf(*this, Answer);
		return;
	}
	Market->Search(ItemId, Answer);
}

void APTPlayerController::ServerMarketBuy_Implementation(int32 LineNumber)
{
	if (!RpcGuard->CheckRateLimit(PTNetTags::Net_Action_MarketBuy))
	{
		return;
	}
	UPTMarketSubsystem* Market = UPTMarketSubsystem::Get(this);
	if (!Market || !LastMarketLines.IsValidIndex(LineNumber - 1))
	{
		ClientMarket(static_cast<uint8>(EPTMarketNotice::NotFound), TArray<FPTMarketLine>());
		return;
	}
	Market->Buy(*this, LastMarketLines[LineNumber - 1], [WeakThis = TWeakObjectPtr<APTPlayerController>(this)](EPTMarketNotice Answer)
	{
		if (WeakThis.IsValid())
		{
			WeakThis->ClientMarket(static_cast<uint8>(Answer), TArray<FPTMarketLine>());
		}
	});
}

void APTPlayerController::ServerMarketCancel_Implementation(int32 LineNumber)
{
	if (!RpcGuard->CheckRateLimit(PTNetTags::Net_Action_MarketCancel))
	{
		return;
	}
	UPTMarketSubsystem* Market = UPTMarketSubsystem::Get(this);
	if (!Market || !LastMarketLines.IsValidIndex(LineNumber - 1))
	{
		ClientMarket(static_cast<uint8>(EPTMarketNotice::NotFound), TArray<FPTMarketLine>());
		return;
	}
	Market->Cancel(*this, LastMarketLines[LineNumber - 1].Id, [WeakThis = TWeakObjectPtr<APTPlayerController>(this)](EPTMarketNotice Answer)
	{
		if (WeakThis.IsValid())
		{
			WeakThis->ClientMarket(static_cast<uint8>(Answer), TArray<FPTMarketLine>());
		}
	});
}

void APTPlayerController::ServerMailSend_Implementation(const FString& ToName, const FString& Subject, const FString& Body, int64 Money,
	const TArray<FPTMailLine>& Lines)
{
	if (!RpcGuard->CheckRateLimit(PTNetTags::Net_Action_MailSend))
	{
		return;
	}
	UPTExchangeSubsystem* Exchange = UPTExchangeSubsystem::Get(this);
	if (!Exchange)
	{
		ClientExchange(static_cast<uint8>(EPTExchangeNotice::Offline));
		return;
	}
	Exchange->SendMail(*this, ToName.Left(32), Subject.Left(64), Body.Left(600), Money, Lines, [WeakThis = TWeakObjectPtr<APTPlayerController>(this)](EPTExchangeNotice Answer)
	{
		if (WeakThis.IsValid())
		{
			WeakThis->ClientExchange(static_cast<uint8>(Answer));
		}
	});
}

void APTPlayerController::ServerMailTake_Implementation(FGuid MailId)
{
	if (!RpcGuard->CheckRateLimit(PTNetTags::Net_Action_MailTake))
	{
		return;
	}
	UPTExchangeSubsystem* Exchange = UPTExchangeSubsystem::Get(this);
	if (!Exchange)
	{
		ClientExchange(static_cast<uint8>(EPTExchangeNotice::Offline));
		return;
	}
	Exchange->TakeMail(*this, MailId, [WeakThis = TWeakObjectPtr<APTPlayerController>(this)](EPTExchangeNotice Answer)
	{
		if (WeakThis.IsValid())
		{
			WeakThis->ClientExchange(static_cast<uint8>(Answer));
		}
	});
}

void APTPlayerController::ServerGuildDonate_Implementation(int32 Tier)
{
	if (!RpcGuard->CheckRateLimit(PTNetTags::Net_Action_GuildDonate))
	{
		return;
	}
	UPTExchangeSubsystem* Exchange = UPTExchangeSubsystem::Get(this);
	if (!Exchange)
	{
		ClientExchange(static_cast<uint8>(EPTExchangeNotice::Offline));
		return;
	}
	Exchange->Donate(*this, Tier, [WeakThis = TWeakObjectPtr<APTPlayerController>(this)](EPTExchangeNotice Answer)
	{
		if (WeakThis.IsValid())
		{
			WeakThis->ClientExchange(static_cast<uint8>(Answer));
		}
	});
}

void APTPlayerController::ClientExchange_Implementation(uint8 Notice)
{
	if (Notice == 0 || Notice >= static_cast<uint8>(EPTExchangeNotice::Count))
	{
		return;
	}
	const EPTExchangeNotice Answer = static_cast<EPTExchangeNotice>(Notice);
	OnExchange.Broadcast(Answer);
	PushToast(EPTToastKind::Mail, FText::FromStringTable(TEXT("PTUI"), TEXT("Exchange.Title")),
		FText::FromStringTable(TEXT("PTUI"), FString(TEXT("Exchange.")) + StaticEnum<EPTExchangeNotice>()->GetNameStringByValue(Notice)));
}

void APTPlayerController::ClientOpenMarket_Implementation()
{
	ShowMarketScreen(true);
}

void APTPlayerController::ClientMarket_Implementation(uint8 Notice, const TArray<FPTMarketLine>& Lines)
{
	if (Notice == 0 || Notice >= static_cast<uint8>(EPTMarketNotice::Count))
	{
		return;
	}
	const EPTMarketNotice Answer = static_cast<EPTMarketNotice>(Notice);
	OnMarket.Broadcast(Answer, Lines);
	const FString Key = FString(TEXT("Market.")) + StaticEnum<EPTMarketNotice>()->GetNameStringByValue(Notice);
	const FText Title = FText::FromStringTable(TEXT("PTUI"), TEXT("Market.Title"));
	const bool bList = Answer == EPTMarketNotice::Results || Answer == EPTMarketNotice::Mine;
	if (!bList)
	{
		PushToast(EPTToastKind::Info, Title, FText::FromStringTable(TEXT("PTUI"), Key));
		return;
	}
	// The lines, numbered, in the chat's Trade tab (what /buy and /unsell take).
	const FString From = Title.ToString();
	OnChat.Broadcast(EPTChatChannel::Trade, From, FString(), FText::Format(FText::FromStringTable(TEXT("PTUI"), Key), FText::AsNumber(Lines.Num())).ToString());
	const UPTItemSubsystem* Items = UPTItemSubsystem::Get(this);
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		const FPTItemDefinition* Item = Items ? Items->FindItem(Lines[Index].ItemId) : nullptr;
		const FText Name = Item ? Item->GetDisplayName() : FText::AsNumber(Lines[Index].ItemId);
		OnChat.Broadcast(EPTChatChannel::Trade, From, FString(), FText::Format(FText::FromStringTable(TEXT("PTUI"), TEXT("Market.Line")),
			FText::AsNumber(Index + 1), Name, FText::AsNumber(Lines[Index].Count), FText::AsNumber(Lines[Index].Price),
			FText::AsCultureInvariant(Lines[Index].SellerName)).ToString());
	}
}

void APTPlayerController::RequestPartyInvite(const FString& Name)
{
	ServerPartyInvite(Name);
}

void APTPlayerController::RequestPartyAnswer(bool bAccept)
{
	ServerPartyAnswer(bAccept);
}

void APTPlayerController::RequestPartyLeave()
{
	ServerPartyLeave();
}

void APTPlayerController::RequestPartyKick(const FString& Name)
{
	ServerPartyKick(Name);
}

namespace PTSocialActions
{
	/** The longest name a social request carries: longer is not a name a player typed. */
	constexpr int32 MaxNameLength = 40;
}

void APTPlayerController::ServerAnnounce_Implementation(int32 MegaphoneItemId, const FString& Text)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_Announce;
	if (!RpcGuard->CheckRateLimit(Tag))
	{
		return;
	}
	const UPTMegaphoneSettings* Settings = GetDefault<UPTMegaphoneSettings>();
	const FPTMegaphoneTier* Tier = Settings->FindTier(MegaphoneItemId);
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	if (!Tier || Text.Len() > 1000 || !Inventory)
	{
		RpcGuard->Reject(Tag, *FString::Printf(TEXT("item %d is not a megaphone, or a line of %d characters"), MegaphoneItemId, Text.Len()));
		return;
	}
	const FGuid Unit = FindCarriedItem(MegaphoneItemId);
	if (!Unit.IsValid())
	{
		ClientSocialNotice(static_cast<uint8>(EPTSocialNotice::MegaphoneNone), FString());
		return;
	}
	const FString Clean = PTSocial::CleanMessage(Text, Tier->MaxLetters + 1);
	const EPTSocialNotice Check = PTMegaphone::Check(Clean, Tier->MaxLetters, GetWorld()->GetTimeSeconds() - LastAnnounceTime, Settings->CooldownSeconds, Settings->BlockedWords);
	if (Check != EPTSocialNotice::Count)
	{
		ClientSocialNotice(static_cast<uint8>(Check), FString());
		return;
	}
	UPTSocialSubsystem* Social = GetWorld()->GetSubsystem<UPTSocialSubsystem>();
	if (!Social || Inventory->RemoveItem(Unit, 1) != EPTItemResult::Ok)
	{
		return;
	}
	LastAnnounceTime = GetWorld()->GetTimeSeconds();
	const float Wait = Social->Announce(*this, *Tier, Clean);
	if (Wait > 0.5f)
	{
		ClientSocialNotice(static_cast<uint8>(EPTSocialNotice::MegaphoneQueued), FString::FromInt(FMath::CeilToInt(Wait)));
	}
}

void APTPlayerController::ServerChat_Implementation(uint8 Channel, const FString& Target, const FString& Text)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_Chat;
	if (!RpcGuard->CheckRateLimit(Tag))
	{
		return;
	}
	// The megaphone's channel is the server's (Net.Action.Announce), never a line a client writes.
	if (Channel >= static_cast<uint8>(EPTChatChannel::Count) || Channel == static_cast<uint8>(EPTChatChannel::Announce) || Target.Len() > PTSocialActions::MaxNameLength)
	{
		RpcGuard->Reject(Tag, *FString::Printf(TEXT("channel %d or a target of %d characters"), Channel, Target.Len()));
		return;
	}
	// A channel a player adds is written to only by those who added it (the box shows its tab only then).
	if (const uint8 Bit = PTSocial::OptionalChannelBit(static_cast<EPTChatChannel>(Channel)); Bit != 0)
	{
		const APTPlayerState* Writer = GetPlayerState<APTPlayerState>();
		if (!Writer || (Writer->GetChatChannels() & Bit) == 0)
		{
			RpcGuard->Reject(Tag, *FString::Printf(TEXT("channel %d was not added by this character"), Channel));
			return;
		}
	}
	const FString Clean = PTSocial::CleanMessage(Text, GetDefault<UPTSocialSettings>()->MaxChatLength);
	if (Clean.IsEmpty())
	{
		RpcGuard->Reject(Tag, *FString::Printf(TEXT("an empty line or one of %d characters"), Text.Len()));
		return;
	}
	if (UPTSocialSubsystem* Social = GetWorld()->GetSubsystem<UPTSocialSubsystem>())
	{
		Social->Chat(*this, static_cast<EPTChatChannel>(Channel), Target, Clean);
	}
}

void APTPlayerController::ServerPartyInvite_Implementation(const FString& Name)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_PartyInvite;
	if (!RpcGuard->CheckRateLimit(Tag))
	{
		return;
	}
	if (Name.Len() > PTSocialActions::MaxNameLength)
	{
		RpcGuard->Reject(Tag, *FString::Printf(TEXT("a name of %d characters"), Name.Len()));
		return;
	}
	if (UPTSocialSubsystem* Social = GetWorld()->GetSubsystem<UPTSocialSubsystem>())
	{
		Social->Invite(*this, Name);
	}
}

void APTPlayerController::ServerPartyAnswer_Implementation(bool bAccept)
{
	if (!RpcGuard->CheckRateLimit(PTNetTags::Net_Action_PartyAnswer))
	{
		return;
	}
	if (UPTSocialSubsystem* Social = GetWorld()->GetSubsystem<UPTSocialSubsystem>())
	{
		Social->Answer(*this, bAccept);
	}
}

void APTPlayerController::ServerPartyLeave_Implementation()
{
	if (!RpcGuard->CheckRateLimit(PTNetTags::Net_Action_PartyLeave))
	{
		return;
	}
	if (UPTSocialSubsystem* Social = GetWorld()->GetSubsystem<UPTSocialSubsystem>())
	{
		Social->Leave(*this);
	}
}

void APTPlayerController::ServerPartyKick_Implementation(const FString& Name)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_PartyKick;
	if (!RpcGuard->CheckRateLimit(Tag))
	{
		return;
	}
	if (Name.Len() > PTSocialActions::MaxNameLength)
	{
		RpcGuard->Reject(Tag, *FString::Printf(TEXT("a name of %d characters"), Name.Len()));
		return;
	}
	if (UPTSocialSubsystem* Social = GetWorld()->GetSubsystem<UPTSocialSubsystem>())
	{
		Social->Kick(*this, Name);
	}
}

void APTPlayerController::RequestPartyLead(const FString& Name)
{
	ServerPartyLead(Name);
}

void APTPlayerController::ServerPartyLead_Implementation(const FString& Name)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_PartyLead;
	if (!RpcGuard->CheckRateLimit(Tag))
	{
		return;
	}
	if (Name.Len() > PTSocialActions::MaxNameLength)
	{
		RpcGuard->Reject(Tag, *FString::Printf(TEXT("a name of %d characters"), Name.Len()));
		return;
	}
	if (UPTSocialSubsystem* Social = GetWorld()->GetSubsystem<UPTSocialSubsystem>())
	{
		Social->Promote(*this, Name);
	}
}

void APTPlayerController::ServerPartyOptions_Implementation(uint8 Bits)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_PartyOptions;
	if (!RpcGuard->CheckRateLimit(Tag))
	{
		return;
	}
	if ((Bits & ~PTPartyOption::All) != 0)
	{
		RpcGuard->Reject(Tag, *FString::Printf(TEXT("party options %d"), Bits));
		return;
	}
	if (UPTSocialSubsystem* Social = GetWorld()->GetSubsystem<UPTSocialSubsystem>())
	{
		Social->SetPartyOptions(*this, Bits);
	}
}

void APTPlayerController::RequestChatChannel(EPTChatChannel Channel, bool bJoin)
{
	ServerChatChannel(static_cast<uint8>(Channel), bJoin);
}

void APTPlayerController::ServerChatChannel_Implementation(uint8 Channel, bool bJoin)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_ChatChannel;
	if (!RpcGuard->CheckRateLimit(Tag))
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const uint8 Bit = Channel < static_cast<uint8>(EPTChatChannel::Count) ? PTSocial::OptionalChannelBit(static_cast<EPTChatChannel>(Channel)) : 0;
	if (Bit == 0)
	{
		RpcGuard->Reject(Tag, *FString::Printf(TEXT("channel %d is not one a player adds"), Channel));
		return;
	}
	if (!PS)
	{
		return; // honest race: no record right now
	}
	PS->SetChatChannels(bJoin ? (PS->GetChatChannels() | Bit) : (PS->GetChatChannels() & ~Bit));
	UE_LOG(LogPTGameplay, Log, TEXT("%s %s chat channel %d"), *PS->GetPlayerName(), bJoin ? TEXT("added") : TEXT("removed"), Channel);
	SendChatChannels();
}

void APTPlayerController::SendChatChannels()
{
	if (const APTPlayerState* PS = GetPlayerState<APTPlayerState>())
	{
		ClientChatChannels(PS->GetChatChannels());
	}
}

void APTPlayerController::ClientChatChannels_Implementation(uint8 Mask)
{
	JoinedChatChannels = Mask;
	OnChatChannelsChanged.Broadcast();
}

void APTPlayerController::ClientChat_Implementation(uint8 Channel, const FString& From, const FString& Target, const FString& Text)
{
	if (Channel < static_cast<uint8>(EPTChatChannel::Count))
	{
		OnChat.Broadcast(static_cast<EPTChatChannel>(Channel), From, Target, Text);
	}
}

void APTPlayerController::ClientPartyInvite_Implementation(const FString& From, float Seconds)
{
	OnPartyInvite.Broadcast(From, Seconds);
}

void APTPlayerController::ClientPartyState_Implementation(const TArray<FString>& Names, uint8 Options)
{
	PartyNames = Names;
	PartyOptions = Names.IsEmpty() ? 0 : Options;
	OnPartyChanged.Broadcast();
}

void APTPlayerController::ClientSocialNotice_Implementation(uint8 Notice, const FString& Name)
{
	if (Notice > 0 && Notice < static_cast<uint8>(EPTSocialNotice::Count))
	{
		OnSocialNotice.Broadcast(static_cast<EPTSocialNotice>(Notice), Name);
	}
}

TArray<FText> APTPlayerController::MakeDungeonOptions(const FPTDungeonDef& Dungeon)
{
	TArray<FText> Options;
	for (int32 Index = 0; Index < Dungeon.NumTiers(); ++Index)
	{
		FPTDungeonTier Tier;
		Dungeon.GetTier(Index, Tier);
		const FText Name = FText::FromStringTable(PTGameplayStringTables::World, Tier.NameKey.IsEmpty() ? FString(TEXT("Dungeon.Tier.Only")) : Tier.NameKey);
		Options.Add(Tier.EnergyCost > 0
			? FText::Format(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Dungeon.Choose.OptionCost")), Name, FText::AsNumber(Tier.Level), FText::AsNumber(Tier.EnergyCost))
			: FText::Format(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Dungeon.Choose.Option")), Name, FText::AsNumber(Tier.Level)));
	}
	Options.Add(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Dungeon.Choose.No")));
	return Options;
}

void APTPlayerController::ClientOfferDungeon_Implementation(AActor* Entrance, FName DungeonId, int32 Energy)
{
	// An entrance that opens several dungeons (one per element) asks which one first.
	const UPTDungeonSettings* Settings = GetDefault<UPTDungeonSettings>();
	const TArray<FName> Here = Settings->FindAtEntrance(DungeonId);
	if (Here.Num() <= 1)
	{
		OfferDungeonTiers(Entrance, Here.Num() == 1 ? Here[0] : DungeonId, Energy);
		return;
	}
	FPTDialogue Box;
	Box.Speaker = FText::FromStringTable(PTGameplayStringTables::World, TEXT("Dungeon.Which.Title"));
	Box.Body = FText::FromStringTable(PTGameplayStringTables::World, TEXT("Dungeon.Which.Body"));
	for (const FName Id : Here)
	{
		const FPTDungeonDef* Each = Settings->Find(Id);
		Box.Options.Add(Each ? FText::FromStringTable(PTGameplayStringTables::World, Each->NameKey) : FText::FromName(Id));
	}
	Box.Options.Add(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Dungeon.Choose.No")));
	OpenDialogue(Box, [WeakThis = TWeakObjectPtr<ThisClass>(this), WeakEntrance = TWeakObjectPtr<AActor>(Entrance), Here, Energy](int32 Pick)
	{
		ThisClass* Self = WeakThis.Get();
		if (Self && WeakEntrance.IsValid() && Here.IsValidIndex(Pick))
		{
			// On the next frame: this box is still closing.
			Self->GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(Self, [Self, WeakEntrance, Id = Here[Pick], Energy]()
			{
				if (WeakEntrance.IsValid())
				{
					Self->OfferDungeonTiers(WeakEntrance.Get(), Id, Energy);
				}
			}));
		}
	});
}

void APTPlayerController::OfferDungeonTiers(AActor* Entrance, FName DungeonId, int32 Energy)
{
	const FPTDungeonDef* Dungeon = GetDefault<UPTDungeonSettings>()->Find(DungeonId);
	if (!Dungeon)
	{
		return;
	}
	// A choice the player makes on screen is the game's own box (never a widget with rules of its own).
	FPTDialogue Box;
	Box.Speaker = FText::FromStringTable(PTGameplayStringTables::World, Dungeon->NameKey);
	// What the server says the character has: a run is charged when it is won.
	Box.Body = FText::Format(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Dungeon.Choose.BodyEnergy")),
		FText::FromStringTable(PTGameplayStringTables::World, TEXT("Dungeon.Choose.Body")), FText::AsNumber(Energy), FText::AsNumber(GetDefault<UPTDungeonSettings>()->MaxEnergy));
	Box.Options = MakeDungeonOptions(*Dungeon);
	const int32 NumTiers = Dungeon->NumTiers();
	OpenDialogue(Box, [WeakThis = TWeakObjectPtr<ThisClass>(this), WeakEntrance = TWeakObjectPtr<AActor>(Entrance), DungeonId, NumTiers](int32 Pick)
	{
		ThisClass* Self = WeakThis.Get();
		if (Self && WeakEntrance.IsValid() && Pick >= 0 && Pick < NumTiers)
		{
			Self->ServerEnterDungeon(WeakEntrance.Get(), DungeonId, static_cast<uint8>(Pick));
		}
	});
}

void APTPlayerController::ServerEnterDungeon_Implementation(AActor* Entrance, FName DungeonId, uint8 Tier)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_EnterDungeon;
	if (!RpcGuard->CheckRateLimit(Tag))
	{
		return;
	}
	const APTNpcActor* Keeper = Cast<APTNpcActor>(Entrance);
	const APawn* Trainer = GetPawn();
	const FPTDungeonDef* Dungeon = GetDefault<UPTDungeonSettings>()->Find(DungeonId);
	UPTDungeonSubsystem* Dungeons = UPTDungeonSubsystem::Get(this);
	const bool bNear = Keeper && Trainer && !UPTCombatLibrary::IsDead(Trainer)
		&& FVector::Dist2D(Keeper->GetActorLocation(), Trainer->GetActorLocation()) <= GetDefault<UPTInteractionSettings>()->DialogueActionDistance;
	if (!bNear || !Dungeons || !Dungeon || Keeper->GetDungeonId() != Dungeon->GetEntrance() || Tier >= Dungeon->NumTiers())
	{
		RpcGuard->Reject(Tag, *FString::Printf(TEXT("not at the entrance of '%s', or no difficulty %d"), *DungeonId.ToString(), Tier + 1));
		return;
	}
	// Not enough energy is something an honest player runs into: the server says so (never a Reject).
	FPTDungeonTier Wanted;
	Dungeon->GetTier(Tier, Wanted);
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (const int32 Have = PS ? PS->GetEnergy() : 0; Have < Wanted.EnergyCost)
	{
		ClientDungeonNotice(static_cast<uint8>(EPTDungeonNotice::NoEnergy), DungeonId, Wanted.EnergyCost, Have, 0, 0);
		return;
	}
	Dungeons->TryStart(*this, Keeper->GetDungeonRoom(), DungeonId, Tier);
}

void APTPlayerController::PTDungeon(const FString& DungeonId, int32 Mode, int32 Difficulty)
{
	ServerDebugDungeon(FName(*DungeonId), static_cast<uint8>(FMath::Clamp(Mode, 0, 255)), static_cast<uint8>(FMath::Clamp(Difficulty - 1, 0, 255)));
}

void APTPlayerController::ServerDebugDungeon_Implementation(FName DungeonId, uint8 Mode, uint8 Tier)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_Dungeon;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	UPTDungeonSubsystem* Dungeons = UPTDungeonSubsystem::Get(this);
	const APawn* Body = GetPawn();
	const FPTDungeonDef* Wanted = GetDefault<UPTDungeonSettings>()->Find(DungeonId);
	if (!Dungeons || !Body || !Wanted || Mode > 2 || Tier >= Wanted->NumTiers())
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("dungeon '%s' does not exist, mode %d is not 0, 1 or 2, or it has no difficulty %d"), *DungeonId.ToString(), Mode, Tier + 1));
		return;
	}
	PTStaff::LogCommand(this, TEXT("Dungeon"), FString::Printf(TEXT("%s mode %d"), *DungeonId.ToString(), Mode));
	if (Mode == 1)
	{
		Dungeons->Abandon(*this);
		return;
	}
	if (Mode == 2)
	{
		// World damage (ADR-006), as PTDamageTarget: staff test damage, not an attack.
		for (APTCreatureCharacter* Out : Dungeons->GetAlive(this))
		{
			UAbilitySystemComponent* ASC = Out->GetAbilitySystemComponent();
			for (int32 Hit = 0; ASC && Hit < 100 && !UPTCombatLibrary::IsDead(Out) && ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) > 0.f; ++Hit)
			{
				const FGameplayEffectSpecHandle Spec = PTCombat::MakeWorldDamageSpec(*ASC, GetDefault<UPTCombatSettings>()->DebugMaxPower, PTTags::Type_Normal, false);
				if (!Spec.IsValid())
				{
					break;
				}
				ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
			}
		}
		return;
	}
	Dungeons->TryStart(*this, Body->GetActorLocation(), DungeonId, Tier); // the room is where the staff member stands
}

void APTPlayerController::MakeTrainerNotice(uint8 Notice, FName TrainerId, int64 Xp, int32 ItemCount, FText& OutTitle, FText& OutBody)
{
	const FPTTrainerDef* Trainer = GetDefault<UPTTrainerSettings>()->Find(TrainerId);
	OutTitle = Trainer ? FText::FromStringTable(PTGameplayStringTables::World, Trainer->NameKey) : FText::GetEmpty();
	const TCHAR* Key = TEXT("Trainer.Started");
	switch (static_cast<EPTTrainerNotice>(Notice))
	{
	case EPTTrainerNotice::Started: break;
	case EPTTrainerNotice::Won: Key = ItemCount > 0 ? TEXT("Trainer.WonItem") : TEXT("Trainer.Won"); break;
	case EPTTrainerNotice::Lost: Key = TEXT("Trainer.Lost"); break;
	case EPTTrainerNotice::AlreadyBeaten: Key = TEXT("Trainer.AlreadyBeaten"); break;
	case EPTTrainerNotice::NoCreature: Key = TEXT("Trainer.NoCreature"); break;
	}
	OutBody = FText::Format(FText::FromStringTable(PTGameplayStringTables::World, Key), FText::AsNumber(Xp));
}

void APTPlayerController::ClientTrainerNotice_Implementation(uint8 Notice, FName TrainerId, int64 Xp, int32 /*ItemId*/, int32 ItemCount)
{
	LastTrainerNotice = Notice;
	FText Title;
	FText Body;
	MakeTrainerNotice(Notice, TrainerId, Xp, ItemCount, Title, Body);
	PushToast(static_cast<EPTTrainerNotice>(Notice) == EPTTrainerNotice::Won ? EPTToastKind::Quest : EPTToastKind::Info, Title, Body);
}

void APTPlayerController::ClientTrainerFainted_Implementation(int64 XpLost, float RespawnSeconds)
{
	OnTrainerFainted.Broadcast(XpLost, RespawnSeconds);
}

void APTPlayerController::HandleDexPressed()
{
	DexGesture.Begin();
	GetWorldTimerManager().SetTimer(DexHoldTimer, this, &ThisClass::HandleDexHeld, FMath::Max(MapHoldSeconds, 0.1f), false);
}

void APTPlayerController::HandleDexHeld()
{
	if (!DexGesture.Hold()) { return; }
	OnMapRequested.Broadcast();
	UE_LOG(LogPTGameplay, Verbose, TEXT("%s: map requested (the map doesn't exist yet)"), *GetName());
}

void APTPlayerController::HandleDexReleased()
{
	GetWorldTimerManager().ClearTimer(DexHoldTimer);
	if (DexGesture.Release())
	{
		// A creature selected or in focus: the quick window about it (the full index stays one more tap, or its button).
		APTCreatureCharacter* Subject = Cast<APTCreatureCharacter>(TargetSelection ? TargetSelection->GetSelected() : nullptr);
		if (!Subject && Focus)
		{
			const UActorComponent* Focused = Cast<UActorComponent>(Focus->GetFocus(EPTFocusChannel::Target));
			Subject = Cast<APTCreatureCharacter>(Focused ? Focused->GetOwner() : Focus->GetFocus(EPTFocusChannel::Target));
		}
		if (Subject && !IsFullPanelOpen())
		{
			ScanSubject = Subject;
			OnDexScan.Broadcast();
			return;
		}
		OnDexToggle.Broadcast();
	}
}

APTCreatureCharacter* APTPlayerController::GetScanSubject() const
{
	if (APTCreatureCharacter* Selected = Cast<APTCreatureCharacter>(TargetSelection ? TargetSelection->GetSelected() : nullptr))
	{
		return Selected; // a click on another creature scans that one
	}
	return ScanSubject.Get();
}

void APTPlayerController::HandleDexCanceled()
{
	GetWorldTimerManager().ClearTimer(DexHoldTimer);
	DexGesture.Cancel();
}

void APTPlayerController::PTForceShiny(int32 On)
{
	ServerDebugForceShiny(On != 0);
}

void APTPlayerController::ServerDebugForceShiny_Implementation(bool bOn)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_ForceShiny;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	bDebugSpawnShiny = bOn;
	PTStaff::LogCommand(this, TEXT("ForceShiny"), bOn ? TEXT("PTSpawnCreature makes shiny creatures") : TEXT("off"));
}

void APTPlayerController::PTShinyPartner(int32 On)
{
	ServerDebugShinyPartner(On);
}

void APTPlayerController::ServerDebugShinyPartner_Implementation(int32 On)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_ShinyPartner;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	if (On < 0 || On > 1)
	{
		RpcGuard->Reject(Action, TEXT("expected 0 (normal) or 1 (shiny)"));
		return;
	}
	const bool bOn = On != 0;
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	APTCreatureCharacter* Partner = PS ? PS->GetActivePartner() : nullptr;
	const FPTCreatureInstance* Stored = Partner && Partner->GetRecord() && Team ? Team->FindRecord(Partner->GetRecord()->InstanceId) : nullptr;
	if (!Stored)
	{
		RpcGuard->Reject(Action, TEXT("there is no active partner record"));
		return;
	}
	FPTCreatureInstance Copy = *Stored;
	Copy.bShiny = bOn;
	if (!Team->ReplaceRecord(Copy))
	{
		RpcGuard->Reject(Action, TEXT("the active partner record could not be replaced"));
		return;
	}
	Partner->RefreshRecord(Copy);
	PTStaff::LogCommand(this, TEXT("ShinyPartner"), bOn ? TEXT("active partner shiny") : TEXT("active partner normal"));
}

// --- The creature depot (M4) -------------------------------------------------------------------------------------------

void APTPlayerController::RequestMoveCreature(const FGuid& CreatureInstanceId, bool bToDepot)
{
	ServerMoveCreature(CreatureInstanceId, bToDepot);
}

void APTPlayerController::PTStoreCreature(int32 TeamSlot)
{
	RequestMoveCreature(GetTeamSlotId(TeamSlot), /*bToDepot*/ true);
}

void APTPlayerController::PTWithdrawCreature(int32 DepotSlot)
{
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const TArray<FPTCreatureInstance> Stored = PS && PS->GetCreatureDepot() ? PS->GetCreatureDepot()->GetRecords() : TArray<FPTCreatureInstance>();
	RequestMoveCreature(Stored.IsValidIndex(DepotSlot - 1) ? Stored[DepotSlot - 1].InstanceId : FGuid(), /*bToDepot*/ false);
}

void APTPlayerController::ClientCreatureMoveResult_Implementation(EPTCreatureMoveResult Result, int32 MovedSpeciesId)
{
	OnCreatureMoveResult.Broadcast(Result, MovedSpeciesId);
}

void APTPlayerController::ServerMoveCreature_Implementation(FGuid CreatureInstanceId, bool bToDepot)
{
	const FGameplayTag Action = PTNetTags::Net_Action_MoveCreature;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	UPTCreatureTeamComponent* Depot = PS ? PS->GetCreatureDepot() : nullptr;
	if (!Team || !Depot)
	{
		return;
	}
	UPTCreatureTeamComponent* From = bToDepot ? Team : Depot;
	UPTCreatureTeamComponent* To = bToDepot ? Depot : Team;
	const FPTCreatureInstance* Found = From->FindRecord(CreatureInstanceId);
	const APTCreatureCharacter* Partner = PS->GetActivePartner();
	const bool bIsOut = bToDepot && Found && Partner && Partner->GetRecord() && Partner->GetRecord()->InstanceId == CreatureInstanceId;
	FPTCreatureMoveRequest Request;
	Request.bToDepot = bToDepot;
	Request.bHasRecord = Found != nullptr;
	Request.bAtDepot = CanReachContainer(EPTContainerKind::Depot); // the same point and the same reach as the item depot
	Request.bInCombat = UPTCombatLibrary::IsInCombat(GetPawn()) || (bIsOut && UPTCombatLibrary::IsInCombat(Partner));
	Request.TeamCount = Team->Num();
	Request.TeamCapacity = Team->GetCapacity();
	Request.DepotCount = Depot->Num();
	Request.DepotCapacity = Depot->GetCapacity();
	const EPTCreatureMoveResult Result = PTCreatureDepot::Check(Request);
	if (Result == EPTCreatureMoveResult::Invalid)
	{
		RpcGuard->Reject(Action, bToDepot ? TEXT("no such creature in the team") : TEXT("no such creature in the creature depot"));
		return;
	}
	const int32 MovedSpeciesId = Found->SpeciesId;
	if (Result != EPTCreatureMoveResult::Ok)
	{
		ClientCreatureMoveResult(Result, MovedSpeciesId); // an honest "no": nothing moved
		return;
	}
	if (bIsOut)
	{
		PTPartner::Recall(*PS); // its bars are written to the record before it is put away
	}
	// The record moves whole: into the other list first, then out of this one, so it is never in neither.
	const FPTCreatureInstance* Current = From->FindRecord(CreatureInstanceId);
	const FPTCreatureInstance Record = Current ? *Current : FPTCreatureInstance();
	if (!Record.IsValid() || To->AddCreature(Record) != EPTTeamAddResult::Added)
	{
		UE_LOG(LogPTGameplay, Warning, TEXT("%s: %s could not be moved %s"), *GetName(), *Record.Describe(), bToDepot ? TEXT("to the creature depot") : TEXT("to the team"));
		ClientCreatureMoveResult(bToDepot ? EPTCreatureMoveResult::DepotFull : EPTCreatureMoveResult::TeamFull, MovedSpeciesId);
		return;
	}
	From->RemoveCreature(CreatureInstanceId);
	UE_LOG(LogPTGameplay, Log, TEXT("%s %s %s (team %d, creature depot %d)"), *PS->GetPlayerName(), bToDepot ? TEXT("stored") : TEXT("withdrew"), *Record.Describe(),
		Team->Num(), Depot->Num());
	ClientCreatureMoveResult(EPTCreatureMoveResult::Ok, MovedSpeciesId);
}

// --- Species and zone capabilities (F12) -------------------------------------------------------------------------------

void APTPlayerController::PTCheckCapability(const FString& Capability)
{
	ServerDebugCheckCapability(FName(*Capability));
}

void APTPlayerController::ServerDebugCheckCapability_Implementation(FName Capability)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_CheckCapability;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(*FString::Printf(TEXT("Capability.%s"), *Capability.ToString())), /*ErrorIfNotFound*/ false);
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	if (!Tag.IsValid() || !PTCapabilities::GetAll().HasTagExact(Tag) || !Team || !Catalog || !GetPawn())
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("capability '%s': unknown"), *Capability.ToString()));
		return;
	}
	TArray<int32> SpeciesIds;
	for (const FPTCreatureInstance& Record : Team->GetRecords())
	{
		SpeciesIds.AddUnique(Record.SpeciesId);
	}
	Catalog->RequestSpecies(SpeciesIds, [WeakThis = TWeakObjectPtr<ThisClass>(this), Tag]()
	{
		ThisClass* Self = WeakThis.Get();
		const APTPlayerState* State = Self ? Self->GetPlayerState<APTPlayerState>() : nullptr;
		UPTCreatureDataSubsystem* Loaded = Self ? UPTCreatureDataSubsystem::Get(Self) : nullptr;
		const UPTZoneSubsystem* Zones = Self ? UPTZoneSubsystem::Get(Self) : nullptr;
		if (!State || !State->GetCreatureTeam() || !Loaded || !Self->GetPawn())
		{
			return;
		}
		// The one question every field capability asks (F12): a creature of the team that has it, and what the zone says.
		const TArray<FPTCreatureInstance> Records = State->GetCreatureTeam()->GetRecords();
		const FPTCreatureInstance* With = PTCapabilities::FindCreatureWith(Records, Tag, State->GetTrainerLevel(),
			[Loaded](int32 SpeciesId) { return Loaded->FindLoadedSpecies(SpeciesId); });
		const FPTZoneRules Rules = Zones ? Zones->GetRulesAt(Self->GetPawn()->GetActorLocation()) : FPTZoneRules();
		const EPTCapabilityCheck Result = PTCapabilities::Check(Tag, With != nullptr, Rules, /*bHasVip*/ false);
		const FString Answer = FString::Printf(TEXT("%s: %s%s"), *Tag.ToString(), PTCapabilities::LexToString(Result),
			With ? *FString::Printf(TEXT(" (%s has it)"), *With->Describe()) : TEXT(""));
		PTStaff::LogCommand(Self, TEXT("CheckCapability"), Answer);
		Self->ClientMessage(Answer);
	});
}

void APTPlayerController::PTEquipMove(int32 MoveId, int32 Slot)
{
	ServerDebugEquipMove(MoveId, Slot);
}

void APTPlayerController::ServerDebugEquipMove_Implementation(int32 MoveId, int32 Slot)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Debug_EquipMove;
	if (!RpcGuard->CheckRateLimit(Action) || !CheckDebugPermission(Action))
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	// The creature that is out, else the lead.
	const APTCreatureCharacter* Partner = PS ? PS->GetActivePartner() : nullptr;
	const FPTCreatureInstance* Record = !Team ? nullptr : (Partner && Partner->GetRecord() ? Team->FindRecord(Partner->GetRecord()->InstanceId) : Team->FindFirstConscious());
	const UPTSpeciesData* Species = Record && Catalog ? Catalog->FindLoadedSpecies(Record->SpeciesId) : nullptr;
	const bool bKnown = Species && Species->Moves.ContainsByPredicate([MoveId](const FPTSpeciesMove& Entry) { return Entry.MoveId == MoveId; });
	if (!Record || !bKnown || Slot < 1 || Slot > PTCreature::NumMoveSlots)
	{
		RpcGuard->Reject(Action, *FString::Printf(TEXT("move %d in slot %d: no creature, a move outside its species' list, or a slot outside 1..%d"), MoveId, Slot, PTCreature::NumMoveSlots));
		return;
	}
	const FGuid InstanceId = Record->InstanceId;
	const int32 SpeciesId = Record->SpeciesId;
	if (Partner)
	{
		PTPartner::Recall(*PS); // its abilities are granted when it comes out: release it again to use the new move
	}
	Team->SetEquippedMove(InstanceId, Slot - 1, static_cast<uint16>(MoveId));
	PTStaff::LogCommand(this, TEXT("EquipMove"), FString::Printf(TEXT("move %d in slot %d of species %d"), MoveId, Slot, SpeciesId));
}

// --- NPC shops (itens.md "Shops") -----------------------------------------------------------------------------------

namespace PTShopPrivate
{
	FText World(const TCHAR* Key)
	{
		return FText::FromStringTable(PTGameplayStringTables::World, Key);
	}

	FText Money(int64 Amount)
	{
		return FText::AsNumber(Amount);
	}
}

int32 APTPlayerController::CountCarried(const TArray<FPTItemInstance>& Items, int32 ItemId)
{
	int32 Total = 0;
	for (const FPTItemInstance& Item : Items)
	{
		if (Item.ItemId == ItemId && (Item.Location.Kind == EPTContainerKind::Bag || Item.Location.Kind == EPTContainerKind::Backpack))
		{
			Total += Item.Count;
		}
	}
	return Total;
}

bool APTPlayerController::IsAtShopCounter() const
{
	const AActor* Counter = ShopCounter.Get();
	const APawn* Trainer = GetPawn();
	return Counter && Trainer && !UPTCombatLibrary::IsDead(Trainer)
		&& FVector::Dist2D(Counter->GetActorLocation(), Trainer->GetActorLocation()) <= GetDefault<UPTShopSettings>()->AccessDistance;
}

void APTPlayerController::ServerOpenShop(AActor* Counter, FName ShopId)
{
	if (!HasAuthority() || !Counter || !GetDefault<UPTShopSettings>()->FindShop(ShopId))
	{
		return;
	}
	ShopCounter = Counter;
	OpenShopId = ShopId;
	ClientOpenShop(ShopId);
}

void APTPlayerController::ClientOpenShop_Implementation(FName ShopId)
{
	OpenShopId = ShopId;
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	ShowShopMenu(FText::Format(PTShopPrivate::World(TEXT("Shop.Greeting")), PTShopPrivate::Money(PS && PS->GetWallet() ? PS->GetWallet()->GetBalance() : 0)));
}

void APTPlayerController::ShowShopMenu(const FText& Line)
{
	FPTDialogue Box;
	Box.Speaker = PTShopPrivate::World(TEXT("Name.Npc_Shopkeeper"));
	Box.Body = Line;
	Box.Options = { PTShopPrivate::World(TEXT("Shop.Buy")), PTShopPrivate::World(TEXT("Shop.Sell")), PTShopPrivate::World(TEXT("Shop.Leave")) };
	OpenDialogue(Box, [WeakThis = TWeakObjectPtr<ThisClass>(this)](int32 Index)
	{
		if (ThisClass* Self = WeakThis.Get())
		{
			if (Index == 0) { Self->ShowShopBuy(); }
			else if (Index == 1) { Self->ShowShopSell(); }
		}
	});
}

TArray<int32> APTPlayerController::ShopPage(const TArray<int32>& Items, int32 Page, int32 PerPage, bool& bOutMore)
{
	TArray<int32> Shown;
	const int32 First = FMath::Max(Page, 0) * FMath::Max(PerPage, 1);
	for (int32 Index = First; Index < Items.Num() && Shown.Num() < PerPage; ++Index)
	{
		Shown.Add(Items[Index]);
	}
	bOutMore = First + Shown.Num() < Items.Num();
	return Shown;
}

void APTPlayerController::ShowShopBuy(int32 Page)
{
	const FPTShopStock* Shop = GetDefault<UPTShopSettings>()->FindShop(OpenShopId);
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (!Shop || !Catalog || !PS || !PS->GetWallet())
	{
		return;
	}
	TArray<int32> Known;
	for (const int32 ItemId : Shop->Items)
	{
		if (Catalog->FindItem(ItemId))
		{
			Known.Add(ItemId);
		}
	}
	// The box has six lines: four items, "More..." and "Back".
	bool bMore = false;
	const TArray<int32> Offered = ShopPage(Known, Page, 4, bMore);
	FPTDialogue Box;
	Box.Speaker = PTShopPrivate::World(TEXT("Name.Npc_Shopkeeper"));
	Box.Body = FText::Format(PTShopPrivate::World(TEXT("Shop.BuyWhat")), PTShopPrivate::Money(PS->GetWallet()->GetBalance()));
	for (const int32 ItemId : Offered)
	{
		const FPTItemDefinition* Item = Catalog->FindItem(ItemId);
		Box.Options.Add(FText::Format(PTShopPrivate::World(TEXT("Shop.ItemPrice")), Item->GetDisplayName(), PTShopPrivate::Money(Item->Value)));
		Box.OptionItemIds.Add(ItemId); // the goods' pictures beside their names
	}
	const bool bPaged = bMore || Page > 0;
	if (bPaged)
	{
		Box.Options.Add(PTShopPrivate::World(TEXT("Shop.More")));
	}
	Box.Options.Add(PTShopPrivate::World(TEXT("Shop.Back")));
	OpenDialogue(Box, [WeakThis = TWeakObjectPtr<ThisClass>(this), Offered, bPaged, bMore, Page](int32 Index)
	{
		if (ThisClass* Self = WeakThis.Get())
		{
			if (Offered.IsValidIndex(Index)) { Self->ShowShopBuyQuantity(Offered[Index]); }
			else if (bPaged && Index == Offered.Num()) { Self->ShowShopBuy(bMore ? Page + 1 : 0); } // after the last page, the first
			else { Self->ClientOpenShop_Implementation(Self->OpenShopId); }
		}
	});
}

void APTPlayerController::ShowShopBuyQuantity(int32 ItemId)
{
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	const FPTItemDefinition* Item = Catalog ? Catalog->FindItem(ItemId) : nullptr;
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (!Item || !PS || !PS->GetWallet())
	{
		return;
	}
	FPTDialogue Box;
	Box.Speaker = PTShopPrivate::World(TEXT("Name.Npc_Shopkeeper"));
	Box.Body = FText::Format(PTShopPrivate::World(TEXT("Shop.HowMany")), Item->GetDisplayName(), PTShopPrivate::Money(Item->Value), PTShopPrivate::Money(PS->GetWallet()->GetBalance()));
	const TArray<int32> Counts = { 1, 5, 10 };
	for (const int32 Count : Counts)
	{
		Box.Options.Add(FText::Format(PTShopPrivate::World(TEXT("Shop.Quantity")), FText::AsNumber(Count), PTShopPrivate::Money(PTShop::BuyPrice(Item->Value, Count))));
	}
	Box.Options.Add(PTShopPrivate::World(TEXT("Shop.Back")));
	OpenDialogue(Box, [WeakThis = TWeakObjectPtr<ThisClass>(this), ItemId, Counts](int32 Index)
	{
		if (ThisClass* Self = WeakThis.Get())
		{
			if (Counts.IsValidIndex(Index)) { Self->ServerShopBuy(ItemId, Counts[Index]); }
			else { Self->ShowShopBuy(); }
		}
	});
}

void APTPlayerController::ShowShopSell()
{
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	if (!Catalog || !Inventory)
	{
		return;
	}
	const float Factor = GetDefault<UPTShopSettings>()->SellFactor;
	FPTDialogue Box;
	Box.Speaker = PTShopPrivate::World(TEXT("Name.Npc_Shopkeeper"));
	TArray<int32> Offered;
	for (const FPTItemInstance& Stack : Inventory->GetItems())
	{
		const FPTItemDefinition* Item = Catalog->FindItem(Stack.ItemId);
		if (Item && PTShop::IsSellable(*Item) && !Offered.Contains(Stack.ItemId) && Offered.Num() < 5 && CountCarried(Inventory->GetItems(), Stack.ItemId) > 0)
		{
			Offered.Add(Stack.ItemId);
			Box.Options.Add(FText::Format(PTShopPrivate::World(TEXT("Shop.SellItem")), Item->GetDisplayName(), FText::AsNumber(CountCarried(Inventory->GetItems(), Stack.ItemId)),
				PTShopPrivate::Money(PTShop::SellPrice(Item->Value, 1, Factor))));
			Box.OptionItemIds.Add(Stack.ItemId);
		}
	}
	Box.Body = PTShopPrivate::World(Offered.IsEmpty() ? TEXT("Shop.NothingToSell") : TEXT("Shop.SellWhat"));
	Box.Options.Add(PTShopPrivate::World(TEXT("Shop.Back")));
	OpenDialogue(Box, [WeakThis = TWeakObjectPtr<ThisClass>(this), Offered](int32 Index)
	{
		if (ThisClass* Self = WeakThis.Get())
		{
			if (Offered.IsValidIndex(Index)) { Self->ShowShopSellQuantity(Offered[Index]); }
			else { Self->ClientOpenShop_Implementation(Self->OpenShopId); }
		}
	});
}

void APTPlayerController::ShowShopSellQuantity(int32 ItemId)
{
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	const FPTItemDefinition* Item = Catalog ? Catalog->FindItem(ItemId) : nullptr;
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	if (!Item || !Inventory)
	{
		return;
	}
	const UPTShopSettings* Settings = GetDefault<UPTShopSettings>();
	const int32 Owned = FMath::Min(CountCarried(Inventory->GetItems(), ItemId), Settings->MaxUnitsPerOrder);
	FPTDialogue Box;
	Box.Speaker = PTShopPrivate::World(TEXT("Name.Npc_Shopkeeper"));
	Box.Body = FText::Format(PTShopPrivate::World(TEXT("Shop.SellHowMany")), Item->GetDisplayName(), PTShopPrivate::Money(PTShop::SellPrice(Item->Value, 1, Settings->SellFactor)), FText::AsNumber(Owned));
	TArray<int32> Counts;
	for (const int32 Count : { 1, 5 })
	{
		if (Count < Owned)
		{
			Counts.Add(Count);
			Box.Options.Add(FText::Format(PTShopPrivate::World(TEXT("Shop.Quantity")), FText::AsNumber(Count), PTShopPrivate::Money(PTShop::SellPrice(Item->Value, Count, Settings->SellFactor))));
		}
	}
	if (Owned > 0)
	{
		Counts.Add(Owned);
		Box.Options.Add(FText::Format(PTShopPrivate::World(TEXT("Shop.SellAll")), FText::AsNumber(Owned), PTShopPrivate::Money(PTShop::SellPrice(Item->Value, Owned, Settings->SellFactor))));
	}
	Box.Options.Add(PTShopPrivate::World(TEXT("Shop.Back")));
	OpenDialogue(Box, [WeakThis = TWeakObjectPtr<ThisClass>(this), ItemId, Counts](int32 Index)
	{
		if (ThisClass* Self = WeakThis.Get())
		{
			if (Counts.IsValidIndex(Index)) { Self->ServerShopSell(ItemId, Counts[Index]); }
			else { Self->ShowShopSell(); }
		}
	});
}

void APTPlayerController::ServerShopBuy_Implementation(int32 ItemId, int32 Count)
{
	const FGameplayTag Action = PTNetTags::Net_Action_ShopBuy;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	const UPTShopSettings* Settings = GetDefault<UPTShopSettings>();
	const FPTShopStock* Shop = Settings->FindShop(OpenShopId);
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	const FPTItemDefinition* Item = Catalog ? Catalog->FindItem(ItemId) : nullptr;
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTWalletComponent* Wallet = PS ? PS->GetWallet() : nullptr;
	UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	const EPTShopResult Result = Wallet && Inventory ? PTShop::CheckBuy(IsAtShopCounter(), Shop && Item && Shop->Items.Contains(ItemId), Count, Settings->MaxUnitsPerOrder,
		Item ? Item->Value : 0, Wallet->GetBalance()) : EPTShopResult::NotSold;
	if (Result != EPTShopResult::Ok)
	{
		if (PTShop::IsHonestRefusal(Result))
		{
			ClientShopResult(static_cast<uint8>(Result), true, ItemId, Count, 0, Wallet ? Wallet->GetBalance() : 0);
		}
		else
		{
			RpcGuard->Reject(Action, PTShop::LexToString(Result));
		}
		return;
	}
	// The money first, then the goods; if no unit could be given (not even to the mail) the money goes back.
	const int64 Total = PTShop::BuyPrice(Item->Value, Count);
	if (!Wallet->Spend(Total, TEXT("shop buy")))
	{
		ClientShopResult(static_cast<uint8>(EPTShopResult::NotEnoughMoney), true, ItemId, Count, 0, Wallet ? Wallet->GetBalance() : 0);
		return;
	}
	int32 Mailed = 0;
	const int32 InBag = Inventory->GrantItem(ItemId, Count, TEXT("ShopBuy"), &Mailed);
	if (InBag + Mailed < Count)
	{
		const int32 Missing = Count - InBag - Mailed;
		Wallet->Add(PTShop::BuyPrice(Item->Value, Missing), TEXT("shop refund"));
		UE_LOG(LogPTGameplay, Warning, TEXT("%s bought %d of item %d but %d could not be given: refunded"), *PS->GetPlayerName(), Count, ItemId, Missing);
	}
	UE_LOG(LogPTGameplay, Log, TEXT("Shop %s: %s bought %d of item %d for %lld (%d to the mail)"), *OpenShopId.ToString(), *PS->GetPlayerName(), Count, ItemId, Total, Mailed);
	ClientShopResult(static_cast<uint8>(EPTShopResult::Ok), true, ItemId, Count, Total, Wallet ? Wallet->GetBalance() : 0);
	PS->GetQuests()->Notify(EPTQuestGoal::Event, TEXT("Buy"));
}

void APTPlayerController::ServerShopSell_Implementation(int32 ItemId, int32 Count)
{
	const FGameplayTag Action = PTNetTags::Net_Action_ShopSell;
	if (!RpcGuard->CheckRateLimit(Action))
	{
		return;
	}
	const UPTShopSettings* Settings = GetDefault<UPTShopSettings>();
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	const FPTItemDefinition* Item = Catalog ? Catalog->FindItem(ItemId) : nullptr;
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	UPTWalletComponent* Wallet = PS ? PS->GetWallet() : nullptr;
	UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	const bool bShopOpen = Settings->FindShop(OpenShopId) != nullptr;
	const EPTShopResult Result = Wallet && Inventory && bShopOpen ? PTShop::CheckSell(IsAtShopCounter(), Item && PTShop::IsSellable(*Item), Count, Settings->MaxUnitsPerOrder,
		CountCarried(Inventory->GetItems(), ItemId), Item ? Item->Value : 0, Settings->SellFactor, Wallet->GetBalance(), GetDefault<UPTItemSettings>()->WalletMax)
		: EPTShopResult::NotSellable;
	if (Result != EPTShopResult::Ok)
	{
		if (PTShop::IsHonestRefusal(Result))
		{
			ClientShopResult(static_cast<uint8>(Result), false, ItemId, Count, 0, Wallet ? Wallet->GetBalance() : 0);
		}
		else
		{
			RpcGuard->Reject(Action, PTShop::LexToString(Result));
		}
		return;
	}
	// The goods first, then the money: only what really left the bag is paid.
	int32 Left = Count;
	TArray<TPair<FGuid, int32>> Stacks;
	for (const FPTItemInstance& Stack : Inventory->GetItems())
	{
		if (Stack.ItemId == ItemId && Stack.Binding == EPTBinding::Free && (Stack.Location.Kind == EPTContainerKind::Bag || Stack.Location.Kind == EPTContainerKind::Backpack))
		{
			Stacks.Emplace(Stack.InstanceId, Stack.Count);
		}
	}
	for (const TPair<FGuid, int32>& Stack : Stacks)
	{
		const int32 Take = FMath::Min(Left, Stack.Value);
		if (Take > 0 && Inventory->RemoveItem(Stack.Key, Take) == EPTItemResult::Ok)
		{
			Left -= Take;
		}
	}
	const int32 Sold = Count - Left;
	const int64 Total = PTShop::SellPrice(Item->Value, Sold, Settings->SellFactor);
	if (Sold <= 0 || !Wallet->Add(Total, TEXT("shop sell")))
	{
		ClientShopResult(static_cast<uint8>(EPTShopResult::NotOwned), false, ItemId, Count, 0, Wallet ? Wallet->GetBalance() : 0);
		return;
	}
	UE_LOG(LogPTGameplay, Log, TEXT("Shop %s: %s sold %d of item %d for %lld"), *OpenShopId.ToString(), *PS->GetPlayerName(), Sold, ItemId, Total);
	ClientShopResult(static_cast<uint8>(EPTShopResult::Ok), false, ItemId, Sold, Total, Wallet ? Wallet->GetBalance() : 0);
}

void APTPlayerController::ClientShopResult_Implementation(uint8 Result, bool bBought, int32 ItemId, int32 Count, int64 Total, int64 Balance)
{
	const EPTShopResult Outcome = static_cast<EPTShopResult>(Result);
	if (Outcome != EPTShopResult::Ok)
	{
		ShowShopMenu(PTShopPrivate::World(*FString::Printf(TEXT("Shop.Result.%s"), PTShop::LexToString(Outcome))));
		return;
	}
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	const FPTItemDefinition* Item = Catalog ? Catalog->FindItem(ItemId) : nullptr;
	// The balance comes with the answer: the replicated wallet may arrive a moment later.
	ShowShopMenu(FText::Format(PTShopPrivate::World(bBought ? TEXT("Shop.Bought") : TEXT("Shop.Sold")), Item ? Item->GetDisplayName() : FText::AsNumber(ItemId),
		FText::AsNumber(Count), PTShopPrivate::Money(Total), PTShopPrivate::Money(Balance)));
}

// --- Conversations as data (dialogo.md) -----------------------------------------------------------------------------

void APTPlayerController::ClientStartDialogue_Implementation(AActor* Npc, FName DialogueId, FName NodeId)
{
	DialogueNpc = Npc;
	// The node the server named (a beaten trainer's "after"), or the conversation's start when the data has none.
	const auto Show = [this, DialogueId, NodeId]()
	{
		ShowDialogueNode(DialogueId, DialogueSet && !NodeId.IsNone() && DialogueSet->FindNode(DialogueId, NodeId) ? NodeId : UPTDialogueSet::StartNode);
	};
	if (DialogueSet)
	{
		Show();
		return;
	}
	// The conversations are one small asset, loaded the first time someone talks (asynchronously: rule 6).
	const FSoftObjectPath Path = GetDefault<UPTInteractionSettings>()->Dialogues.ToSoftObjectPath();
	if (Path.IsNull())
	{
		return;
	}
	UAssetManager::GetStreamableManager().RequestAsyncLoad(Path, FStreamableDelegate::CreateWeakLambda(this, [this, Path, Show]()
	{
		DialogueSet = Cast<UPTDialogueSet>(Path.ResolveObject());
		Show();
	}));
}

void APTPlayerController::ShowDialogueNode(FName DialogueId, FName NodeId)
{
	const FPTDialogueNode* Node = DialogueSet ? DialogueSet->FindNode(DialogueId, NodeId) : nullptr;
	if (!Node)
	{
		UE_LOG(LogPTGameplay, Warning, TEXT("No conversation %s/%s in the dialogue data"), *DialogueId.ToString(), *NodeId.ToString());
		return;
	}
	const APlayerState* PS = GetPlayerState<APlayerState>();
	const FText PlayerName = FText::AsCultureInvariant(PS ? PS->GetPlayerName() : FString());
	FPTDialogue Box;
	Box.Speaker = Node->SpeakerKey.IsNone() ? FText::GetEmpty() : FText::FromStringTable(PTGameplayStringTables::World, Node->SpeakerKey.ToString());
	Box.Body = PTDialogue::Resolve(Node->TextKey, PlayerName);
	TArray<FPTDialogueOption> Options = Node->Options;
	for (const FPTDialogueOption& Option : Options)
	{
		Box.Options.Add(PTDialogue::Resolve(Option.TextKey, PlayerName));
	}
	OpenDialogue(Box, [WeakThis = TWeakObjectPtr<ThisClass>(this), DialogueId, Options](int32 Index)
	{
		ThisClass* Self = WeakThis.Get();
		if (!Self || !Options.IsValidIndex(Index))
		{
			return;
		}
		// What changes the game is asked of the server; the box itself only shows text.
		if (!Options[Index].Action.IsNone())
		{
			Self->ServerDialogueAction(Self->DialogueNpc.Get(), Options[Index].Action);
		}
		if (!Options[Index].NextNode.IsNone())
		{
			Self->ShowDialogueNode(DialogueId, Options[Index].NextNode);
		}
	});
}

void APTPlayerController::ServerDialogueAction_Implementation(AActor* Npc, FName Action)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_DialogueAction;
	if (!RpcGuard->CheckRateLimit(Tag))
	{
		return;
	}
	APTNpcActor* Asked = Cast<APTNpcActor>(Npc);
	const APawn* Trainer = GetPawn();
	const bool bNear = Asked && Trainer && !UPTCombatLibrary::IsDead(Trainer)
		&& FVector::Dist2D(Asked->GetActorLocation(), Trainer->GetActorLocation()) <= GetDefault<UPTInteractionSettings>()->DialogueActionDistance;
	if (!bNear)
	{
		RpcGuard->Reject(Tag, Asked ? TEXT("too far from the NPC") : TEXT("not an NPC"));
		return;
	}
	if (!Asked->ServerRunAction(*this, Action))
	{
		RpcGuard->Reject(Tag, *FString::Printf(TEXT("%s does not do '%s'"), *Asked->GetName(), *Action.ToString()));
	}
}

int32 APTPlayerController::RivalSpeciesOf(const TSet<FName>& Flags)
{
	for (const FName Flag : Flags)
	{
		const FString Text = Flag.ToString();
		if (Text.StartsWith(PTStarter::RivalFlagPrefix))
		{
			return FCString::Atoi(*Text.RightChop(FCString::Strlen(PTStarter::RivalFlagPrefix)));
		}
	}
	return 0;
}

void APTPlayerController::ServerAskRival()
{
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (HasAuthority() && PS)
	{
		ClientRivalLine(RivalSpeciesOf(PS->GetCharacterFlags()));
	}
}

void APTPlayerController::ClientRivalLine_Implementation(int32 RivalSpeciesId)
{
	const APlayerState* PS = GetPlayerState<APlayerState>();
	const FText PlayerName = FText::AsCultureInvariant(PS ? PS->GetPlayerName() : FString());
	const auto Show = [this, PlayerName](const FText& Line)
	{
		FPTDialogue Box;
		Box.Speaker = FText::FromStringTable(PTGameplayStringTables::World, TEXT("Name.Npc_Rival"));
		Box.Body = Line;
		Box.Options.Add(PTDialogue::Resolve(TEXT("Common.Ok"), PlayerName));
		OpenDialogue(Box, [](int32) {});
	};
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	if (RivalSpeciesId <= 0 || !Catalog)
	{
		Show(PTDialogue::Resolve(TEXT("Rival.Before"), PlayerName));
		return;
	}
	Catalog->RequestSpecies({ RivalSpeciesId }, [WeakThis = TWeakObjectPtr<ThisClass>(this), RivalSpeciesId, PlayerName, Show]()
	{
		ThisClass* Self = WeakThis.Get();
		UPTCreatureDataSubsystem* Loaded = Self ? UPTCreatureDataSubsystem::Get(Self) : nullptr;
		const UPTSpeciesData* Species = Loaded ? Loaded->FindLoadedSpecies(RivalSpeciesId) : nullptr;
		if (Self)
		{
			FFormatNamedArguments Args;
			Args.Add(TEXT("Player"), PlayerName);
			Args.Add(TEXT("Creature"), Species ? Species->GetDisplayName() : FText::AsNumber(RivalSpeciesId));
			Show(FText::Format(FText::FromStringTable(PTDialogue::TableId, TEXT("Rival.After")), Args));
		}
	});
}

// --- Portals (mundo.md section 17) ----------------------------------------------------------------------------------

bool APTPlayerController::ServerUsePortal(APTPortal& Portal)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_Portal;
	const APTPortal* Destination = APTPortal::FindPortal(this, Portal.GetDestinationId());
	ACharacter* Trainer = GetCharacter();
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const int32 Owned = PS ? (PS->GetCreatureTeam() ? PS->GetCreatureTeam()->Num() : 0) + (PS->GetCreatureDepot() ? PS->GetCreatureDepot()->Num() : 0) : 0;
	// The range was checked by Interact, which brought the request here.
	const EPTPortalCheck Check = PTPortal::Check(Destination != nullptr, Trainer != nullptr, UPTCombatLibrary::IsInCombat(Trainer), Portal.RequiresCreature(), Owned);
	if (Check == EPTPortalCheck::NeedsCreature)
	{
		ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::NeedPartnerFirst));
		return false;
	}
	if (Check == EPTPortalCheck::InCombat)
	{
		return false; // an honest "not now"
	}
	if (Check != EPTPortalCheck::Ok)
	{
		RpcGuard->Reject(Tag, *FString::Printf(TEXT("%s: %s"), *Portal.GetName(), PTPortal::LexToString(Check)));
		return false;
	}
	StopMovement();
	if (UCharacterMovementComponent* Movement = Trainer->GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
	}
	const FVector Arrival = Destination->GetArrivalPoint() + FVector(0.f, 0.f, Trainer->GetSimpleCollisionHalfHeight() + 2.f);
	// A placement, like a respawn (the partner catches up by its own rule: PTPartnerFollow teleports when far).
	Trainer->TeleportTo(Arrival, Destination->GetActorRotation(), /*bIsATest*/ false, /*bNoCheck*/ false);
	UE_LOG(LogPTGameplay, Log, TEXT("%s went through %s to %s"), *GetNameSafe(PS), *Portal.GetPortalId().ToString(), *Destination->GetPortalId().ToString());
	return true;
}

namespace PTChestOffer
{
	FText ChoiceName(const FPTChestChoice& Choice)
	{
		return FText::FromStringTable(PTGameplayStringTables::World, Choice.NameKey);
	}

	/** What a chest holds, in one line ("5 x Great Orb, 600 coins"). */
	FText Contents(const FPTChestChoice& Choice, const UPTItemSubsystem* Items)
	{
		TArray<FText> Parts;
		const FPTItemDefinition* Item = Items && Choice.ItemCount > 0 ? Items->FindItem(Choice.ItemId) : nullptr;
		if (Item)
		{
			Parts.Add(FText::Format(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Chest.Choice.Item")), FText::AsNumber(Choice.ItemCount), Item->GetDisplayName()));
		}
		if (Choice.Money > 0)
		{
			Parts.Add(FText::Format(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Chest.Choice.Money")), FText::AsNumber(Choice.Money)));
		}
		if (Choice.Xp > 0)
		{
			Parts.Add(FText::Format(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Chest.Choice.Xp")), FText::AsNumber(Choice.Xp)));
		}
		return FText::Join(FText::FromString(TEXT(", ")), Parts);
	}
}

void APTPlayerController::ClientOfferChestChoice_Implementation(APTChestActor* Chest)
{
	const TArray<const FPTChestChoice*> Group = Chest ? GetDefault<UPTChestSettings>()->GetGroup(Chest->GetChoiceGroup()) : TArray<const FPTChestChoice*>();
	if (Group.IsEmpty())
	{
		return;
	}
	// A choice the player makes on screen is the game's own box: every chest of the group and what it holds.
	const UPTItemSubsystem* Items = UPTItemSubsystem::Get(this);
	FPTDialogue Box;
	Box.Speaker = FText::FromStringTable(PTGameplayStringTables::World, TEXT("Chest.Choice.Title"));
	Box.Body = FText::FromStringTable(PTGameplayStringTables::World, TEXT("Chest.Choice.Body"));
	for (const FPTChestChoice* Choice : Group)
	{
		Box.Options.Add(FText::Format(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Chest.Choice.Option")), PTChestOffer::ChoiceName(*Choice),
			PTChestOffer::Contents(*Choice, Items)));
		Box.OptionItemIds.Add(Choice->ItemCount > 0 ? Choice->ItemId : 0);
	}
	Box.Options.Add(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Chest.Choice.Back")));
	const int32 NumOptions = Group.Num();
	OpenDialogue(Box, [WeakThis = TWeakObjectPtr<ThisClass>(this), WeakChest = TWeakObjectPtr<APTChestActor>(Chest), NumOptions](int32 Pick)
	{
		ThisClass* Self = WeakThis.Get();
		if (!Self || !WeakChest.IsValid() || Pick < 0 || Pick >= NumOptions)
		{
			return;
		}
		// Only once, forever: one more question (on the next frame: this box is still closing).
		Self->GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(Self, [Self, WeakChest, Pick]()
		{
			const TArray<const FPTChestChoice*> Again = WeakChest.IsValid() ? GetDefault<UPTChestSettings>()->GetGroup(WeakChest->GetChoiceGroup()) : TArray<const FPTChestChoice*>();
			if (!Again.IsValidIndex(Pick))
			{
				return;
			}
			FPTDialogue Sure;
			Sure.Speaker = FText::FromStringTable(PTGameplayStringTables::World, TEXT("Chest.Choice.Once"));
			Sure.Body = FText::Format(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Chest.Choice.Sure")), PTChestOffer::ChoiceName(*Again[Pick]));
			Sure.Options = { FText::FromStringTable(PTGameplayStringTables::World, TEXT("Chest.Choice.Open")),
				FText::FromStringTable(PTGameplayStringTables::World, TEXT("Chest.Choice.Back")) };
			Self->OpenDialogue(Sure, [WeakSelf = TWeakObjectPtr<ThisClass>(Self), WeakChest, Pick](int32 Answer)
			{
				if (ThisClass* Asking = WeakSelf.Get(); Asking && WeakChest.IsValid() && Answer == 0)
				{
					Asking->ServerChooseChest(WeakChest.Get(), static_cast<uint8>(Pick));
				}
			});
		}));
	});
}

void APTPlayerController::ServerChooseChest_Implementation(APTChestActor* Chest, uint8 Option)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_ChooseChest;
	if (!RpcGuard->CheckRateLimit(Tag))
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const APawn* Trainer = GetPawn();
	const FName Group = Chest ? Chest->GetChoiceGroup() : NAME_None;
	const TArray<const FPTChestChoice*> Choices = GetDefault<UPTChestSettings>()->GetGroup(Group);
	const bool bNear = PS && Trainer && !Group.IsNone() && !UPTCombatLibrary::IsDead(Trainer)
		&& FVector::Dist2D(Chest->GetActorLocation(), Trainer->GetActorLocation()) <= GetDefault<UPTInteractionSettings>()->DialogueActionDistance;
	const EPTChestCheck Check = PTChests::Check(bNear, PS && PS->HasRecord(PTChests::GroupRecord(Group)), Option, Choices.Num());
	if (Check == EPTChestCheck::NotNear || Check == EPTChestCheck::NoOption)
	{
		RpcGuard->Reject(Tag, *FString::Printf(TEXT("not at a chest of a choice group, or the group has no chest %d"), Option));
		return;
	}
	if (Check == EPTChestCheck::AlreadyChosen)
	{
		const int32 Chosen = PTChests::FindChosen(Group, Choices.Num(), [PS](FName Record) { return PS->HasRecord(Record); });
		ClientChestChosen(Group, static_cast<uint8>(FMath::Max(Chosen, 0)), false);
		return;
	}
	// The record first (all or nothing: the reward below never fails, what does not fit goes to the mail).
	PS->AddRecord(PTChests::GroupRecord(Group));
	PS->AddRecord(PTChests::OptionRecord(Group, Option));
	const FPTChestChoice& Choice = *Choices[Option];
	const FString Reason = FString::Printf(TEXT("chest %s.%d"), *Group.ToString(), Option);
	if (Choice.Xp > 0)
	{
		PS->AddTrainerXp(Choice.Xp, *Reason);
	}
	if (Choice.Money > 0 && PS->GetWallet())
	{
		PS->GetWallet()->Add(Choice.Money, *Reason);
	}
	int32 Mailed = 0;
	if (Choice.ItemCount > 0 && PS->GetInventory())
	{
		PS->GetInventory()->GrantItem(Choice.ItemId, Choice.ItemCount, FName(*Reason), &Mailed);
	}
	if (IPTPersistence* Store = IPTPersistence::Find(this))
	{
		Store->SaveSoon(*PS);
	}
	UE_LOG(LogPTGameplay, Log, TEXT("Chest: %s took %s (item %d x%d, money %lld, xp %lld, %d to the mail)"), *PS->GetPlayerName(), *Reason,
		Choice.ItemId, Choice.ItemCount, Choice.Money, Choice.Xp, Mailed);
	ClientChestChosen(Group, Option, true);
}

void APTPlayerController::SendKnownChests()
{
	const APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	if (!PS || !HasAuthority())
	{
		return;
	}
	TArray<FName> Chests;
	for (const FName& Record : PS->GetRecords())
	{
		const FString Text = Record.ToString();
		if (Text.StartsWith(TEXT("chest.")) || Text.StartsWith(TEXT("choice.")))
		{
			Chests.Add(Record);
		}
	}
	ClientKnownChests(Chests);
}

void APTPlayerController::ClientKnownChests_Implementation(const TArray<FName>& ChestRecords)
{
	KnownChestRecords.Append(ChestRecords);
	for (TActorIterator<APTChestActor> It(GetWorld()); It; ++It)
	{
		It->ShowKnownState(*this);
	}
}

void APTPlayerController::ClientChestChosen_Implementation(FName Group, uint8 Option, bool bNew)
{
	NoteChestRecord(PTChests::GroupRecord(Group));
	NoteChestRecord(PTChests::OptionRecord(Group, Option));
	for (TActorIterator<APTChestActor> It(GetWorld()); It; ++It)
	{
		if (It->GetChoiceGroup() == Group)
		{
			It->ShowChoice(Option);
		}
	}
	const TArray<const FPTChestChoice*> Choices = GetDefault<UPTChestSettings>()->GetGroup(Group);
	if (bNew && Choices.IsValidIndex(Option))
	{
		PushToast(EPTToastKind::Info, FText::Format(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Chest.Choice.Opened")), PTChestOffer::ChoiceName(*Choices[Option])),
			FText::FromStringTable(PTGameplayStringTables::World, TEXT("Chest.Choice.InBag")));
	}
}

void APTPlayerController::ClientOpenMirror_Implementation(APTMirrorActor* Mirror)
{
	if (Mirror)
	{
		OnMirrorOpened.Broadcast(Mirror);
	}
}

void APTPlayerController::ServerMirrorLook_Implementation(APTMirrorActor* Mirror, const FPTAppearance& Requested)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_MirrorLook;
	if (!RpcGuard->CheckRateLimit(Tag))
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	const APawn* Trainer = GetPawn();
	const bool bNear = PS && Mirror && Trainer && !UPTCombatLibrary::IsDead(Trainer)
		&& FVector::Dist2D(Mirror->GetActorLocation(), Trainer->GetActorLocation()) <= GetDefault<UPTInteractionSettings>()->DialogueActionDistance;
	const EPTMirrorCheck Check = PS ? PTMirror::Check(bNear, PS->GetAppearance(), Requested) : EPTMirrorCheck::NotNear;
	if (Check != EPTMirrorCheck::Ok)
	{
		RpcGuard->Reject(Tag, Check == EPTMirrorCheck::NotNear ? TEXT("not at a mirror") : TEXT("a mirror never changes the body"));
		return;
	}
	FString Reason;
	if (PS->TryApplyAppearance(Requested, EPTAppearanceChangeSource::Player, Reason) != EPTAppearanceResult::Applied)
	{
		RpcGuard->Reject(Tag, *Reason);
		return;
	}
	if (IPTPersistence* Store = IPTPersistence::Find(this))
	{
		Store->SaveSoon(*PS);
	}
}

// --- Trading between two players ---

void APTPlayerController::ServerTradeInvite_Implementation(const FString& Name)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_TradeInvite;
	if (!RpcGuard->CheckRateLimit(Tag))
	{
		return;
	}
	if (Name.IsEmpty() || Name.Len() > 32)
	{
		RpcGuard->Reject(Tag, TEXT("no name"));
		return;
	}
	if (UPTTradeSubsystem* Trades = UPTTradeSubsystem::Get(this))
	{
		Trades->Invite(*this, Name);
	}
}

void APTPlayerController::ServerTradeAnswer_Implementation(bool bAccept)
{
	if (RpcGuard->CheckRateLimit(PTNetTags::Net_Action_TradeAnswer))
	{
		if (UPTTradeSubsystem* Trades = UPTTradeSubsystem::Get(this))
		{
			Trades->Answer(*this, bAccept);
		}
	}
}

void APTPlayerController::ServerTradeOffer_Implementation(const TArray<FPTTradeLine>& Lines, int64 Money)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_TradeOffer;
	if (!RpcGuard->CheckRateLimit(Tag))
	{
		return;
	}
	UPTTradeSubsystem* Trades = UPTTradeSubsystem::Get(this);
	if (Trades && !Trades->SetOffer(*this, Lines, Money))
	{
		RpcGuard->Reject(Tag, *FString::Printf(TEXT("a malformed offer (%d lines, money %lld)"), Lines.Num(), Money));
	}
}

void APTPlayerController::ServerTradeCreatures_Implementation(const TArray<FGuid>& Creatures)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_TradeOffer;
	if (!RpcGuard->CheckRateLimit(Tag))
	{
		return;
	}
	UPTTradeSubsystem* Trades = UPTTradeSubsystem::Get(this);
	if (Trades && !Trades->SetCreatureOffer(*this, Creatures))
	{
		RpcGuard->Reject(Tag, *FString::Printf(TEXT("a malformed creature offer (%d creatures)"), Creatures.Num()));
	}
}

void APTPlayerController::ServerTradeReady_Implementation(bool bReady)
{
	if (RpcGuard->CheckRateLimit(PTNetTags::Net_Action_TradeReady))
	{
		if (UPTTradeSubsystem* Trades = UPTTradeSubsystem::Get(this))
		{
			Trades->SetReady(*this, bReady);
		}
	}
}

void APTPlayerController::ServerTradeConfirm_Implementation()
{
	if (RpcGuard->CheckRateLimit(PTNetTags::Net_Action_TradeConfirm))
	{
		if (UPTTradeSubsystem* Trades = UPTTradeSubsystem::Get(this))
		{
			Trades->Confirm(*this);
		}
	}
}

void APTPlayerController::ServerTradeCancel_Implementation()
{
	if (RpcGuard->CheckRateLimit(PTNetTags::Net_Action_TradeCancel))
	{
		if (UPTTradeSubsystem* Trades = UPTTradeSubsystem::Get(this))
		{
			Trades->Cancel(*this);
		}
	}
}

void APTPlayerController::ClientTradeInvite_Implementation(const FString& From)
{
	// A choice the player makes on screen is the game's own box.
	FPTDialogue Box;
	Box.Speaker = FText::FromStringTable(PTGameplayStringTables::World, TEXT("Trade.Invite.Title"));
	Box.Body = FText::Format(FText::FromStringTable(PTGameplayStringTables::World, TEXT("Trade.Invite.Body")), FText::AsCultureInvariant(From));
	Box.Options = { FText::FromStringTable(PTGameplayStringTables::World, TEXT("Trade.Invite.Yes")),
		FText::FromStringTable(PTGameplayStringTables::World, TEXT("Trade.Invite.No")) };
	OpenDialogue(Box, [WeakThis = TWeakObjectPtr<ThisClass>(this)](int32 Pick)
	{
		if (ThisClass* Self = WeakThis.Get())
		{
			Self->ServerTradeAnswer(Pick == 0);
		}
	});
}

void APTPlayerController::ClientTradeView_Implementation(const FPTTradeView& View)
{
	TradeView = View;
	OnTradeView.Broadcast();
}

void APTPlayerController::ClientTradeNotice_Implementation(uint8 Notice, const FString& Name)
{
	static const TCHAR* const Keys[] = { TEXT("Trade.Notice.Invited"), TEXT("Trade.Notice.Declined"), TEXT("Trade.Notice.Busy"),
		TEXT("Trade.Notice.TooFar"), TEXT("Trade.Notice.Cancelled"), TEXT("Trade.Notice.Done"), TEXT("Trade.Notice.Failed") };
	if (Notice < UE_ARRAY_COUNT(Keys))
	{
		PushToast(EPTToastKind::Info, FText::FromStringTable(PTGameplayStringTables::World, TEXT("Trade.Title")),
			FText::Format(FText::FromStringTable(PTGameplayStringTables::World, Keys[Notice]), FText::AsCultureInvariant(Name)));
	}
}

void APTPlayerController::RefreshKeyboardMappings()
{
	if (!InputConfig || !InputConfig->KeyboardMouseContext)
	{
		return;
	}
	if (!KeyboardContext)
	{
		KeyboardContext = DuplicateObject<UInputMappingContext>(InputConfig->KeyboardMouseContext, this);
	}
	const auto& Defaults = InputConfig->KeyboardMouseContext->GetMappings();
	TMap<FName, FKey> Keys;
	for (const FEnhancedActionKeyMapping& Mapping : Defaults)
	{
		Keys.Add(Mapping.Key.GetFName(), Mapping.Key);
	}
	if (const UPTOptionsSubsystem* Options = UPTOptionsSubsystem::Get(this))
	{
		for (const FEnhancedActionKeyMapping& Mapping : Defaults)
		{
			if (const FKey* Saved = Options->KeyboardKeys.Find(Mapping.Key.GetFName()))
			{
				PTInputRemap::Assign(Keys, Mapping.Key.GetFName(), *Saved);
			}
		}
	}
	for (int32 Index = 0; Index < Defaults.Num(); ++Index)
	{
		KeyboardContext->GetMapping(Index).Key = Keys.FindChecked(Defaults[Index].Key.GetFName());
	}
	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Input->RequestRebuildControlMappings();
	}
}

bool APTPlayerController::RemapKeyboard(int32 MappingIndex, FKey Key, bool bSave)
{
	if (!KeyboardContext || !InputConfig || !InputConfig->KeyboardMouseContext)
	{
		return false;
	}
	const auto& Defaults = InputConfig->KeyboardMouseContext->GetMappings();
	if (!Defaults.IsValidIndex(MappingIndex))
	{
		return false;
	}
	TMap<FName, FKey> Keys;
	for (int32 Index = 0; Index < Defaults.Num(); ++Index)
	{
		Keys.Add(Defaults[Index].Key.GetFName(), KeyboardContext->GetMapping(Index).Key);
	}
	if (!PTInputRemap::Assign(Keys, Defaults[MappingIndex].Key.GetFName(), Key))
	{
		return false;
	}
	for (int32 Index = 0; Index < Defaults.Num(); ++Index)
	{
		KeyboardContext->GetMapping(Index).Key = Keys.FindChecked(Defaults[Index].Key.GetFName());
	}
	if (UPTOptionsSubsystem* Options = UPTOptionsSubsystem::Get(this); Options && bSave)
	{
		Options->KeyboardKeys = Keys;
		Options->SaveKeyboardKeys();
	}
	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Input->RequestRebuildControlMappings();
	}
	return true;
}

FKey APTPlayerController::GetKeyboardKey(const UInputAction* Action) const
{
	if (KeyboardContext && Action)
	{
		for (const FEnhancedActionKeyMapping& Mapping : KeyboardContext->GetMappings())
		{
			if (Mapping.Action == Action)
			{
				return Mapping.Key;
			}
		}
	}
	return FKey();
}

void APTPlayerController::ServerPassClaim_Implementation(FName SeasonId, int32 Level)
{
	const FGameplayTag Tag = PTNetTags::Net_Action_PassClaim;
	if (!RpcGuard->CheckRateLimit(Tag))
	{
		return;
	}
	APTPlayerState* PS = GetPlayerState<APTPlayerState>();
	// A level not reached or already claimed (a double click) is an honest request: the notice answers it.
	const bool bSuccess = PS && PS->GetSeasonPass()->Claim(SeasonId, Level);
	ClientPassClaimResult(bSuccess);
}

void APTPlayerController::ClientPassClaimResult_Implementation(bool bSuccess)
{
	PushToast(EPTToastKind::Info, FText::FromStringTable(TEXT("PTUI"), TEXT("Pass.Title")),
		FText::FromStringTable(TEXT("PTUI"), bSuccess ? TEXT("Pass.Delivered") : TEXT("Pass.Refused")));
}
