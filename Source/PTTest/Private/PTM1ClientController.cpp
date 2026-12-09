// Copyright TamerOnline. All Rights Reserved.

#include "PTM1ClientController.h"
#include "Hud/PTOptionsWidget.h"
#include "PTOptionsSubsystem.h"
#include "InputMappingContext.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "UObject/GarbageCollection.h"
#include "World/PTFieldObstacle.h"
#include "Social/PTPartyPanelWidget.h"
#include "Social/PTTradeWidget.h"
#include "Economy/PTMarketWidget.h"
#include "Social/PTCommunityWidget.h"
#include "Social/PTChatWidget.h"
#include "Combat/PTMoveBarWidget.h"
#include "Appearance/PTMirrorWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/WrapBox.h"
#include "Common/PTIndexedButton.h"
#include "World/PTAncient.h"
#include "Interaction/PTNpcActor.h"
#include "World/PTCitizenship.h"
#include "World/PTHeadbutt.h"
#include "World/PTFishing.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interaction/PTMirrorActor.h"
#include "Interaction/PTChestChoice.h"
#include "Interaction/PTChestActor.h"
#include "Quests/PTQuests.h"
#include "SeasonPass/PTSeasonPass.h"
#include "Appearance/PTLocalTrainerVisuals.h"
#include "Creatures/PTMovesWidget.h"
#include "Items/PTBagWidget.h"
#include "CommonInputSubsystem.h"
#include "Items/PTInventoryComponent.h"
#include "Creatures/PTMoveUpgrades.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTInventoryLogic.h"
#include "PTGameplayTags.h"
#include "Combat/PTCombatSettings.h"
#include "Attributes/PTMovementSet.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTWalletComponent.h"
#include "PTTest.h"
#include "PTTestBotLink.h"
#include "PTTestBots.h"
#include "PTTestResults.h"
#include "PTTestSettings.h"
#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTAppearanceComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Appearance/PTAppearanceSettings.h"
#include "Appearance/PTOutfitDefinition.h"
#include "Attributes/PTDefenseSet.h"
#include "Attributes/PTManaSet.h"
#include "Attributes/PTVitalSet.h"
#include "Characters/PTTrainerCharacter.h"
#include "Combat/PTCombatLibrary.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTDexComponent.h"
#include "UnrealClient.h"
#include "Emote/PTEmoteComponent.h"
#include "Emote/PTEmoteSet.h"
#include "Engine/LocalPlayer.h"
#include "Engine/NetDriver.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "Framework/PTPlayerController.h"
#include "Social/PTSocial.h"
#include "Social/PTTrade.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Framework/PTPlayerState.h"
#include "GameFramework/SpringArmComponent.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "HAL/IConsoleManager.h"
#include "InputAction.h"
#include "Input/PTInputConfig.h"
#include "Interaction/PTInteractableComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/PTNetSettings.h"
#include "Net/PTNetTags.h"
#include "Targeting/PTFocusComponent.h"
#include "Targeting/PTTargetSelectionComponent.h"
#include "Characters/PTCreatureCharacter.h"
#include "Creatures/PTCreatureVisualComponent.h"
#include "Creatures/PTLocalCreatureVisuals.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "EngineUtils.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTPartner.h"
#include "Targeting/PTSelectionRing.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"

namespace
{
	/** ADR-014/020: the interactable says it is lit, and its owner's first mesh shows it: the CPD rim or the outline stencil. */
	bool IsLit(const UPTInteractableComponent* Interactable)
	{
		const AActor* Owner = Interactable ? Interactable->GetOwner() : nullptr;
		const UStaticMeshComponent* Mesh = Owner ? Owner->FindComponentByClass<UStaticMeshComponent>() : nullptr;
		const TArray<float>& Data = Mesh ? Mesh->GetCustomPrimitiveData().Data : TArray<float>();
		const bool bRim = Data.IsValidIndex(PTInteraction::HighlightCpdIndex) && Data[PTInteraction::HighlightCpdIndex] > 0.5f;
		const bool bOutline = Mesh && Mesh->bRenderCustomDepth;
		return Interactable && Interactable->IsHighlighted() && (bRim || bOutline);
	}

	// Check the live widgets, including opacity: HUD refresh timers must never draw over a full screen.
	bool FullScreenHidesHud(UWorld* World, const APTPlayerController* Controller, UClass* ScreenClass)
	{
		if (!Controller || !Controller->IsFullPanelOpen() || !Controller->IsWorldInputBlocked() || !Controller->HasUiList()) { return false; }
		TArray<UUserWidget*> Screens;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Screens, ScreenClass, false);
		if (!Screens.ContainsByPredicate([](const UUserWidget* Widget) { return Widget->IsVisible() && Widget->GetRenderOpacity() > 0.f; })) { return false; }
		for (UClass* Class : { UPTChatWidget::StaticClass(), UPTMoveBarWidget::StaticClass() })
		{
			TArray<UUserWidget*> Widgets;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, Class, false);
			if (Widgets.IsEmpty()) { return false; }
			for (const UUserWidget* Widget : Widgets)
			{
				if (Widget->GetRenderOpacity() != 0.f) { return false; }
			}
		}
		return true;
	}

	bool HudRestored(UWorld* World, const APTPlayerController* Controller)
	{
		if (!Controller || Controller->IsFullPanelOpen() || Controller->IsWorldInputBlocked() || Controller->HasUiList()) { return false; }
		for (UClass* Class : { UPTChatWidget::StaticClass(), UPTMoveBarWidget::StaticClass() })
		{
			TArray<UUserWidget*> Widgets;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, Class, false);
			if (Widgets.IsEmpty()) { return false; }
			for (const UUserWidget* Widget : Widgets)
			{
				if (Widget->GetRenderOpacity() != 1.f) { return false; }
			}
		}
		return true;
	}

	bool TradeBagHasCanvasTargets(UWorld* World)
	{
		TArray<UUserWidget*> Widgets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UPTTradeWidget::StaticClass(), false);
		for (const UUserWidget* Widget : Widgets)
		{
			TArray<UWidget*> Children;
			Widget->WidgetTree->GetAllWidgets(Children);
			for (const UWidget* Child : Children)
			{
				const UWrapBox* Grid = Cast<UWrapBox>(Child);
				if (!Grid || Grid->GetWrapSize() != 744.f) { continue; }
				if (Grid->GetChildrenCount() == 0 || Grid->GetInnerSlotPadding() != FVector2D(8.f, 8.f)) { return false; }
				for (int32 Index = 0; Index < Grid->GetChildrenCount(); ++Index)
				{
					const USizeBox* CellSize = Cast<USizeBox>(Grid->GetChildAt(Index));
					const UVerticalBox* Cell = CellSize ? Cast<UVerticalBox>(CellSize->GetContent()) : nullptr;
					const UPTIndexedButton* Add = Cell ? Cast<UPTIndexedButton>(Cell->GetChildAt(0)) : nullptr;
					const USizeBox* Target = Add ? Cast<USizeBox>(Add->GetContent()) : nullptr;
					if (!Target || Target->GetWidthOverride() != 60.f || Target->GetHeightOverride() != 60.f) { return false; }
				}
				return true;
			}
		}
		return false;
	}

	using PTM1::EStep;

	const UPTTestSettings& Settings() { return *GetDefault<UPTTestSettings>(); }

	double Now() { return FPlatformTime::Seconds(); }

	FString YesNo(bool bValue) { return bValue ? TEXT("yes") : TEXT("no"); }

	int32 GetBurst(const FGameplayTag& Action) { return GetDefault<UPTNetSettings>()->GetRule(Action).Burst; }

	int32 RegionIndex(const FString& Region)
	{
		const int64 Value = StaticEnum<EPTAppearanceRegion>()->GetValueByNameString(Region);
		return (Value == INDEX_NONE || Value >= FPTAppearance::NumRegions) ? 0 : static_cast<int32>(Value);
	}

	FString DescribeBody(const APTTrainerCharacter* Body)
	{
		const FPTAppearance* Appearance = PTTestBots::GetBodyAppearance(Body);
		return Appearance ? PTTestBots::Describe(*Appearance) : FString(TEXT("(no body)"));
	}

	uint8 EmoteSequence(const APTTrainerCharacter* Body)
	{
		const UPTEmoteComponent* Emote = Body ? Body->GetEmote() : nullptr;
		return Emote ? Emote->GetEmoteState().Sequence : 0;
	}

	bool IsEmoting(const APTTrainerCharacter* Body)
	{
		const UPTEmoteComponent* Emote = Body ? Body->GetEmote() : nullptr;
		return Emote && Emote->IsEmoting();
	}
}

void UPTM1ClientController::OnInit()
{
	FParse::Value(FCommandLine::Get(), TEXT("PTBot="), BotIndex);
	if (BotIndex < 1 || BotIndex > PTM1::NumBots)
	{
		UE_LOG(LogPTTest, Error, TEXT("PTM1ClientController needs -PTBot=1..%d (got %d)"), PTM1::NumBots, BotIndex);
		EndTest(2);
		return;
	}
	FParse::Value(FCommandLine::Get(), TEXT("PTServer="), ServerAddress);
	// The ball key throws at once for a bot (this process only): the mouse's aim is a pure rule with its unit test.
	GetMutableDefault<UPTCreatureSettings>()->bBallAimWithMouse = false;
	// The project's own trainer on every machine (this process only), whatever pt.LocalTrainerPack says.
	UPTLocalTrainerVisuals::bEnabled = false;
	NextConnectAt = Now() + Settings().ConnectRetrySeconds;
	Corrections = MakeUnique<FPTTestCorrectionCounter>();
	Corrections->Start();
	// The Gauntlet tick runs once a second; input injection and walking need every frame.
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ThisClass::TickFrame));
	UE_LOG(LogPTTest, Display, TEXT("Bot %d started"), BotIndex);
}

void UPTM1ClientController::BeginDestroy()
{
	if (TickHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickHandle);
		TickHandle.Reset();
	}
	if (Corrections)
	{
		Corrections->Stop();
	}
	Super::BeginDestroy();
}

// --- Frame loop ---

bool UPTM1ClientController::TickFrame(float DeltaTime)
{
	if (ExitAt > 0.0)
	{
		if (Now() >= ExitAt)
		{
			ExitAt = 0.0;
			EndTest(PTTestResults::CountFailures(AllResults) > 0 ? 1 : 0);
		}
		return true;
	}

	APTPlayerController* Controller = GetController();
	if (Controller && AnswerSource.Get() != Controller)
	{
		AnswerSource = Controller;
		Controller->OnInteractionResult.AddUObject(this, &ThisClass::OnInteractionAnswer);
	}

	UPTTestBotLink* CurrentLink = Link.Get();
	if (!CurrentLink && Controller)
	{
		CurrentLink = Controller->FindComponentByClass<UPTTestBotLink>();
		Link = CurrentLink;
	}
	if (!CurrentLink)
	{
		// Started before the server listened (uncooked servers load slowly): a failed connect lands on a standalone map.
		const UWorld* World = GetWorld();
		if (CurrentStep == 0 && World && World->GetNetMode() == NM_Standalone && !ServerAddress.IsEmpty() && Now() >= NextConnectAt)
		{
			NextConnectAt = Now() + Settings().ConnectRetrySeconds;
			UE_LOG(LogPTTest, Display, TEXT("Bot %d: connecting to %s"), BotIndex, *ServerAddress);
			GEngine->Exec(GetWorld(), *FString::Printf(TEXT("open %s"), *ServerAddress));
		}
		if (CurrentStep > 0)
		{
			// The server went away mid-run.
			FPTTestCheckResult& Lost = AllResults.AddDefaulted_GetRef();
			Lost.Step = PTM1::StepName(static_cast<EStep>(CurrentStep));
			Lost.Bot = BotIndex;
			Lost.Check = TEXT("connected to the server");
			Lost.Expected = TEXT("connected");
			Lost.Actual = TEXT("lost the server");
			EndRun();
		}
		// Never linked: the server or the connection failed; Gauntlet's MaxDuration (or the runner's timeout) ends it.
		return true;
	}

	if (!bHelloSent)
	{
		CurrentLink->ServerHello(BotIndex);
		bHelloSent = true;

		// A hardware gamepad feeds every bot process at once (a resting stick walks them off the map). The runner starts
		// bots with -DisablePlugins=XInputDevice; anything still connected besides keyboard and mouse fails the run.
		TArray<FInputDeviceId> Devices;
		const int32 DeviceCount = IPlatformInputDeviceMapper::Get().GetAllConnectedInputDevices(Devices);
		if (DeviceCount > 1)
		{
			FPTTestCheckResult& Device = SetupResults.AddDefaulted_GetRef();
			Device.Step = TEXT("Setup");
			Device.Bot = BotIndex;
			Device.Check = TEXT("no input device besides keyboard and mouse");
			Device.Expected = TEXT("1 device");
			Device.Actual = FString::Printf(TEXT("%d devices"), DeviceCount);
			UE_LOG(LogPTTest, Error, TEXT("%s"), *Device.ToLogLine());
		}
	}

	const int32 ServerStep = CurrentLink->GetStep();
	if (ServerStep != CurrentStep)
	{
		if (bStepOpen)
		{
			FinishStep(); // the server moved on (timed out on us): report what we have
		}
		CurrentStep = ServerStep;
		if (static_cast<EStep>(CurrentStep) == EStep::Done)
		{
			EndRun();
			return true;
		}
		if (CurrentStep > 0)
		{
			StartStep(CurrentStep);
		}
	}

	if (bStepOpen)
	{
		Runner.Tick();
		if (Runner.IsSettled() || Now() >= StepDeadline)
		{
			FinishStep();
		}
	}
	return true;
}

void UPTM1ClientController::StartStep(int32 Step)
{
	const EStep StepId = static_cast<EStep>(Step);
	Runner.Reset();
	StepDeadline = Now() + FMath::Max(1.f, Settings().GetStepTimeout(PTM1::StepKey(StepId)) - Settings().ClientTimeoutMargin);
	bStepOpen = true;
	UE_LOG(LogPTTest, Display, TEXT("Bot %d: step %s"), BotIndex, PTM1::StepName(StepId));
	MarkHeartbeatActive(PTM1::StepName(StepId));
	BuildStep(StepId);
}

void UPTM1ClientController::FinishStep()
{
	bStepOpen = false;
	TArray<FPTTestCheckResult> Results = Runner.Finish(PTM1::StepName(static_cast<EStep>(CurrentStep)), BotIndex);
	// Setup failures travel with the first report, so the server's result file has them.
	Results.Insert(SetupResults, 0);
	SetupResults.Reset();
	PTTestResults::Log(Results);
	AllResults.Append(Results);
	if (UPTTestBotLink* CurrentLink = Link.Get())
	{
		CurrentLink->ServerReportStep(CurrentStep, Results);
	}
}

void UPTM1ClientController::EndRun()
{
	TMap<FString, FString> Extra;
	Extra.Add(TEXT("bot"), FString::FromInt(BotIndex));
	Extra.Add(TEXT("corrections_total"), FString::FromInt(GetOwnCorrections()));
	PTTestResults::Write(FString::Printf(TEXT("bot%d"), BotIndex), AllResults, Extra);
	UE_LOG(LogPTTest, Display, TEXT("Bot %d done: %d checks, %d failed"), BotIndex, AllResults.Num(), PTTestResults::CountFailures(AllResults));
	ExitAt = Now() + 1.0; // let the log flush
}

// --- World ---

APTPlayerController* UPTM1ClientController::GetController() const
{
	return Cast<APTPlayerController>(GetFirstPlayerController());
}

APTTrainerCharacter* UPTM1ClientController::GetOwnBody() const
{
	const APTPlayerController* Controller = GetController();
	return Controller ? Controller->GetTrainerBody() : nullptr;
}

TArray<int32> UPTM1ClientController::OtherBots() const
{
	TArray<int32> Others;
	for (int32 Bot = 1; Bot <= PTM1::ActiveBots(); ++Bot)
	{
		if (Bot != BotIndex)
		{
			Others.Add(Bot);
		}
	}
	return Others;
}

void UPTM1ClientController::InjectAction(const UInputAction* Action, const FVector& Value) const
{
	const APTPlayerController* Controller = GetController();
	UEnhancedInputLocalPlayerSubsystem* Subsystem = Controller ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer()) : nullptr;
	if (Subsystem && Action)
	{
		// The same path as the touch controls (PTTouchInput): modifiers and triggers run as for a real key.
		Subsystem->InjectInputForAction(Action, FInputActionValue(Action->ValueType, Value), {}, {});
	}
}

void UPTM1ClientController::InjectMoveToward(const FVector& WorldDirection) const
{
	const APTPlayerController* Controller = GetController();
	const APTTrainerCharacter* Body = GetOwnBody();
	const UPTInputConfig* Config = Controller ? Controller->GetInputConfig() : nullptr;
	if (!Body || !Config || !Body->GetCameraArm())
	{
		return;
	}
	// IA_Move is camera relative (X = right, Y = forward): undo the camera yaw (PTCameraMath::MoveDirectionFromYaw).
	const FRotator Yaw(0.f, Body->GetCameraArm()->GetComponentRotation().Yaw, 0.f);
	const FVector Direction = WorldDirection.GetSafeNormal2D();
	const FVector2D Input(FVector::DotProduct(Direction, Yaw.RotateVector(FVector::RightVector)), FVector::DotProduct(Direction, Yaw.RotateVector(FVector::ForwardVector)));
	InjectAction(Config->Move, FVector(Input.GetSafeNormal(), 0.f));
}

void UPTM1ClientController::OnInteractionAnswer(UPTInteractableComponent* Interactable, EPTInteractionOutcome Outcome, const FText& Message)
{
	Answers.Add({ Interactable, Outcome });
	UE_LOG(LogPTTest, Display, TEXT("Bot %d: %s answered %s"), BotIndex, *GetNameSafe(Interactable ? Interactable->GetOwner() : nullptr),
		*StaticEnum<EPTInteractionOutcome>()->GetNameStringByValue(static_cast<int64>(Outcome)));
}

int32 UPTM1ClientController::CountAnswers(const UPTInteractableComponent* Interactable, EPTInteractionOutcome Outcome) const
{
	int32 Count = 0;
	for (int32 Index = AnswersAtStart; Index < Answers.Num(); ++Index)
	{
		Count += (Interactable && Answers[Index].Target.Get() == Interactable && Answers[Index].Outcome == Outcome) ? 1 : 0;
	}
	return Count;
}

FVector UPTM1ClientController::PointNear(const UPTInteractableComponent* A, const UPTInteractableComponent* B, float Extra) const
{
	const APTTrainerCharacter* Body = GetOwnBody();
	if (!A || !Body)
	{
		return Body ? Body->GetActorLocation() : FVector::ZeroVector;
	}
	const FVector LocA = A->GetComponentLocation();
	const FVector LocB = B ? B->GetComponentLocation() : LocA;
	const FVector Mid = (LocA + LocB) * 0.5;
	const FVector ToBody = Body->GetActorLocation() - Mid;
	FVector Side = ToBody.GetSafeNormal2D();
	if (B && B != A)
	{
		// Beside the pair, never in line with it: across the A-B line, on the bot's side, so both are equally close.
		// (Along the bot's approach, a bot coming in line with the pair stopped next to one and out of range of the other.)
		const FVector Across = FVector::CrossProduct(LocB - LocA, FVector::UpVector).GetSafeNormal2D();
		Side = FVector::DotProduct(ToBody, Across) >= 0.f ? Across : -Across;
	}
	// Close enough that both are inside 80% of the shorter range.
	const float Range = 0.8f * FMath::Min(A->GetEffectiveRange(), B ? B->GetEffectiveRange() : A->GetEffectiveRange());
	const float HalfGap = FVector::Dist2D(LocA, LocB) * 0.5f;
	const float Out = HalfGap < Range ? FMath::Sqrt(FMath::Square(Range) - FMath::Square(HalfGap)) : Settings().ApproachDistance;
	return Mid + Side * (FMath::Min(Out, Settings().ApproachDistance) + Extra);
}

void UPTM1ClientController::AddApproachPair(TFunction<UPTInteractableComponent*()> A, TFunction<UPTInteractableComponent*()> B)
{
	// In from farther out on the same line, so the last steps face the pair (the trainer turns toward its movement and
	// the focus cone follows the facing); then wait until both are candidates before any focus press.
	Runner.AddTask(TaskWalkTo([this, A, B]() { return PointNear(A(), B(), Settings().ApproachDistance); }));
	Runner.AddTask(TaskWalkTo([this, A, B]() { return PointNear(A(), B()); }));
	Runner.AddTask(TaskWaitUntil([this, A, B]()
	{
		const APTTrainerCharacter* Body = GetOwnBody();
		auto InRange = [Body](const UPTInteractableComponent* Target)
		{
			return Body && Target && FVector::Dist(Body->GetActorLocation(), Target->GetFocusLocation()) <= Target->GetFocusRange();
		};
		return InRange(A()) && InRange(B());
	}, 2.f));
}

float UPTM1ClientController::FacingAngle(const AActor* From, const AActor* To)
{
	if (!From || !To)
	{
		return -1.f;
	}
	const FVector Direction = (To->GetActorLocation() - From->GetActorLocation()).GetSafeNormal2D();
	return Direction.IsNearlyZero() ? 0.f : FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(From->GetActorForwardVector().GetSafeNormal2D(), Direction), -1.f, 1.f)));
}

APTCreatureCharacter* UPTM1ClientController::FindNearestWild(int32 SpeciesId, float Radius) const
{
	const APTTrainerCharacter* Body = GetOwnBody();
	APTCreatureCharacter* Nearest = nullptr;
	float Best = FMath::Square(Radius);
	for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Body && It; ++It)
	{
		const float Dist = FVector::DistSquared2D(It->GetActorLocation(), Body->GetActorLocation());
		if (!It->IsPartner() && It->GetSpeciesId() == SpeciesId && !UPTCombatLibrary::IsDead(*It) && Dist < Best)
		{
			Nearest = *It;
			Best = Dist;
		}
	}
	return Nearest;
}

APTCreatureCharacter* UPTM1ClientController::FindOwnPartner() const
{
	// The player state's active partner isn't replicated to clients; the partner's owner is.
	const APTPlayerController* Controller = GetController();
	for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Controller && It; ++It)
	{
		if (It->IsPartner() && It->GetOwner() == Controller)
		{
			return *It;
		}
	}
	return nullptr;
}

void UPTM1ClientController::AddRecallIfOutTasks()
{
	// Toggling with no partner out would release the next one (a partner may have fainted and gone back by itself).
	Runner.AddTask(TaskDo([this]()
	{
		const APTPlayerController* Controller = GetController();
		const UPTInputConfig* Config = Controller ? Controller->GetInputConfig() : nullptr;
		const APTCreatureCharacter* Partner = FindOwnPartner();
		if (Partner && !UPTCombatLibrary::IsDead(Partner) && Config)
		{
			InjectAction(Config->TogglePartner.Get(), FVector(1.f, 0.f, 0.f));
		}
	}));
	Runner.AddTask(TaskWaitUntil([this]() { return FindOwnPartner() == nullptr; }, 6.f));
}

void UPTM1ClientController::AddFinishOffTasks(TFunction<APTCreatureCharacter*()> GetCreature)
{
	const UPTTestSettings& S = Settings();
	Runner.AddTask(TaskDo([this, GetCreature]()
	{
		if (APTCreatureCharacter* Creature = GetCreature(); Creature && GetController())
		{
			GetController()->GetTargetSelection()->RequestSelect(Creature);
		}
	}));
	Runner.AddTask(TaskWait(S.TargetCommandGap));
	for (int32 Hit = 0; Hit < S.TargetDamageMaxHits; ++Hit)
	{
		Runner.AddTask(TaskDo([this, GetCreature, Power = S.WildFinishPower]()
		{
			const APTCreatureCharacter* Creature = GetCreature();
			if (Creature && !UPTCombatLibrary::IsDead(Creature) && GetController())
			{
				GetController()->ConsoleCommand(FString::Printf(TEXT("PTDamageTarget %.0f Normal"), Power), /*bWriteToLog*/ false);
			}
		}));
		Runner.AddTask(TaskWait(S.TargetCommandGap));
	}
}

TArray<float> UPTM1ClientController::GetOwnCorrectionErrors() const
{
	const APTTrainerCharacter* Body = GetOwnBody();
	return (Body && Corrections) ? Corrections->GetRealErrors(Body->GetName()) : TArray<float>();
}

int32 UPTM1ClientController::GetOwnCorrections() const
{
	return GetOwnCorrectionErrors().Num();
}

void UPTM1ClientController::AddCorrectionCheck(const FString& Name, int32 MaxCount, float MaxError)
{
	const FString Expected = MaxError > 0.f
		? FString::Printf(TEXT("<= %d real, each <= %.0f cm"), MaxCount, MaxError)
		: FString::Printf(TEXT("<= %d real"), MaxCount);
	Runner.AddFinalCheck(Name, Expected, [this, Name, MaxCount, MaxError](FString& Actual)
	{
		// Corrections logged while this bot ran below CorrectionMinFps are its own hitches (a starved background process),
		// not the network code: they are logged and left out of the count. The limits never change.
		const TArray<float> All = GetOwnCorrectionErrors();
		const APTTrainerCharacter* Body = GetOwnBody();
		const TArray<float> Fps = (Body && Corrections) ? Corrections->GetRealFps(Body->GetName()) : TArray<float>();
		const float MinFps = Settings().CorrectionMinFps;
		float Largest = 0.f;
		int32 Count = 0;
		int32 Ignored = 0;
		for (int32 Index = FMath::Min(CorrectionsAtStart, All.Num()); Index < All.Num(); ++Index)
		{
			const float FrameRate = Fps.IsValidIndex(Index) ? Fps[Index] : MinFps;
			if (FrameRate < MinFps)
			{
				++Ignored;
				UE_LOG(LogPTTest, Display, TEXT("Bot %d: %s: a %.1f cm correction ignored for low fps (%.1f fps < %.0f)"), BotIndex, *Name, All[Index], FrameRate, MinFps);
				continue;
			}
			++Count;
			Largest = FMath::Max(Largest, All[Index]);
		}
		Actual = Ignored > 0
			? FString::Printf(TEXT("%d real, largest %.1f cm (%d ignored for low fps)"), Count, Largest, Ignored)
			: FString::Printf(TEXT("%d real, largest %.1f cm"), Count, Largest);
		return Count <= MaxCount && (MaxError <= 0.f || Largest <= MaxError);
	});
}

void UPTM1ClientController::SetPacketLoss(bool bClean)
{
#if DO_ENABLE_NET_TEST
	UNetDriver* Driver = GetWorld() ? GetWorld()->GetNetDriver() : nullptr;
	if (!Driver)
	{
		return;
	}
	FPacketSimulationSettings Emulation = Driver->PacketSimulationSettings;
	if (!bRunLossKnown)
	{
		// The run's loss, from -PktLoss / -PktIncomingLoss; the lag is never touched.
		RunPktLoss = Emulation.PktLoss;
		RunPktIncomingLoss = Emulation.PktIncomingLoss;
		bRunLossKnown = true;
	}
	const int32 Loss = bClean ? 0 : RunPktLoss;
	const int32 IncomingLoss = bClean ? 0 : RunPktIncomingLoss;
	if (Emulation.PktLoss != Loss || Emulation.PktIncomingLoss != IncomingLoss)
	{
		Emulation.PktLoss = Loss;
		Emulation.PktIncomingLoss = IncomingLoss;
		Driver->SetPacketSimulationSettings(Emulation);
		UE_LOG(LogPTTest, Display, TEXT("Bot %d: packet loss %d%% out, %d%% in"), BotIndex, Loss, IncomingLoss);
	}
#endif
}

// --- Tasks ---

FPTTestStepRunner::FTask UPTM1ClientController::TaskWait(float Seconds) const
{
	double End = -1.0;
	return [End, Seconds]() mutable
	{
		if (End < 0.0)
		{
			End = Now() + Seconds;
		}
		return Now() >= End;
	};
}

FPTTestStepRunner::FTask UPTM1ClientController::TaskDo(TFunction<void()> Action) const
{
	return [Action = MoveTemp(Action)]()
	{
		Action();
		return true;
	};
}

FPTTestStepRunner::FTask UPTM1ClientController::TaskExec(const FString& Command) const
{
	return [this, Command]()
	{
		if (APTPlayerController* Controller = GetController())
		{
			UE_LOG(LogPTTest, Display, TEXT("Bot %d: %s"), BotIndex, *Command);
			Controller->ConsoleCommand(Command, /*bWriteToLog*/ true);
		}
		return true;
	};
}

FPTTestStepRunner::FTask UPTM1ClientController::TaskPress(TFunction<const UInputAction*()> GetAction, int32 Count) const
{
	int32 Frame = 0;
	return [this, GetAction = MoveTemp(GetAction), Count, Frame]() mutable
	{
		// Even frames press, odd frames release: each press is a fresh Started.
		if (Frame % 2 == 0)
		{
			InjectAction(GetAction(), FVector(1.f, 0.f, 0.f));
		}
		return ++Frame >= Count * 2;
	};
}

FPTTestStepRunner::FTask UPTM1ClientController::TaskWalkTo(TFunction<FVector()> GetTarget) const
{
	double End = -1.0;
	return [this, GetTarget = MoveTemp(GetTarget), End]() mutable
	{
		if (End < 0.0)
		{
			End = Now() + Settings().WalkTimeout;
		}
		const APTTrainerCharacter* Body = GetOwnBody();
		if (!Body)
		{
			return Now() >= End;
		}
		const FVector ToTarget = GetTarget() - Body->GetActorLocation();
		if (ToTarget.Size2D() <= Settings().ArriveRadius)
		{
			return true;
		}
		if (Now() >= End)
		{
			const APTPlayerController* Controller = GetController();
			UE_LOG(LogPTTest, Warning, TEXT("Bot %d: walk gave up %.0f cm short; trainer=%s pawn=%s local=%d dead=%d mode=%d blocked=%d ignored=%d lastInput=%s"),
				BotIndex, ToTarget.Size2D(), *GetNameSafe(Body), *GetNameSafe(Controller ? Controller->GetPawn().Get() : nullptr),
				Body->IsLocallyControlled(), UPTCombatLibrary::IsDead(Body), static_cast<int32>(Body->GetCharacterMovement()->MovementMode),
				Controller && Controller->IsWorldInputBlocked(), Controller && Controller->IsMoveInputIgnored(), *Body->GetLastMovementInputVector().ToString());
			return true;
		}
		InjectMoveToward(ToTarget);
		return false;
	};
}

FPTTestStepRunner::FTask UPTM1ClientController::TaskWalkSquare(float Seconds) const
{
	double End = -1.0;
	int32 Corner = 0;
	return [this, Seconds, End, Corner]() mutable
	{
		if (End < 0.0)
		{
			End = Now() + Seconds;
		}
		if (Now() >= End)
		{
			return true;
		}
		const APTTrainerCharacter* Body = GetOwnBody();
		if (!Body)
		{
			return false;
		}
		const float Half = Settings().WalkSquareSize * 0.5f;
		const FVector Corners[] = { FVector(Half, Half, 0.f), FVector(Half, -Half, 0.f), FVector(-Half, -Half, 0.f), FVector(-Half, Half, 0.f) };
		const FVector ToCorner = Home + Corners[Corner % 4] - Body->GetActorLocation();
		if (ToCorner.Size2D() <= Settings().ArriveRadius)
		{
			++Corner;
		}
		InjectMoveToward(ToCorner);
		return false;
	};
}

FPTTestStepRunner::FTask UPTM1ClientController::TaskPushMove(const FVector& Direction, float Seconds) const
{
	double End = -1.0;
	return [this, Direction, Seconds, End]() mutable
	{
		if (End < 0.0)
		{
			End = Now() + Seconds;
		}
		if (Now() >= End)
		{
			return true;
		}
		InjectMoveToward(Direction);
		return false;
	};
}

FPTTestStepRunner::FTask UPTM1ClientController::TaskWaitUntil(TFunction<bool()> Condition, float Timeout) const
{
	double End = -1.0;
	return [Condition = MoveTemp(Condition), Timeout, End]() mutable
	{
		if (End < 0.0)
		{
			End = Now() + Timeout;
		}
		// A timeout moves on: the checks after it report what went wrong.
		return Condition() || Now() >= End;
	};
}

FPTTestStepRunner::FTask UPTM1ClientController::TaskFocus(TFunction<UPTInteractableComponent*()> GetTarget) const
{
	int32 Presses = 0;
	double NextPressAt = -1.0;
	return [this, GetTarget = MoveTemp(GetTarget), Presses, NextPressAt]() mutable
	{
		const APTPlayerController* Controller = GetController();
		const UPTFocusComponent* Focus = Controller ? Controller->GetFocus() : nullptr;
		const UPTInteractableComponent* Target = GetTarget();
		if (!Focus || !Target)
		{
			return true;
		}
		if (Focus->GetFocus(EPTFocusChannel::Interact) == Target)
		{
			return true;
		}
		constexpr int32 MaxNudges = 6;
		if (Presses >= MaxNudges)
		{
			return true; // the check after it says the focus never got there
		}
		// Interactables are chosen by facing them (ADR-013: Tab cycles creatures only). Let the focus timer pick first;
		// then nudge the trainer toward the target for NudgeSeconds (the body turns to where it walks), and wait.
		const double FocusInterval = 0.4;
		const double NudgeSeconds = 0.25;
		if (NextPressAt < 0.0)
		{
			NextPressAt = Now() + FocusInterval;
		}
		else if (Now() >= NextPressAt)
		{
			if (const APTTrainerCharacter* Body = GetOwnBody())
			{
				InjectMoveToward(Target->GetOwner()->GetActorLocation() - Body->GetActorLocation());
			}
			if (Now() >= NextPressAt + NudgeSeconds)
			{
				++Presses;
				NextPressAt = Now() + FocusInterval;
			}
		}
		return false;
	};
}

// --- Steps ---

/** 4.15 Surf, 4.16 ChoiceChest, 4.17 Mirror (the dev field pieces of Tools/unreal/m10_dev_field_pieces.py). */
void UPTM1ClientController::BuildFieldStep(EStep Step)
{
	const UPTTestSettings& S = Settings();
	switch (Step)
	{
	case EStep::Surf:
	{
		// Night item 1: with no creature that can Surf the bot walks into the dev pool and is put back on the shore with
		// the notice; with one (species 9 at its trainer level) it swims there and its partner is back in the ball.
		if (BotIndex != 1)
		{
			break;
		}
		auto Swimming = [this]()
		{
			const APTTrainerCharacter* Body = GetOwnBody();
			return Body && Body->GetCharacterMovement() && Body->GetCharacterMovement()->MovementMode == MOVE_Swimming;
		};
		FieldFlags = 0;
		SurfNotices = 0;
		if (APTPlayerController* Controller = GetController())
		{
			Controller->OnPartnerNotice.Remove(SurfNoticeHandle);
			SurfNoticeHandle = Controller->OnPartnerNotice.AddWeakLambda(this, [this](EPTPartnerNotice Notice) { SurfNotices += Notice == EPTPartnerNotice::NeedSurf ? 1 : 0; });
		}
		const FVector Pool = S.SurfPool;
		const FVector Shore = Pool + FVector(900.f, 0.f, 0.f);
		Runner.AddTask(TaskWalkTo([Shore]() { return Shore; }));
		// 1. No Surf: into the water, turned back with the notice.
		Runner.AddTask(TaskWalkTo([Pool]() { return Pool; }));
		Runner.AddTask(TaskDo([this, Swimming]() { FieldFlags |= SurfNotices > 0 ? 1 : 0; FieldFlags |= Swimming() ? 0 : 2; }));
		Runner.AddTask(TaskWalkTo([Shore]() { return Shore; }));
		// 2. A creature with Surf, at the level it needs: into the water, swimming, no notice.
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSetTrainerLevel %d"), S.SurfTrainerLevel)));
		Runner.AddTask(TaskWait(S.MovesCommandGap));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveCreature %d"), S.SurfSpecies)));
		Runner.AddTask(TaskWait(2.f));
		Runner.AddTask(TaskDo([this]() { SurfNotices = 0; }));
		Runner.AddTask(TaskWalkTo([Pool]() { return Pool; }));
		Runner.AddTask(TaskWaitUntil([this, Swimming]() { const bool bIn = Swimming(); FieldFlags |= bIn ? 4 : 0; return bIn; }, 4.f));
		Runner.AddTask(TaskDo([this]() { FieldFlags |= SurfNotices == 0 ? 8 : 0; }));
		Runner.AddTask(TaskWalkTo([Shore]() { return Shore; }));
		const TCHAR* Names[] = { TEXT("no Surf: the deep water says a creature that can Surf is needed"),
			TEXT("no Surf: the bot is not left swimming"), TEXT("with a creature that can Surf: the bot swims in the deep water"),
			TEXT("with it: no notice") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (FieldFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : FString::Printf(TEXT("no (notices %d)"), SurfNotices);
				return bOk;
			});
		}
		break;
	}

	case EStep::ChoiceChest:
	{
		// Night item 17 (interacao.md 6): beside the dev choice chests, choosing the second gives its items once and
		// records the group; choosing again (another chest of the group) gives nothing more.
		if (BotIndex != 1)
		{
			break;
		}
		auto FindChest = [this](int32 Index) -> APTChestActor*
		{
			for (TActorIterator<APTChestActor> It(GetWorld()); It; ++It)
			{
				if (It->GetChoiceGroup() == Settings().ChoiceGroup && It->GetChoiceIndex() == Index)
				{
					return *It;
				}
			}
			return nullptr;
		};
		auto CountOf = [this](int32 ItemId)
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			return PS && PS->GetInventory() ? PS->GetInventory()->CountOf(ItemId) : -1;
		};
		const TArray<const FPTChestChoice*> Choices = GetDefault<UPTChestSettings>()->GetGroup(S.ChoiceGroup);
		const int32 Item = Choices.IsValidIndex(1) ? Choices[1]->ItemId : 0;
		const int32 Count = Choices.IsValidIndex(1) ? Choices[1]->ItemCount : 0;
		const int32 OtherItem = Choices.IsValidIndex(0) ? Choices[0]->ItemId : 0;
		FieldFlags = 0;
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		const FVector Stand = S.ChoiceChestStand;
		Runner.AddTask(TaskWalkTo([Stand]() { return Stand; }));
		Runner.AddTask(TaskDo([this, FindChest]() { if (APTPlayerController* C = GetController(); C && FindChest(1)) { C->ServerChooseChest(FindChest(1), 1); } }));
		Runner.AddTask(TaskWaitUntil([this, CountOf, Item, Count]()
		{
			const bool bGot = Item > 0 && CountOf(Item) == Count;
			FieldFlags |= bGot ? 1 : 0;
			return bGot;
		}, 5.f));
		Runner.AddTask(TaskDo([this]() { const APTPlayerController* C = GetController(); FieldFlags |= C && C->KnowsChestRecord(PTChests::GroupRecord(Settings().ChoiceGroup)) ? 2 : 0; }));
		Runner.AddTask(TaskWait(1.2f));
		Runner.AddTask(TaskDo([this, FindChest]() { if (APTPlayerController* C = GetController(); C && FindChest(0)) { C->ServerChooseChest(FindChest(0), 0); } }));
		Runner.AddTask(TaskWait(1.5f));
		Runner.AddTask(TaskDo([this, CountOf, Item, Count, OtherItem]() { FieldFlags |= CountOf(Item) == Count && (OtherItem == Item || CountOf(OtherItem) <= 0) ? 4 : 0; }));
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		const TCHAR* Names[] = { TEXT("the second chest of the group gives its items"), TEXT("the group's choice is recorded"),
			TEXT("another chest of the group then gives nothing") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (FieldFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : TEXT("no");
				return bOk;
			});
		}
		break;
	}

	case EStep::Mount:
	{
		// Night item 2: with no creature that carries, a ride is refused with the notice; with a flyer (Fly|Ride) the
		// trainer flies above the floor and faster than walking; a second press puts it on foot.
		if (BotIndex != 1)
		{
			break;
		}
		auto Movement = [this]() -> const UCharacterMovementComponent*
		{
			const APTTrainerCharacter* Body = GetOwnBody();
			return Body ? Body->GetCharacterMovement() : nullptr;
		};
		FieldFlags = 0;
		MountNotices.Reset();
		if (APTPlayerController* Controller = GetController())
		{
			Controller->OnPartnerNotice.Remove(SurfNoticeHandle);
			SurfNoticeHandle = Controller->OnPartnerNotice.AddWeakLambda(this, [this](EPTPartnerNotice Notice) { MountNotices.Add(static_cast<uint8>(Notice)); });
		}
		Runner.AddTask(TaskDo([this]() { if (APTPlayerController* C = GetController()) { C->ServerMount(); } }));
		Runner.AddTask(TaskWaitUntil([this]() { const bool b = MountNotices.Contains(static_cast<uint8>(EPTPartnerNotice::NeedRide)); FieldFlags |= b ? 1 : 0; return b; }, 4.f));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSetTrainerLevel %d"), S.SurfTrainerLevel)));
		Runner.AddTask(TaskWait(S.MovesCommandGap));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveCreature %d"), S.FlyerSpecies)));
		Runner.AddTask(TaskWait(2.f));
		Runner.AddTask(TaskDo([this]()
		{
			const APTTrainerCharacter* Body = GetOwnBody();
			MountGroundZ = Body ? Body->GetActorLocation().Z : 0.f;
			if (APTPlayerController* C = GetController()) { C->ServerMount(); }
		}));
		Runner.AddTask(TaskWaitUntil([this, Movement]()
		{
			const bool b = MountNotices.Contains(static_cast<uint8>(EPTPartnerNotice::Flying)) && Movement() && Movement()->MovementMode == MOVE_Flying;
			FieldFlags |= b ? 2 : 0;
			return b;
		}, 5.f));
		const FVector To = S.FlyTo;
		Runner.AddTask(TaskWalkTo([To]() { return To; }));
		Runner.AddTask(TaskDo([this, Movement]()
		{
			const APTTrainerCharacter* Body = GetOwnBody();
			const float Height = Body ? Body->GetActorLocation().Z - MountGroundZ : 0.f;
			FieldFlags |= Height > 150.f && Height < 700.f ? 4 : 0;
			FieldFlags |= Movement() && Movement()->MaxFlySpeed > 700.f ? 8 : 0;
			MountHeight = Height;
		}));
		Runner.AddTask(TaskDo([this]() { if (APTPlayerController* C = GetController()) { C->ServerMount(); } }));
		Runner.AddTask(TaskWaitUntil([this, Movement]()
		{
			const bool b = MountNotices.Contains(static_cast<uint8>(EPTPartnerNotice::OnFoot)) && Movement() && Movement()->IsMovingOnGround();
			FieldFlags |= b ? 16 : 0;
			return b;
		}, 6.f));
		// The flyer goes to the depot again (the team keeps what it had).
		Runner.AddTask(TaskDo([this]()
		{
			APTPlayerController* C = GetController();
			const APTPlayerState* PS = C ? C->GetPlayerState<APTPlayerState>() : nullptr;
			const int32 Count = PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->GetRecords().Num() : 0;
			if (Count > 1)
			{
				C->ConsoleCommand(FString::Printf(TEXT("PTStoreCreature %d"), Count));
			}
		}));
		const TCHAR* Names[] = { TEXT("no creature that carries: the ride is refused with the notice"),
			TEXT("with a flyer: the trainer flies"), TEXT("it keeps above the floor at the flying height"),
			TEXT("it goes faster than walking"), TEXT("a second press: on foot, on the ground") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (FieldFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : FString::Printf(TEXT("no (height %.0f cm, %d notices)"), MountHeight, MountNotices.Num());
				return bOk;
			});
		}
		break;
	}

	case EStep::AncientReward:
	{
		// The owner's answer of 20/10: bot 1 calls the first Ancient; both bots hurt it (staff damage counts as each one's
		// share) until it falls; both are told they helped and get the helpers' items.
		const UPTAncientSettings* Ancient = GetDefault<UPTAncientSettings>();
		const int32 Species = Ancient->Bosses.Num() > 0 ? Ancient->Bosses[0].SpeciesId : 0;
		const int32 RewardItem = Ancient->HelperItems.Num() > 0 ? Ancient->HelperItems[0].ItemId : 0;
		auto FindBoss = [this]() -> APTCreatureCharacter*
		{
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It; ++It)
			{
				if (It->GetVariant() == EPTCreatureVariant::Ancient)
				{
					return *It;
				}
			}
			return nullptr;
		};
		auto CountOf = [this](int32 Item)
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			return PS && PS->GetInventory() ? PS->GetInventory()->CountOf(Item) : -1;
		};
		FieldFlags = 0;
		if (APTPlayerController* Controller = GetController())
		{
			Controller->OnToast.Remove(AncientToastHandle);
			AncientToastHandle = Controller->OnToast.AddWeakLambda(this, [this](const FPTToast& Toast)
			{
				UE_LOG(LogPTTest, Display, TEXT("Bot %d: toast [%d] %s: %s"), BotIndex, static_cast<int32>(Toast.Kind), *Toast.Title.ToString(), *Toast.Body.ToString());
				FieldFlags |= Toast.Kind == EPTToastKind::Achievement ? 1 : 0;
			});
		}
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		AddRecallIfOutTasks(); // the creatures stay in their balls: only the staff damage counts
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d 1 %d"), Species, static_cast<int32>(EPTCreatureVariant::Ancient))));
		}
		Runner.AddTask(TaskWaitUntil([FindBoss]() { return FindBoss() != nullptr; }, 10.f));
		Runner.AddTask(TaskDo([this, FindBoss]() { if (GetController() && FindBoss()) { GetController()->GetTargetSelection()->RequestSelect(FindBoss()); } }));
		Runner.AddTask(TaskWait(S.TargetCommandGap));
		for (int32 Hit = 0; Hit < 40; ++Hit)
		{
			Runner.AddTask(TaskDo([this, FindBoss, Power = S.AncientHitPower]()
			{
				const APTCreatureCharacter* Boss = FindBoss();
				if (Boss && !UPTCombatLibrary::IsDead(Boss) && GetController())
				{
					GetController()->ConsoleCommand(FString::Printf(TEXT("PTDamageTarget %.0f Normal"), Power), /*bWriteToLog*/ false);
				}
			}));
			Runner.AddTask(TaskWait(0.6f));
		}
		Runner.AddTask(TaskWaitUntil([this, CountOf, RewardItem]() { const bool b = RewardItem > 0 && CountOf(RewardItem) >= 1; FieldFlags |= b ? 2 : 0; return b && (FieldFlags & 1) != 0; }, 10.f));
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		Runner.AddFinalCheck(TEXT("a helper of the fallen Ancient is told so (its title)"), TEXT("yes"), [this](FString& Actual)
		{
			const bool bOk = (FieldFlags & 1) != 0;
			Actual = bOk ? TEXT("yes") : TEXT("no");
			return bOk;
		});
		Runner.AddFinalCheck(TEXT("...and gets the helpers' items"), TEXT("yes"), [this](FString& Actual)
		{
			const bool bOk = (FieldFlags & 2) != 0;
			Actual = bOk ? TEXT("yes") : TEXT("no");
			return bOk;
		});
		break;
	}

	case EStep::GuildChat:
	{
		// Night item 14: two bots of the same guild hear each other's "/g" line; out of the guild, a line is not heard
		// and the writer is told it is in none.
		auto Say = [this](const FString& Line)
		{
			if (APTPlayerController* Controller = GetController())
			{
				Controller->RequestChatLine(EPTChatChannel::World, Line);
			}
		};
		FieldFlags = 0;
		if (APTPlayerController* Controller = GetController())
		{
			Controller->OnChat.Remove(MegaphoneChatHandle);
			Controller->OnSocialNotice.Remove(MegaphoneNoticeHandle);
			MegaphoneChatHandle = Controller->OnChat.AddWeakLambda(this, [this](EPTChatChannel Channel, const FString&, const FString&, const FString& Text)
			{
				FieldFlags |= Channel == EPTChatChannel::Guild && Text.Contains(TEXT("guild hello")) ? 1 : 0;
				FieldFlags |= Channel == EPTChatChannel::Guild && Text.Contains(TEXT("guild secret")) ? 2 : 0;
			});
			MegaphoneNoticeHandle = Controller->OnSocialNotice.AddWeakLambda(this, [this](EPTSocialNotice Notice, const FString&)
			{
				FieldFlags |= Notice == EPTSocialNotice::NotInGuild ? 4 : 0;
			});
		}
		Runner.AddTask(TaskExec(TEXT("PTSetGuild battery-guild BAT")));
		Runner.AddTask(TaskWait(3.f));
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskDo([Say]() { Say(TEXT("/g guild hello")); }));
		}
		Runner.AddTask(TaskWaitUntil([this]() { return (FieldFlags & 1) != 0; }, 6.f));
		// Bot 2 leaves the guild; bot 1 writes again: bot 2 must not hear it, and bot 2's own line is refused.
		if (BotIndex == 2)
		{
			Runner.AddTask(TaskExec(TEXT("PTSetGuild none")));
		}
		Runner.AddTask(TaskWait(3.f));
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskDo([Say]() { Say(TEXT("/g guild secret")); }));
		}
		else
		{
			Runner.AddTask(TaskWait(1.f));
			Runner.AddTask(TaskDo([Say]() { Say(TEXT("/g guild nothing")); }));
		}
		Runner.AddTask(TaskWait(3.f));
		Runner.AddTask(TaskExec(TEXT("PTSetGuild none")));
		Runner.AddFinalCheck(TEXT("the guild's line reaches both members"), TEXT("yes"), [this](FString& Actual)
		{
			const bool bOk = (FieldFlags & 1) != 0;
			Actual = bOk ? TEXT("yes") : TEXT("no");
			return bOk;
		});
		Runner.AddFinalCheck(BotIndex == 1 ? TEXT("its second line reaches it (still a member)") : TEXT("out of the guild: the line is not heard, and its own is refused"),
			TEXT("yes"), [this](FString& Actual)
		{
			const bool bOk = BotIndex == 1 ? (FieldFlags & 2) != 0 : (FieldFlags & 2) == 0 && (FieldFlags & 4) != 0;
			Actual = bOk ? TEXT("yes") : FString::Printf(TEXT("no (flags %d)"), FieldFlags);
			return bOk;
		});
		break;
	}

	case EStep::Citizenship:
	{
		// ADR-035 decision 10: with no money the registrar says so; with it the citizenship is bought (its price paid) and
		// a faint brings the trainer back beside the city's Center (the dev healer), not at the map's start.
		if (BotIndex != 1)
		{
			break;
		}
		auto FindNpc = [this](const TCHAR* Label) -> AActor*
		{
			for (TActorIterator<APTNpcActor> It(GetWorld()); It; ++It)
			{
				if (It->GetActorNameOrLabel() == Label || It->GetName().Contains(Label))
				{
					return *It;
				}
			}
			return nullptr;
		};
		auto Citizen = [FindNpc]() -> AActor*
		{
			for (TActorIterator<APTNpcActor> It(FindNpc(TEXT("Npc_Citizen_Dev")) ? FindNpc(TEXT("Npc_Citizen_Dev"))->GetWorld() : nullptr); It; ++It)
			{
				if (!It->GetCitizenshipCity().IsNone())
				{
					return *It;
				}
			}
			return nullptr;
		};
		auto Balance = [this]() -> int64
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			return PS && PS->GetWallet() ? PS->GetWallet()->GetBalance() : -1;
		};
		auto Ask = [this, Citizen]()
		{
			if (APTPlayerController* C = GetController(); C && Citizen())
			{
				C->ServerDialogueAction(Citizen(), TEXT("Citizenship"));
			}
		};
		auto Heard = [this](EPTPartnerNotice Notice) { return MountNotices.Contains(static_cast<uint8>(Notice)); };
		FieldFlags = 0;
		MountNotices.Reset();
		if (APTPlayerController* Controller = GetController())
		{
			Controller->OnPartnerNotice.Remove(SurfNoticeHandle);
			SurfNoticeHandle = Controller->OnPartnerNotice.AddWeakLambda(this, [this](EPTPartnerNotice Notice) { MountNotices.Add(static_cast<uint8>(Notice)); });
		}
		const int64 Price = GetDefault<UPTCitizenshipSettings>()->Find(TEXT("Dev")) ? GetDefault<UPTCitizenshipSettings>()->Find(TEXT("Dev"))->Price : 0;
		Runner.AddTask(TaskWalkTo([Citizen]() { return Citizen() ? Citizen()->GetActorLocation() + FVector(150.f, -150.f, 0.f) : FVector::ZeroVector; }));
		// 1. Too poor: the wallet set below the price.
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSetMoney %lld"), FMath::Max<int64>(Price - 1, 0))));
		Runner.AddTask(TaskWait(1.5f));
		Runner.AddTask(TaskDo([this, Balance, Price]() { MarketBalance = Balance(); }));
		Runner.AddTask(TaskDo(Ask));
		Runner.AddTask(TaskWaitUntil([this, Heard, Balance]() { const bool b = Heard(EPTPartnerNotice::CitizenNoMoney) && Balance() == MarketBalance; FieldFlags |= b ? 1 : 0; return b; }, 4.f));
		// 2. With the money: bought, the price paid.
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSetMoney %lld"), Price + 1000)));
		Runner.AddTask(TaskWait(1.5f));
		Runner.AddTask(TaskDo([this, Balance]() { MarketBalance = Balance(); }));
		Runner.AddTask(TaskDo(Ask));
		Runner.AddTask(TaskWaitUntil([this, Heard, Balance, Price]() { const bool b = Heard(EPTPartnerNotice::CitizenBought) && Balance() == MarketBalance - Price; FieldFlags |= b ? 2 : 0; return b; }, 4.f));
		// 3. A faint: back beside the city's Center.
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTDamageSelf %g %s"), S.LethalDamagePower, *S.LethalDamageType)));
		Runner.AddTask(TaskWaitUntil([this]() { return UPTCombatLibrary::IsDead(GetOwnBody()); }, 5.f));
		Runner.AddTask(TaskWaitUntil([this]() { return GetOwnBody() && !UPTCombatLibrary::IsDead(GetOwnBody()); }, 20.f));
		Runner.AddTask(TaskWait(1.f));
		Runner.AddTask(TaskDo([this, FindNpc]()
		{
			const AActor* Center = FindNpc(TEXT("Npc_TestHealer"));
			const APTTrainerCharacter* Body = GetOwnBody();
			MountHeight = Center && Body ? static_cast<float>(FVector::Dist2D(Center->GetActorLocation(), Body->GetActorLocation())) : -1.f;
			FieldFlags |= MountHeight >= 0.f && MountHeight < 500.f ? 4 : 0;
		}));
		const TCHAR* Names[] = { TEXT("not enough money: told, nothing paid"), TEXT("bought: the price paid"),
			TEXT("after a faint: back beside the city's Center") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (FieldFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : FString::Printf(TEXT("no (%d notices, %.0f cm from the Center)"), MountNotices.Num(), MountHeight);
				return bOk;
			});
		}
		break;
	}

	case EStep::MailScreen:
	case EStep::RankingScreen:
	case EStep::GuildFinderScreen:
	case EStep::GuildScreen:
	{
		const FName Name = Step == EStep::MailScreen ? TEXT("Mail") : Step == EStep::RankingScreen ? TEXT("Ranking") : Step == EStep::GuildFinderScreen ? TEXT("Finder") : TEXT("Guild");
		const TSharedRef<int32> Flags = MakeShared<int32>(0);
		Runner.AddTask(TaskDo([this, Name]() { GetController()->ShowCommunityScreen(Name); }));
		Runner.AddTask(TaskWait(0.5f));
		Runner.AddTask(TaskDo([this, Name, Flags]()
		{
			TArray<UUserWidget*> Found;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetWorld(), Found, UPTCommunityWidget::StaticClass(), false);
			const UPTCommunityWidget* ScreenWidget = Found.IsEmpty() ? nullptr : Cast<UPTCommunityWidget>(Found[0]);
			if (ScreenWidget && ScreenWidget->IsVisible() && ScreenWidget->GetScreen() == Name && ScreenWidget->IsServiceOffline() && GetController()->HasUiList()) { *Flags |= 1; }
			GetController()->ShowCommunityScreen(NAME_None);
		}));
		Runner.AddTask(TaskWait(0.2f));
		Runner.AddTask(TaskDo([this, Flags]() { if (!GetController()->IsFullPanelOpen() && !GetController()->HasUiList()) { *Flags |= 2; } }));
		Runner.AddFinalCheck(TEXT("screen opens offline with gamepad navigation and closes restoring input"), TEXT("3"), [Flags](FString& Actual) { Actual = FString::FromInt(*Flags); return *Flags == 3; });
		break;
	}
	case EStep::MailExchange:
	{
		// Both bots exercise the existing server RPCs without a backend: honest Offline answers, no inventory/wallet movement.
		const TSharedRef<int32> AnswersSeen = MakeShared<int32>(0);
		const TSharedRef<int64> Before = MakeShared<int64>(0);
		const TSharedRef<FDelegateHandle> Handle = MakeShared<FDelegateHandle>();
		const TSharedRef<TMap<FGuid, int32>> InventoryBefore = MakeShared<TMap<FGuid, int32>>();
		Runner.AddTask(TaskDo([this, AnswersSeen, Before, Handle, InventoryBefore]()
		{
			APTPlayerController* PC = GetController(); const APTPlayerState* PS = PC->GetPlayerState<APTPlayerState>();
			*Before = PS->GetWallet()->GetBalance();
			for (const FPTItemInstance& Item : PS->GetInventory()->GetItems()) { InventoryBefore->Add(Item.InstanceId, Item.Count); }
			*Handle = PC->OnExchange.AddLambda([AnswersSeen](EPTExchangeNotice Notice) { if (Notice == EPTExchangeNotice::Offline) { ++*AnswersSeen; } });
			PC->ServerMailSend(TEXT("Battery Friend"), TEXT("Battery letter"), TEXT("Hello"), 0, {});
		}));
		Runner.AddTask(TaskWaitUntil([AnswersSeen]() { return *AnswersSeen >= 1; }, 5.f));
		Runner.AddTask(TaskDo([this]() { GetController()->ServerMailTake(FGuid::NewGuid()); }));
		Runner.AddTask(TaskWaitUntil([AnswersSeen]() { return *AnswersSeen >= 2; }, 5.f));
		Runner.AddTask(TaskDo([this]() { GetController()->ServerGuildDonate(0); }));
		Runner.AddTask(TaskWaitUntil([AnswersSeen]() { return *AnswersSeen >= 3; }, 5.f));
		Runner.AddFinalCheck(TEXT("mail send/take and donation answer Offline and preserve wallet"), TEXT("yes"), [this, AnswersSeen, Before, Handle, InventoryBefore](FString& Actual)
		{
			APTPlayerController* PC = GetController(); PC->OnExchange.Remove(*Handle);
			TMap<FGuid, int32> InventoryAfter;
			for (const FPTItemInstance& Item : PC->GetPlayerState<APTPlayerState>()->GetInventory()->GetItems()) { InventoryAfter.Add(Item.InstanceId, Item.Count); }
			const bool Ok = *AnswersSeen == 3 && PC->GetPlayerState<APTPlayerState>()->GetWallet()->GetBalance() == *Before && InventoryBefore->OrderIndependentCompareEqual(InventoryAfter);
			Actual = Ok ? TEXT("yes") : TEXT("unexpected answer or wallet change"); return Ok;
		});
		break;
	}

	case EStep::Market:
	{
		// Night item 7 (docs/gdd/mercado.md), from the chat commands: bot 1 lists three potions; its own line can't be
		// bought by itself; bot 2 finds it (cheapest first), buys line 1 and gets the potions; bot 1 is paid the price
		// minus the fee.
		const int32 ItemId = 1;
		const int32 Count = 3;
		const int64 Price = 120;
		const int64 Paid = Price - FPTMarketBook::Fee(Price, GetDefault<UPTMarketSettings>()->FeePercent);
		auto Say = [this](const FString& Line)
		{
			if (APTPlayerController* Controller = GetController())
			{
				Controller->RequestChatLine(EPTChatChannel::World, Line);
			}
		};
		auto Balance = [this]() -> int64
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			return PS && PS->GetWallet() ? PS->GetWallet()->GetBalance() : -1;
		};
		auto CountOf = [this](int32 Item)
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			return PS && PS->GetInventory() ? PS->GetInventory()->CountOf(Item) : -1;
		};
		auto Heard = [this](EPTMarketNotice Notice) { return MountNotices.Contains(static_cast<uint8>(Notice)); };
		FieldFlags = 0;
		MountNotices.Reset();
		MarketLinesSeen = -1;
		if (APTPlayerController* Controller = GetController())
		{
			Controller->OnMarket.Remove(MarketHandle);
			MarketHandle = Controller->OnMarket.AddWeakLambda(this, [this](EPTMarketNotice Notice, const TArray<FPTMarketLine>& Lines)
			{
				MountNotices.Add(static_cast<uint8>(Notice));
				if (Notice == EPTMarketNotice::Results || Notice == EPTMarketNotice::Mine)
				{
					MarketLinesSeen = Lines.Num();
				}
			});
		}
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		Runner.AddTask(TaskWait(1.f));
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d %d"), ItemId, Count)));
			Runner.AddTask(TaskWaitUntil([CountOf, ItemId, Count]() { return CountOf(ItemId) == Count; }, 5.f));
			Runner.AddTask(TaskDo([this, Say, Balance, ItemId, Count, Price]()
			{
				MarketBalance = Balance();
				Say(FString::Printf(TEXT("/sell %d %d %lld"), ItemId, Count, Price));
			}));
			Runner.AddTask(TaskWaitUntil([this, Heard, CountOf, ItemId]() { const bool b = Heard(EPTMarketNotice::Listed) && CountOf(ItemId) == 0; FieldFlags |= b ? 1 : 0; return b; }, 5.f));
			Runner.AddTask(TaskDo([Say]() { Say(TEXT("/mine")); }));
			Runner.AddTask(TaskWaitUntil([this]() { return MarketLinesSeen >= 1; }, 4.f));
			Runner.AddTask(TaskDo([Say]() { Say(TEXT("/market 1")); }));
			Runner.AddTask(TaskWait(1.5f));
			Runner.AddTask(TaskDo([Say]() { Say(TEXT("/buy 1")); }));
			Runner.AddTask(TaskWaitUntil([this, Heard]() { const bool b = Heard(EPTMarketNotice::OwnLine); FieldFlags |= b ? 2 : 0; return b; }, 4.f));
			// Bot 2 buys: the money comes (the fee kept).
			Runner.AddTask(TaskWaitUntil([this, Heard, Balance, Paid]() { const bool b = Heard(EPTMarketNotice::Delivered) && Balance() == MarketBalance + Paid; FieldFlags |= b ? 4 : 0; return b; }, 30.f));
		}
		else
		{
			Runner.AddTask(TaskExec(TEXT("PTGiveMoney 500")));
			Runner.AddTask(TaskWait(9.f)); // bot 1 has listed and tried its own line
			Runner.AddTask(TaskDo([this, Say, Balance]() { MarketBalance = Balance(); Say(TEXT("/market Potion")); }));
			Runner.AddTask(TaskWaitUntil([this, Heard]() { const bool b = Heard(EPTMarketNotice::Results) && MarketLinesSeen >= 1; FieldFlags |= b ? 1 : 0; return b; }, 5.f));
			Runner.AddTask(TaskDo([Say]() { Say(TEXT("/buy 1")); }));
			Runner.AddTask(TaskWaitUntil([this, Heard, CountOf, Balance, ItemId, Count, Price]()
			{
				const bool b = Heard(EPTMarketNotice::Bought) && CountOf(ItemId) == Count && Balance() == MarketBalance - Price;
				FieldFlags |= b ? 2 : 0;
				return b;
			}, 6.f));
			Runner.AddTask(TaskDo([Say]() { Say(TEXT("/buy 1")); }));
			Runner.AddTask(TaskWaitUntil([this, Heard]() { const bool b = Heard(EPTMarketNotice::NotFound); FieldFlags |= b ? 4 : 0; return b; }, 4.f));
		}
		Runner.AddTask(TaskWait(2.f));
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		static const TCHAR* SellerNames[] = { TEXT("/sell: the potions leave the bag into the Market"),
			TEXT("its own line: not for itself (an honest notice)"), TEXT("sold: the price minus the fee comes to the wallet") };
		static const TCHAR* BuyerNames[] = { TEXT("/market: the line is found"),
			TEXT("/buy 1: the potions come and the price is paid"), TEXT("the same line again: gone (it settled once)") };
		for (int32 Bit = 0; Bit < 3; ++Bit)
		{
			Runner.AddFinalCheck(BotIndex == 1 ? SellerNames[Bit] : BuyerNames[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (FieldFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : FString::Printf(TEXT("no (%d answers, %d lines)"), MountNotices.Num(), MarketLinesSeen);
				return bOk;
			});
		}
		break;
	}

	case EStep::Fishing:
	case EStep::Headbutt:
	{
		// Night items 3 and 4. Fishing: no rod is told; with the rod, a press before the bite scares the fish; a press
		// inside the bite brings a wild creature out on the shore. Headbutt: the tree shakes (one of the two answers),
		// then rests; a creature that fell is a wild body beside it.
		if (BotIndex != 1)
		{
			break;
		}
		const bool bFishing = Step == EStep::Fishing;
		auto FindSpot = [this, bFishing]() -> AActor*
		{
			for (TActorIterator<AActor> It(GetWorld()); It; ++It)
			{
				if ((bFishing && It->IsA<APTFishingSpot>()) || (!bFishing && It->IsA<APTHeadbuttTree>()))
				{
					return *It;
				}
			}
			return nullptr;
		};
		auto Use = [this, FindSpot]()
		{
			AActor* Spot = FindSpot();
			UPTInteractableComponent* Point = Spot ? Spot->FindComponentByClass<UPTInteractableComponent>() : nullptr;
			if (APTPlayerController* C = GetController(); C && Point)
			{
				C->RequestInteract(Point);
			}
		};
		auto Heard = [this](EPTPartnerNotice Notice) { return MountNotices.Contains(static_cast<uint8>(Notice)); };
		auto WildNear = [this](const FVector& Where)
		{
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It; ++It)
			{
				if (!It->IsPartner() && FVector::Dist2D(It->GetActorLocation(), Where) < 600.f)
				{
					return true;
				}
			}
			return false;
		};
		FieldFlags = 0;
		MountNotices.Reset();
		if (APTPlayerController* Controller = GetController())
		{
			Controller->OnPartnerNotice.Remove(SurfNoticeHandle);
			SurfNoticeHandle = Controller->OnPartnerNotice.AddWeakLambda(this, [this](EPTPartnerNotice Notice) { MountNotices.Add(static_cast<uint8>(Notice)); });
		}
		// Stand beside it: the spot's land point, or in front of the tree (around the dev chests and the mirror, which block).
		if (!bFishing)
		{
			Runner.AddTask(TaskWalkTo([]() { return FVector(-100.f, -900.f, 0.f); }));
			Runner.AddTask(TaskWalkTo([]() { return FVector(-100.f, 300.f, 0.f); }));
		}
		Runner.AddTask(TaskWalkTo([FindSpot, bFishing]()
		{
			const AActor* Spot = FindSpot();
			if (!Spot)
			{
				return FVector::ZeroVector;
			}
			if (bFishing)
			{
				return Cast<APTFishingSpot>(Spot)->GetLandPoint() + FVector(80.f, 0.f, 0.f);
			}
			return Spot->GetActorLocation() + FVector(160.f, 0.f, 0.f);
		}));
		if (bFishing)
		{
			Runner.AddTask(TaskExec(TEXT("PTClearItems")));
			Runner.AddTask(TaskWait(1.f));
			Runner.AddTask(TaskDo(Use));
			Runner.AddTask(TaskWaitUntil([this, Heard]() { const bool b = Heard(EPTPartnerNotice::NeedRod); FieldFlags |= b ? 1 : 0; return b; }, 4.f));
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 1"), GetDefault<UPTFishingSettings>()->RodItemId)));
			Runner.AddTask(TaskWait(1.f));
			// Cast, then press at once: before any bite (the wait is at least BiteMinMs).
			Runner.AddTask(TaskDo(Use));
			Runner.AddTask(TaskWaitUntil([Heard]() { return Heard(EPTPartnerNotice::FishCast); }, 4.f));
			Runner.AddTask(TaskDo(Use));
			Runner.AddTask(TaskWaitUntil([this, Heard]() { const bool b = Heard(EPTPartnerNotice::FishEscaped) && !Heard(EPTPartnerNotice::FishCaught); FieldFlags |= b ? 2 : 0; return b; }, 4.f));
			Runner.AddTask(TaskWait(1.f));
			Runner.AddTask(TaskDo([this, Use]() { MountNotices.Reset(); Use(); }));
			Runner.AddTask(TaskWaitUntil([this, Heard]() { const bool b = Heard(EPTPartnerNotice::FishBite); FieldFlags |= b ? 4 : 0; return b; }, 10.f));
			Runner.AddTask(TaskDo(Use));
			Runner.AddTask(TaskWaitUntil([this, Heard, FindSpot, WildNear]()
			{
				const APTFishingSpot* Spot = Cast<APTFishingSpot>(FindSpot());
				const bool b = Heard(EPTPartnerNotice::FishCaught) && Spot && WildNear(Spot->GetLandPoint());
				FieldFlags |= b ? 8 : 0;
				return b;
			}, 6.f));
			Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		}
		else
		{
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSetTrainerLevel %d"), S.SurfTrainerLevel)));
			Runner.AddTask(TaskWait(S.MovesCommandGap));
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveCreature %d"), S.SurfSpecies))); // Creature009: Headbutt too
			Runner.AddTask(TaskWait(2.f));
			Runner.AddTask(TaskDo(Use));
			Runner.AddTask(TaskWaitUntil([this, Heard, FindSpot]()
			{
				const APTHeadbuttTree* Tree = Cast<APTHeadbuttTree>(FindSpot());
				const bool b = (Heard(EPTPartnerNotice::HeadbuttNothing) || Heard(EPTPartnerNotice::HeadbuttFell)) && Tree && Tree->GetShakeCount() > 0;
				FieldFlags |= b ? 1 : 0;
				return b;
			}, 5.f));
			Runner.AddTask(TaskWait(1.5f));
			Runner.AddTask(TaskDo([this, FindSpot, Heard, WildNear]()
			{
				const AActor* Tree = FindSpot();
				FieldFlags |= !Heard(EPTPartnerNotice::HeadbuttFell) || (Tree && WildNear(Tree->GetActorLocation())) ? 2 : 0;
				MountShakes = Cast<APTHeadbuttTree>(Tree) ? Cast<APTHeadbuttTree>(Tree)->GetShakeCount() : -1;
			}));
			// Resting: a second try changes nothing.
			Runner.AddTask(TaskDo(Use));
			Runner.AddTask(TaskWait(1.5f));
			Runner.AddTask(TaskDo([this, FindSpot]()
			{
				const APTHeadbuttTree* Tree = Cast<APTHeadbuttTree>(FindSpot());
				FieldFlags |= Tree && Tree->IsResting() && Tree->GetShakeCount() == MountShakes ? 4 : 0;
			}));
			Runner.AddTask(TaskDo([this]()
			{
				APTPlayerController* C = GetController();
				const APTPlayerState* PS = C ? C->GetPlayerState<APTPlayerState>() : nullptr;
				const int32 Count = PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->GetRecords().Num() : 0;
				if (Count > 1)
				{
					C->ConsoleCommand(FString::Printf(TEXT("PTStoreCreature %d"), Count));
				}
			}));
		}
		static const TCHAR* FishNames[] = { TEXT("no rod: told so"), TEXT("a press before the bite: it gets away"),
			TEXT("a bite comes after the wait"), TEXT("a press inside the bite: a wild creature on the shore") };
		static const TCHAR* TreeNames[] = { TEXT("the tree shakes for a creature that can Headbutt"),
			TEXT("a creature that fell is a wild body beside it"), TEXT("then it rests: a second try changes nothing") };
		const int32 Count = bFishing ? UE_ARRAY_COUNT(FishNames) : UE_ARRAY_COUNT(TreeNames);
		for (int32 Bit = 0; Bit < Count; ++Bit)
		{
			Runner.AddFinalCheck(bFishing ? FishNames[Bit] : TreeNames[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (FieldFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : FString::Printf(TEXT("no (%d notices)"), MountNotices.Num());
				return bOk;
			});
		}
		break;
	}

	case EStep::Mirror:
	{
		// Night item 17 (ui.md 6.4): beside the mirror a new body colour is taken; from far away it is not.
		if (BotIndex != 1)
		{
			break;
		}
		auto FindMirror = [this]() -> APTMirrorActor*
		{
			TActorIterator<APTMirrorActor> It(GetWorld());
			return It ? *It : nullptr;
		};
		// The PlayerState's record is the server's; a client sees the look on its body's appearance component.
		auto BodyDye = [this]()
		{
			const FPTAppearance* Look = PTTestBots::GetBodyAppearance(GetOwnBody());
			return Look ? static_cast<int32>(Look->Dye[static_cast<int32>(EPTAppearanceRegion::Body)]) : -1;
		};
		auto AskDye = [this, FindMirror](uint8 Palette)
		{
			APTPlayerController* Controller = GetController();
			const FPTAppearance* Look = PTTestBots::GetBodyAppearance(GetOwnBody());
			if (Controller && Look && FindMirror())
			{
				FPTAppearance Wanted = *Look;
				Wanted.Dye[static_cast<int32>(EPTAppearanceRegion::Body)] = Palette;
				Controller->ServerMirrorLook(FindMirror(), Wanted);
			}
		};
		FieldFlags = 0;
		const FVector Stand = S.MirrorStand;
		Runner.AddTask(TaskWalkTo([Stand]() { return Stand; }));
		Runner.AddTask(TaskDo([this, BodyDye]() { MirrorDyeBefore = BodyDye(); }));
		Runner.AddTask(TaskDo([this, AskDye]() { AskDye(static_cast<uint8>(MirrorDyeBefore == 39 ? 40 : 39)); }));
		Runner.AddTask(TaskWaitUntil([this, BodyDye]()
		{
			const bool bTaken = BodyDye() != MirrorDyeBefore && BodyDye() >= 0;
			FieldFlags |= bTaken ? 1 : 0;
			return bTaken;
		}, 5.f));
		Runner.AddTask(TaskDo([this, FindMirror]() { if (GetController()) { GetController()->OnMirrorOpened.Broadcast(FindMirror()); } }));
		Runner.AddTask(TaskWait(0.6f));
		Runner.AddTask(TaskDo([this]()
		{
			FieldFlags |= FullScreenHidesHud(GetWorld(), GetController(), UPTMirrorWidget::StaticClass()) ? 4 : 0;
			TArray<UUserWidget*> Widgets;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetWorld(), Widgets, UPTMirrorWidget::StaticClass(), false);
			for (UUserWidget* Widget : Widgets) { GetController()->OnPanelShouldClose.Broadcast(Widget); }
			FieldFlags |= HudRestored(GetWorld(), GetController()) ? 8 : 0;
		}));
		Runner.AddFinalCheck(TEXT("the mirror is Full and hides chat and the move bar"), TEXT("yes"), [this](FString& Actual)
		{
			Actual = (FieldFlags & 4) ? TEXT("yes") : TEXT("no");
			return (FieldFlags & 4) != 0;
		});
		Runner.AddFinalCheck(TEXT("closing the mirror restores the HUD and world input"), TEXT("yes"), [this](FString& Actual)
		{
			Actual = (FieldFlags & 8) ? TEXT("yes") : TEXT("no");
			return (FieldFlags & 8) != 0;
		});
		Runner.AddTask(TaskDo([this, BodyDye]() { MirrorDyeBefore = BodyDye(); }));
		Runner.AddTask(TaskWalkTo([Stand]() { return Stand + FVector(0.f, -900.f, 0.f); }));
		Runner.AddTask(TaskDo([this, AskDye]() { AskDye(7); }));
		Runner.AddTask(TaskWait(1.5f));
		Runner.AddTask(TaskDo([this, BodyDye]() { FieldFlags |= BodyDye() == MirrorDyeBefore ? 2 : 0; }));
		const TCHAR* Names[] = { TEXT("beside the mirror a new body colour is taken"), TEXT("from far away the mirror changes nothing") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (FieldFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : TEXT("no");
				return bOk;
			});
		}
		break;
	}

	default:
		break;
	}
}

void UPTM1ClientController::BuildShotsStep()
{
	const UPTTestSettings& S = Settings();
	auto ActionOf = [this](TObjectPtr<UInputAction> UPTInputConfig::* Member)
	{
		return [this, Member]() -> const UInputAction*
		{
			const APTPlayerController* Controller = GetController();
			const UPTInputConfig* Config = Controller ? Controller->GetInputConfig() : nullptr;
			return Config ? (Config->*Member).Get() : nullptr;
		};
	};
	// Opt-in (Run-Acceptance.ps1 -PerfOnly -Shots): bot 1, the client that renders, takes screenshots through the game
	// camera of what only eyes can judge: the mark of an area move, the shiny recolor, the index panel, the ball's
	// sequence. They show placeholder creatures, so they go to Saved/Screenshots/TamerOnline_Local only (never committed).
	if (BotIndex != 1)
	{
		return;
	}
	const FString ShotDir = FPaths::Combine(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()), TEXT("Screenshots"), TEXT("TamerOnline_Local"));
	auto Shot = [this, ShotDir](const TCHAR* Name)
	{
		return TaskDo([this, File = FPaths::Combine(ShotDir, Name)]()
		{
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
			IFileManager::Get().Delete(*File);
			FScreenshotRequest::RequestScreenshot(File, /*bShowUI*/ true, /*bAddFilenameSuffix*/ false);
			ShotFiles.Add(File);
		});
	};
	Runner.AddTask(TaskDo([this]() { GetController()->OnSeasonPass.Broadcast(); }));
	Runner.AddTask(TaskWait(2.f));
	Runner.AddTask(Shot(TEXT("passe_temporada.png")));
	Runner.AddTask(TaskWait(0.5f));
	Runner.AddTask(TaskDo([this]() { GetController()->OnSeasonPass.Broadcast(); }));
	auto CommunityShots = [this, &Shot]()
	{
	const FName CommunityScreens[] = { TEXT("Mail"), TEXT("Ranking"), TEXT("Finder"), TEXT("Guild") };
	const TCHAR* CommunityShots[] = { TEXT("correio.png"), TEXT("ranking.png"), TEXT("guilda_busca.png"), TEXT("guilda.png") };
	for (int32 I = 0; I < UE_ARRAY_COUNT(CommunityScreens); ++I)
	{
		Runner.AddTask(TaskDo([this, Name = CommunityScreens[I]]() { GetController()->ShowCommunityScreen(Name); }));
		Runner.AddTask(TaskWait(1.5f));
		Runner.AddTask(Shot(CommunityShots[I]));
		Runner.AddTask(TaskDo([this]() { GetController()->ShowCommunityScreen(NAME_None); }));
	}
	};
	if (FParse::Param(FCommandLine::Get(), TEXT("PTCommunityShotsOnly")))
	{
		CommunityShots();
		Runner.AddFinalCheck(TEXT("four community screenshots were written"), TEXT("4"), [this](FString& Actual)
		{
			int32 Written = 0; for (const FString& File : ShotFiles) { Written += IFileManager::Get().FileSize(*File) > 0 ? 1 : 0; }
			Actual = FString::FromInt(Written); return Written == 4 && ShotFiles.Num() == 4;
		});
		return;
	}
	// The account screens (M5): the login screen as a player first sees it (no creature on it, but local all the same).
	Runner.AddTask(TaskExec(TEXT("PTLogin")));
	Runner.AddTask(TaskWait(1.5f));
	Runner.AddTask(Shot(TEXT("m5_1_login.png")));
	Runner.AddTask(TaskWait(1.f));
	Runner.AddTask(TaskExec(TEXT("PTLogin")));
	Runner.AddTask(TaskWait(0.5f));
	auto OwnPartner = [this]() -> APTCreatureCharacter*
	{
		const APTPlayerController* Controller = GetController();
		for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Controller && It; ++It)
		{
			if (It->IsPartner() && It->GetOwner() == Controller)
			{
				return *It;
			}
		}
		return nullptr;
	};
	auto SkillOf = [this](int32 Slot) -> TFunction<const UInputAction*()>
	{
		return [this, Slot]() -> const UInputAction*
		{
			const APTPlayerController* Controller = GetController();
			const UPTInputConfig* Config = Controller ? Controller->GetInputConfig() : nullptr;
			return Config && Config->Skills.IsValidIndex(Slot - 1) ? Config->Skills[Slot - 1].Get() : nullptr;
		};
	};
	auto NoBodyNear = [this]()
	{
		const APawn* Pawn = GetController() ? GetController()->GetPawn() : nullptr;
		for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Pawn && It; ++It)
		{
			if (It->IsBody() && FVector::Dist(It->GetActorLocation(), Pawn->GetActorLocation()) < 2000.f)
			{
				return false;
			}
		}
		return Pawn != nullptr;
	};
	ShotFiles.Reset();
	ShotTargets[0].Reset();
	ShotTargets[1].Reset();
	ShotShiny.Reset();
	Runner.AddTask(TaskExec(TEXT("scalability 3")));
	Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
	AddRecallIfOutTasks();
	Runner.AddTask(TaskExec(TEXT("PTClearItems")));
	// 0. The mood of each place (ADR-025: no day and night; a place looks like itself). The whole map is Forest; the
	// three test strips are Ghost (rock), Volcano (fire) and Snow (ice). One shot in each, after the blend.
	Runner.AddTask(TaskWait(3.f));
	Runner.AddTask(Shot(TEXT("clima_1_floresta.png")));
	Runner.AddTask(TaskWait(0.3f));
	{
		const TCHAR* MoodShots[] = { TEXT("clima_2_fantasma.png"), TEXT("clima_3_vulcao.png"), TEXT("clima_4_neve.png") };
		const float MoodY[] = { -1333.f, 0.f, 1333.f };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(MoodShots); ++Index)
		{
			Runner.AddTask(TaskWalkTo([this, Y = MoodY[Index]]() { return FVector(2450.f, Y, Home.Z); }));
			Runner.AddTask(TaskWait(3.5f));
			Runner.AddTask(Shot(MoodShots[Index]));
			Runner.AddTask(TaskWait(0.3f));
		}
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		Runner.AddTask(TaskWait(2.5f));
	}
	// Canvas 2.3: approach a named NPC through normal movement/focus, without opening its dialogue.
	auto PromptNpc = [this]() -> UPTInteractableComponent*
	{
		for (TActorIterator<APTNpcActor> It(GetWorld()); It; ++It)
		{
			if (!It->GetDialogueId().IsNone())
			{
				return It->FindComponentByClass<UPTInteractableComponent>();
			}
		}
		return nullptr;
	};
	AddApproachPair(PromptNpc, PromptNpc);
	Runner.AddTask(TaskFocus(PromptNpc));
	Runner.AddTask(TaskWait(1.f));
	Runner.AddTask(Shot(TEXT("interact_1_npc_prompt.png")));
	Runner.AddTask(TaskWait(0.3f));
	Runner.AddTask(TaskWalkTo([this]() { return Home; }));
	Runner.AddTask(TaskWait(1.f));
	// 1. An area move: its mark on the ground, then the hit (the white flash).
	Runner.AddTask(TaskExec(FString::Printf(TEXT("PTEquipMove %d %d"), S.ShapeAreaMove, S.ShapeAreaSlot)));
	Runner.AddTask(TaskWait(1.f));
	Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::TogglePartner)));
	Runner.AddTask(TaskWaitUntil([OwnPartner]() { return OwnPartner() != nullptr; }, 6.f));
	Runner.AddTask(TaskDo([this]()
	{
		const APawn* Pawn = GetController() ? GetController()->GetPawn() : nullptr;
		ShapeSpawnSpot = Pawn ? Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * GetDefault<UPTCreatureSettings>()->DebugSpawnDistance : FVector::ZeroVector;
	}));
	Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d 2"), S.TargetSpawnSpecies)));
	Runner.AddTask(TaskWaitUntil([this, Species = S.TargetSpawnSpecies]()
	{
		int32 Found = 0;
		for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It && Found < 2; ++It)
		{
			if (!It->IsPartner() && It->GetSpeciesId() == Species && !UPTCombatLibrary::IsDead(*It) && FVector::Dist2D(It->GetActorLocation(), ShapeSpawnSpot) < 250.f)
			{
				ShotTargets[Found++] = *It;
			}
		}
		return Found == 2;
	}, 6.f));
	Runner.AddTask(TaskWait(1.5f)); // the visuals load
	Runner.AddTask(TaskDo([this]()
	{
		if (ShotTargets[0].IsValid() && GetController())
		{
			GetController()->GetTargetSelection()->RequestSelect(ShotTargets[0].Get());
		}
	}));
	Runner.AddTask(TaskWait(S.TargetCommandGap));
	// Once to warm the mark's shaders (the first use compiles them), then again for the camera.
	Runner.AddTask(TaskDo([this, Press = SkillOf(S.ShapeAreaSlot)]() { InjectAction(Press(), FVector(1.f, 0.f, 0.f)); }));
	Runner.AddTask(TaskWait(0.2f));
	Runner.AddTask(Shot(TEXT("interact_2_target_plate.png")));
	Runner.AddTask(TaskWait(7.f));
	auto MarksSeen = [this]()
	{
		const APTPlayerController* Controller = GetController();
		for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Controller && It; ++It)
		{
			if (It->IsPartner() && It->GetOwner() == Controller)
			{
				return It->GetTelegraphFxCount();
			}
		}
		return 0;
	};
	Runner.AddTask(TaskDo([this, MarksSeen]() { ShotMarksBefore = MarksSeen(); }));
	Runner.AddTask(TaskDo([this, Press = SkillOf(S.ShapeAreaSlot)]() { InjectAction(Press(), FVector(1.f, 0.f, 0.f)); }));
	// The shot is taken when this client has spawned the mark (a fixed wait missed it: the mark was gone by then).
	Runner.AddTask(TaskWaitUntil([this, MarksSeen]() { return MarksSeen() > ShotMarksBefore; }, 3.f));
	Runner.AddTask(TaskWait(0.2f));
	Runner.AddTask(Shot(TEXT("golpe_area_1_marca.png")));
	Runner.AddTask(TaskWait(0.6f));
	Runner.AddTask(Shot(TEXT("golpe_area_2_acerto.png")));
	Runner.AddTask(TaskWait(0.5f));
	// The trainer's experience on screen: a gain ("+N XP" by the bar), then a level (the card of screen 2.6).
	// The quick items of screen 2.1: a ball, a potion and a berry in the bag.
	for (const TCHAR* Give : { TEXT("PTGiveItem 10 12"), TEXT("PTGiveItem 1 5"), TEXT("PTGiveItem 4 8") })
	{
		Runner.AddTask(TaskDo([this, Give]() { GetController()->ConsoleCommand(Give, /*bWriteToLog*/ false); }));
		Runner.AddTask(TaskWait(0.4f));
	}
	Runner.AddTask(TaskDo([this]() { GetController()->ConsoleCommand(TEXT("PTGiveXp 45"), /*bWriteToLog*/ false); }));
	Runner.AddTask(TaskWait(1.2f));
	Runner.AddTask(Shot(TEXT("hud_1_ganhou_xp.png")));
	// Remapping proof uses the real options panel and saves, reloads, then restores this machine's bindings.
	const TSharedRef<TMap<FName, FKey>> OriginalKeys = MakeShared<TMap<FName, FKey>>();
	const TSharedRef<int32> RemapChecks = MakeShared<int32>(0);
	Runner.AddTask(TaskDo([this, OriginalKeys, RemapChecks]()
	{
		APTPlayerController* Controller = GetController();
		UPTOptionsSubsystem* Options = UPTOptionsSubsystem::Get(Controller);
		if (!Controller || !Options || !Controller->GetKeyboardContext())
		{
			return;
		}
		*OriginalKeys = Options->KeyboardKeys;
		const UPTInputConfig* Config = Controller->GetInputConfig();
		const auto& Mappings = Controller->GetKeyboardContext()->GetMappings();
		int32 SkillIndex = INDEX_NONE;
		for (int32 Index = 0; Index < Mappings.Num(); ++Index)
		{
			if (Config && !Config->Skills.IsEmpty() && Mappings[Index].Action == Config->Skills[0])
			{
				SkillIndex = Index;
				break;
			}
		}
		if (SkillIndex == INDEX_NONE)
		{
			return;
		}
		TArray<UUserWidget*> Widgets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetWorld(), Widgets, UPTOptionsWidget::StaticClass(), false);
		for (UUserWidget* Widget : Widgets)
		{
			UPTOptionsWidget* Panel = CastChecked<UPTOptionsWidget>(Widget);
			Panel->ShowControls();
			for (int32 Index = 0; Index < SkillIndex; ++Index)
			{
				Panel->HandleControlKey(EKeys::Gamepad_DPad_Down);
			}
			Panel->HandleControlKey(EKeys::Gamepad_FaceButton_Bottom);
			Panel->HandleControlKey(EKeys::Gamepad_FaceButton_Left);
			Panel->HandleControlKey(EKeys::LeftMouseButton);
			if (Panel->IsWaitingForKey())
			{
				*RemapChecks |= 1;
			}
			Panel->HandleControlKey(EKeys::Escape);
			if (!Panel->IsWaitingForKey() && Panel->IsVisible())
			{
				*RemapChecks |= 2;
			}
			Panel->HandleControlKey(EKeys::Gamepad_FaceButton_Bottom);
			Panel->HandleControlKey(EKeys::F9);
			if (!Panel->IsWaitingForKey() && Config && Controller->GetKeyboardKey(Config->Skills[0]) == EKeys::F9)
			{
				*RemapChecks |= 4;
			}
			Options->ReloadConfig();
			Controller->RefreshKeyboardMappings();
			if (Config && Controller->GetKeyboardKey(Config->Skills[0]) == EKeys::F9)
			{
				*RemapChecks |= 8;
			}
		}
	}));
	Runner.AddCheck(TEXT("controls: pad navigation, keyboard-only wait, cancel, remap and local reload"), TEXT("15"), [RemapChecks](FString& Actual)
	{
		Actual = FString::FromInt(*RemapChecks);
		return *RemapChecks == 15;
	});
	Runner.AddTask(TaskWait(1.f));
	Runner.AddTask(Shot(TEXT("options_controls_remap.png")));
	Runner.AddTask(TaskWait(0.4f));
	Runner.AddTask(TaskDo([this]()
	{
		TArray<UUserWidget*> Widgets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetWorld(), Widgets, UPTOptionsWidget::StaticClass(), false);
		for (UUserWidget* Widget : Widgets)
		{
			CastChecked<UPTOptionsWidget>(Widget)->ShowControls(false);
		}
	}));
	Runner.AddTask(TaskWait(0.6f));
	Runner.AddTask(Shot(TEXT("movebar_remap_f9.png")));
	Runner.AddTask(TaskWait(0.4f));
	Runner.AddTask(TaskDo([this, OriginalKeys]()
	{
		if (UPTOptionsSubsystem* Options = UPTOptionsSubsystem::Get(GetController()))
		{
			Options->KeyboardKeys = *OriginalKeys;
			Options->SaveKeyboardKeys();
			GetController()->RefreshKeyboardMappings();
		}
	}));
	Runner.AddTask(TaskDo([this]() { GetController()->ConsoleCommand(TEXT("PTGiveXp 300"), /*bWriteToLog*/ false); }));
	Runner.AddTask(TaskWait(1.2f));
	Runner.AddTask(Shot(TEXT("hud_2_subiu_de_nivel.png")));
	// The notices of screen 2.7: the ribbon (a staff announcement through the server) and the side notices.
	Runner.AddTask(TaskWait(6.f));
	Runner.AddTask(TaskDo([this]()
	{
		GetController()->ConsoleCommand(TEXT("PTAnnounce 1 \"Hordas na floresta às 20:00. Junte o seu grupo!\""), /*bWriteToLog*/ false);
		GetController()->PushToast(EPTToastKind::Mail, FText::FromString(TEXT("Novo correio")), FText::FromString(TEXT("3 itens não couberam na mochila e foram para o correio.")));
		GetController()->PushToast(EPTToastKind::Quest, FText::FromString(TEXT("Missão atualizada")), FText::FromString(TEXT("Selvagens agitados · 4 de 5")));
		GetController()->PushToast(EPTToastKind::Dex, FText::FromString(TEXT("Bestiary: Creature043 registrado")), FText::GetEmpty());
	}));
	Runner.AddTask(TaskWait(1.2f));
	Runner.AddTask(Shot(TEXT("hud_3_avisos.png")));
	// The quest tracker: the first quest is done in front of the camera, the second takes its place.
	Runner.AddTask(TaskWait(6.f));
	Runner.AddTask(TaskDo([this]() { GetController()->ConsoleCommand(TEXT("PTQuestEvent Talk Professor 1"), /*bWriteToLog*/ false); }));
	Runner.AddTask(TaskWait(1.f));
	Runner.AddTask(TaskDo([this]() { GetController()->ConsoleCommand(TEXT("PTQuestEvent Event Starter 1"), /*bWriteToLog*/ false); }));
	Runner.AddTask(TaskWait(1.f));
	Runner.AddTask(TaskDo([this]() { GetController()->ConsoleCommand(TEXT("PTQuestEvent Defeat 4 2"), /*bWriteToLog*/ false); }));
	Runner.AddTask(TaskWait(1.2f));
	Runner.AddTask(Shot(TEXT("hud_4_missoes.png")));
	// The conversation box in the look of screen 7.3 (the texts are only for the picture).
	Runner.AddTask(TaskWait(6.5f));
	Runner.AddTask(TaskDo([this]()
	{
		FPTDialogue Box;
		Box.Speaker = FText::FromString(TEXT("Professor"));
		Box.Body = FText::FromString(TEXT("Um treinador e uma criatura crescem juntos. Volte quando quiser um conselho. O que você quer saber?"));
		Box.Options = { FText::FromString(TEXT("Vim buscar a minha primeira criatura")), FText::FromString(TEXT("Como eu cuido de uma criatura?")),
			FText::FromString(TEXT("O que tem na rota?")), FText::FromString(TEXT("Até logo")) };
		GetController()->OpenDialogue(Box, [](int32) {});
	}));
	Runner.AddTask(TaskWait(0.8f));
	Runner.AddTask(Shot(TEXT("dialogo_1_caixa.png")));
	// The other body of the catalog (with the local character pack: the female model), then back.
	Runner.AddTask(TaskDo([this]() { GetController()->CloseDialogue(); }));
	Runner.AddTask(TaskDo([this]() { GetController()->ConsoleCommand(TEXT("PTSetBody 2"), /*bWriteToLog*/ false); }));
	Runner.AddTask(TaskWait(2.5f));
	Runner.AddTask(Shot(TEXT("treinador_1_corpo_2.png")));
	Runner.AddTask(TaskDo([this]() { GetController()->ConsoleCommand(TEXT("PTSetBody 1"), /*bWriteToLog*/ false); }));
	Runner.AddTask(TaskWait(1.5f));
	Runner.AddTask(TaskDo([this]() { GetController()->CloseDialogue(); }));
	Runner.AddTask(TaskWait(0.3f));
	Runner.AddTask(TaskWait(0.3f));
	AddFinishOffTasks([this]() { return ShotTargets[0].Get(); });
	AddFinishOffTasks([this]() { return ShotTargets[1].Get(); });
	AddRecallIfOutTasks();
	Runner.AddTask(TaskWaitUntil(NoBodyNear, S.BatteryBodyLifetime + 6.f));
	// 2. A shiny beside a plain one of the same species.
	Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d"), S.TargetSpawnSpecies)));
	Runner.AddTask(TaskWait(1.f));
	Runner.AddTask(TaskExec(TEXT("PTForceShiny 1")));
	Runner.AddTask(TaskWait(S.TargetCommandGap));
	Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d"), S.TargetSpawnSpecies)));
	Runner.AddTask(TaskWaitUntil([this]()
	{
		for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It; ++It)
		{
			if (!It->IsPartner() && It->IsShiny() && !UPTCombatLibrary::IsDead(*It))
			{
				ShotShiny = *It;
			}
		}
		return ShotShiny.IsValid();
	}, 6.f));
	Runner.AddTask(TaskExec(TEXT("PTForceShiny 0")));
	Runner.AddTask(TaskWait(2.f));
	Runner.AddTask(Shot(TEXT("shiny_1_dourado_ao_lado_do_normal.png")));
	Runner.AddTask(TaskWait(0.5f));
	// 3. The index panel.
	Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Dex)));
	Runner.AddTask(TaskWait(1.5f));
	Runner.AddTask(Shot(TEXT("bestiary_painel.png")));
	Runner.AddTask(TaskWait(0.5f));
	Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Dex)));
	// 4. The ball: a throw that breaks, then one that catches.
	Runner.AddTask(TaskDo([this]()
	{
		if (ShotShiny.IsValid() && GetController())
		{
			GetController()->GetTargetSelection()->RequestSelect(ShotShiny.Get());
		}
	}));
	Runner.AddTask(TaskWait(S.TargetCommandGap));
	for (int32 Hit = 0; Hit < S.TargetDamageMaxHits; ++Hit)
	{
		Runner.AddTask(TaskDo([this, Power = S.TargetDamagePower]()
		{
			if (ShotShiny.IsValid() && !UPTCombatLibrary::IsDead(ShotShiny.Get()) && GetController())
			{
				GetController()->ConsoleCommand(FString::Printf(TEXT("PTDamageTarget %.0f Normal"), Power), /*bWriteToLog*/ false);
			}
		}));
		Runner.AddTask(TaskWaitUntil([this]() { return ShotShiny.IsValid() && ShotShiny->IsBody(); }, S.TargetCommandGap));
	}
	Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 3"), S.CaptureBallItem)));
	Runner.AddTask(TaskExec(TEXT("PTForceCapture 2")));
	// Two steps from the body, so the ball's whole trip is in the picture.
	Runner.AddTask(TaskWalkTo([this]()
	{
		const APawn* Pawn = GetController() ? GetController()->GetPawn() : nullptr;
		if (!Pawn || !ShotShiny.IsValid())
		{
			return Home;
		}
		const FVector Body = ShotShiny->GetActorLocation();
		return Body + (Pawn->GetActorLocation() - Body).GetSafeNormal2D() * 350.f;
	}));
	Runner.AddTask(TaskWait(1.f));
	Runner.AddTask(Shot(TEXT("corpo_desmaiado.png")));
	Runner.AddTask(TaskWait(0.3f));
	Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::ThrowBall)));
	Runner.AddTask(TaskWait(0.22f));
	Runner.AddTask(Shot(TEXT("bola_1_voo.png")));
	Runner.AddTask(TaskWait(0.3f));
	Runner.AddTask(Shot(TEXT("bola_2_absorve.png")));
	Runner.AddTask(TaskWait(0.4f));
	Runner.AddTask(Shot(TEXT("bola_3_balanca.png")));
	Runner.AddTask(TaskWait(2.2f));
	Runner.AddTask(Shot(TEXT("bola_4_quebrou.png")));
	Runner.AddTask(TaskExec(TEXT("PTForceCapture 1")));
	Runner.AddTask(TaskWait(1.5f));
	Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::ThrowBall)));
	Runner.AddTask(TaskWait(1.3f));
	Runner.AddTask(Shot(TEXT("bola_5_balanca_de_novo.png")));
	Runner.AddTask(TaskWait(2.2f));
	Runner.AddTask(Shot(TEXT("bola_6_capturou.png")));
	Runner.AddTask(TaskExec(TEXT("PTForceCapture 0")));
	Runner.AddTask(TaskWait(1.5f));
	// N18: capture both full screens with the real HUD loaded, after the gameplay pictures.
	const TSharedRef<int32> FullScreenChecks = MakeShared<int32>(0);
	Runner.AddTask(TaskWalkTo([Stand = S.MirrorStand]() { return Stand; }));
	Runner.AddTask(TaskDo([this]()
	{
		TActorIterator<APTMirrorActor> Mirror(GetWorld());
		if (Mirror && GetController()) { GetController()->OnMirrorOpened.Broadcast(*Mirror); }
	}));
	Runner.AddTask(TaskWait(3.f));
	Runner.AddTask(TaskDo([this, FullScreenChecks]() { *FullScreenChecks |= FullScreenHidesHud(GetWorld(), GetController(), UPTMirrorWidget::StaticClass()) ? 1 : 0; }));
	Runner.AddTask(Shot(TEXT("n18_mirror.png")));
	Runner.AddTask(TaskWait(1.f));
	// Opening the trade directly must close the mirror and restore the incoming panel's opacity.
	// Like -PTTradePreview: a local display fixture only; the two-bot TradeCreatures step tests the live exchange.
	Runner.AddTask(TaskDo([this]()
	{
		FPTTradeView View;
		View.bOpen = true;
		View.Partner = TEXT("Rafa");
		FPTTradeLine Line;
		Line.ItemId = 1;
		Line.Count = 3;
		View.Theirs.Add(Line);
		View.TheirMoney = 250;
		GetController()->ClientTradeView_Implementation(View);
	}));
	Runner.AddTask(TaskWait(2.f));
	Runner.AddTask(TaskDo([this, FullScreenChecks]()
	{
		TArray<UUserWidget*> Mirrors;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetWorld(), Mirrors, UPTMirrorWidget::StaticClass(), false);
		const bool bMirrorClosed = !Mirrors.IsEmpty() && !Mirrors.ContainsByPredicate([](const UUserWidget* Widget) { return Widget->IsVisible(); });
		*FullScreenChecks |= bMirrorClosed && FullScreenHidesHud(GetWorld(), GetController(), UPTTradeWidget::StaticClass()) ? 2 : 0;
	}));
	Runner.AddTask(Shot(TEXT("n18_trade.png")));
	Runner.AddTask(TaskWait(1.f));
	Runner.AddTask(TaskDo([this, FullScreenChecks]()
	{
		GetController()->ClientTradeView_Implementation(FPTTradeView());
		*FullScreenChecks |= HudRestored(GetWorld(), GetController()) ? 4 : 0;
	}));
	// Week list item 6: the Market's screen (two CaptureOrbs listed first, so Buy has a line), Buy then Sell.
	const TSharedRef<int32> MarketCells = MakeShared<int32>(-1);
	Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 4"), S.CaptureBallItem)));
	Runner.AddTask(TaskDo([this, Ball = S.CaptureBallItem]() { GetController()->ServerMarketSell(Ball, 2, 300); }));
	Runner.AddTask(TaskWait(1.f));
	Runner.AddTask(TaskDo([this]() { GetController()->ShowMarketScreen(true); }));
	Runner.AddTask(TaskWait(2.5f));
	Runner.AddTask(Shot(TEXT("mercado_1_comprar.png")));
	Runner.AddTask(TaskDo([this, MarketCells]()
	{
		TArray<UUserWidget*> Markets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetWorld(), Markets, UPTMarketWidget::StaticClass(), false);
		*MarketCells = Markets.IsEmpty() || !Markets[0]->IsVisible() ? -1 : 0;
	}));
	Runner.AddTask(TaskDo([this, MarketCells]()
	{
		// Through the tab's own button path (index TabIndex + 1 = Sell), as a click would.
		TArray<UUserWidget*> Markets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetWorld(), Markets, UPTMarketWidget::StaticClass(), false);
		if (UPTMarketWidget* Market = Markets.IsEmpty() ? nullptr : Cast<UPTMarketWidget>(Markets[0]))
		{
			Market->DebugShowTab(UPTMarketWidget::ETab::Sell);
			*MarketCells = *MarketCells == 0 && Market->GetTab() == UPTMarketWidget::ETab::Sell ? 1 : *MarketCells;
		}
	}));
	Runner.AddTask(TaskWait(1.5f));
	Runner.AddTask(Shot(TEXT("mercado_2_vender.png")));
	Runner.AddTask(TaskDo([this]() { GetController()->ShowMarketScreen(false); }));
	Runner.AddFinalCheck(TEXT("the Market's screen opens and changes tab"), TEXT("1"), [MarketCells](FString& Actual)
	{
		Actual = FString::FromInt(*MarketCells);
		return *MarketCells == 1;
	});
	Runner.AddFinalCheck(TEXT("full screens hide the HUD, replace one another visibly and restore input"), TEXT("yes"), [FullScreenChecks](FString& Actual)
	{
		Actual = FString::Printf(TEXT("flags %d/7"), *FullScreenChecks);
		return *FullScreenChecks == 7;
	});
	CommunityShots();
	Runner.AddFinalCheck(TEXT("the local screenshots were written"), TEXT("every file"), [this](FString& Actual)
	{
		int32 Written = 0;
		for (const FString& File : ShotFiles)
		{
			Written += IFileManager::Get().FileSize(*File) > 0 ? 1 : 0;
		}
		Actual = FString::Printf(TEXT("%d files"), Written);
		return Written == ShotFiles.Num() && Written > 0; // every shot asked for, however many the step has
	});
}

void UPTM1ClientController::BuildStep(EStep Step)
{
	const UPTTestSettings& S = Settings();
	const UWorld* World = GetWorld();

	// Snapshots for "changed since the step started" checks.
	CorrectionsAtStart = GetOwnCorrections();
	AnswersAtStart = Answers.Num();
	FMemory::Memzero(StepFlags);
	for (int32 Bot = 1; Bot <= PTM1::ActiveBots(); ++Bot)
	{
		const APTTrainerCharacter* Body = PTTestBots::FindBody(World, Bot);
		EmoteSequenceAtStart[Bot] = EmoteSequence(Body);
		const FPTAppearance* Appearance = PTTestBots::GetBodyAppearance(Body);
		AppearanceAtStart[Bot] = Appearance ? *Appearance : FPTAppearance();
		PositionAtStart[Bot] = Body ? Body->GetActorLocation() : FVector::ZeroVector;
	}

	// WalkClean and Buff measure mismatches, so they run without the emulated loss (the lag stays); every other step
	// runs with the run's loss.
	SetPacketLoss(Step == EStep::WalkClean || Step == EStep::Buff);

	// The interaction steps log what the focus sees once per second (position, facing, each candidate's score), so a
	// failed focus check can be read from the bot log.
	if (IConsoleVariable* FocusDebug = IConsoleManager::Get().FindConsoleVariable(TEXT("pt.Focus.Debug")))
	{
		FocusDebug->Set(Step >= EStep::Sign && Step <= EStep::InteractFarthest, ECVF_SetByCode);
	}

	auto ActionOf = [this](TObjectPtr<UInputAction> UPTInputConfig::* Member)
	{
		return [this, Member]() -> const UInputAction*
		{
			const APTPlayerController* Controller = GetController();
			const UPTInputConfig* Config = Controller ? Controller->GetInputConfig() : nullptr;
			return Config ? (Config->*Member).Get() : nullptr;
		};
	};
	auto OwnBody = [this]() { return GetOwnBody(); };
	auto Body = [World](int32 Bot) { return PTTestBots::FindBody(World, Bot); };
	auto State = [World](int32 Bot) { return PTTestBots::FindState(World, Bot); };
	auto Interactable = [World](const FString& Label) { return [World, Label]() { return PTTestBots::FindInteractable(World, Label); }; };
	auto FocusIs = [this](const FString& Label)
	{
		const APTPlayerController* Controller = GetController();
		const UPTFocusComponent* Focus = Controller ? Controller->GetFocus() : nullptr;
		return Focus && Focus->GetFocus(EPTFocusChannel::Interact) == PTTestBots::FindInteractable(GetWorld(), Label);
	};
	const int32 BodyOf[PTM1::NumBots + 1] = { 0, S.BotBodies.IsValidIndex(0) ? S.BotBodies[0] : 1, S.BotBodies.IsValidIndex(1) ? S.BotBodies[1] : 2, S.BotBodies.IsValidIndex(2) ? S.BotBodies[2] : 1 };
	const int32 Region = RegionIndex(S.DyeRegion);

	switch (Step)
	{
	case EStep::PickBody:
	{
		Runner.AddTask(TaskWaitUntil([this, State, OwnBody]()
		{
			for (int32 Bot = 1; Bot <= PTM1::ActiveBots(); ++Bot)
			{
				if (!State(Bot)) { return false; }
			}
			return OwnBody() != nullptr;
		}, S.GetStepTimeout(PTM1::StepKey(Step)) * 0.5f));
		Runner.AddTask(TaskDo([this, OwnBody, Pick = BodyOf[BotIndex]]()
		{
			if (const APTTrainerCharacter* Own = OwnBody())
			{
				Home = Own->GetActorLocation();
			}
			if (APTPlayerController* Controller = GetController())
			{
				// The pick screen's call (PTBodySelectWidget → RequestSelectBody → Net.Action.SelectBody).
				Controller->RequestSelectBody(static_cast<uint8>(Pick));
			}
		}));
		Runner.AddCheck(TEXT("own pick applied"), FString::Printf(TEXT("BodyId=%d"), BodyOf[BotIndex]), [OwnBody, Pick = BodyOf[BotIndex]](FString& Actual)
		{
			const FPTAppearance* Appearance = PTTestBots::GetBodyAppearance(OwnBody());
			Actual = DescribeBody(OwnBody());
			return Appearance && Appearance->BodyId == Pick;
		});
		for (int32 Other : OtherBots())
		{
			Runner.AddCheck(FString::Printf(TEXT("sees bot %d's body"), Other), FString::Printf(TEXT("BodyId=%d"), BodyOf[Other]), [Body, Other, Pick = BodyOf[Other]](FString& Actual)
			{
				const FPTAppearance* Appearance = PTTestBots::GetBodyAppearance(Body(Other));
				Actual = DescribeBody(Body(Other));
				return Appearance && Appearance->BodyId == Pick;
			});
		}
		break;
	}

	case EStep::SecondPick:
	{
		if (BotIndex == 1)
		{
			const int32 SecondPick = BodyOf[1] != S.SecondBodyId ? S.SecondBodyId : BodyOf[2];
			Runner.AddTask(TaskDo([this, SecondPick]()
			{
				if (APTPlayerController* Controller = GetController())
				{
					Controller->RequestSelectBody(static_cast<uint8>(SecondPick));
				}
			}));
		}
		Runner.AddTask(TaskWait(2.f)); // the server's answer, if any, has arrived
		Runner.AddFinalCheck(TEXT("bot 1 keeps its first body"), FString::Printf(TEXT("BodyId=%d"), BodyOf[1]), [this, Body, OwnBody, Pick = BodyOf[1]](FString& Actual)
		{
			const APTTrainerCharacter* Bot1 = BotIndex == 1 ? OwnBody() : Body(1);
			const FPTAppearance* Appearance = PTTestBots::GetBodyAppearance(Bot1);
			Actual = DescribeBody(Bot1);
			return Appearance && Appearance->BodyId == Pick;
		});
		break;
	}

	case EStep::Relevance:
	{
		if (BotIndex == 3)
		{
			Runner.AddTask(TaskWalkTo([Far = S.RelevanceFarPoint]() { return Far; }));
			Runner.AddTask(TaskWait(S.RelevanceHoldSeconds));
			// Back among the viewers, not home: spawns can be RelevanceCullDistance apart, so home may stay culled.
			Runner.AddTask(TaskWalkTo([this]()
			{
				const TArray<int32> Others = OtherBots();
				FVector Sum = FVector::ZeroVector;
				for (int32 Other : Others)
				{
					Sum += PositionAtStart[Other];
				}
				return Others.IsEmpty() ? Home : Sum / Others.Num();
			}));
		}
		else
		{
			Runner.AddCheck(TEXT("bot 3 leaves relevance (its body is gone here)"), TEXT("no body"), [Body](FString& Actual)
			{
				const APTTrainerCharacter* Bot3 = Body(3);
				Actual = Bot3 ? FString::Printf(TEXT("body at %s"), *Bot3->GetActorLocation().ToCompactString()) : FString(TEXT("no body"));
				return Bot3 == nullptr;
			});
			Runner.AddCheck(TEXT("bot 3 comes back with the right body"), FString::Printf(TEXT("BodyId=%d"), BodyOf[3]), [Body, Pick = BodyOf[3]](FString& Actual)
			{
				const FPTAppearance* Appearance = PTTestBots::GetBodyAppearance(Body(3));
				Actual = DescribeBody(Body(3));
				return Appearance && Appearance->BodyId == Pick;
			});
		}
		break;
	}

	case EStep::WalkClean:
	{
		// The run's lag, no loss: any real correction here is a client/server mismatch, not the network.
		Runner.AddTask(TaskWalkSquare(S.WalkSeconds));
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		AddCorrectionCheck(TEXT("corrections while walking, no loss"), S.MaxCleanWalkCorrections, 0.f);
		break;
	}

	case EStep::Walk:
	{
		Runner.AddTask(TaskWalkSquare(S.WalkSeconds));
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		AddCorrectionCheck(TEXT("corrections while walking, with loss"), S.MaxWalkCorrections, S.MaxWalkCorrectionError);
		Runner.AddFinalCheck(TEXT("emulated ping"), FString::Printf(TEXT("%.0f..%.0f ms"), S.PingMinMs, S.PingMaxMs), [this, Min = S.PingMinMs, Max = S.PingMaxMs](FString& Actual)
		{
			const APTPlayerController* Controller = GetController();
			const APlayerState* Own = Controller ? Controller->PlayerState.Get() : nullptr;
			const float Ping = Own ? Own->GetPingInMilliseconds() : -1.f;
			Actual = FString::Printf(TEXT("%.0f ms"), Ping);
			return Ping >= Min && Ping <= Max;
		});
		// Ordered checks are polled every frame while the walk runs: each other bot must be seen away from its start.
		const float SeenMoving = S.WalkSquareSize * 0.25f;
		for (int32 Other : OtherBots())
		{
			Runner.AddCheck(FString::Printf(TEXT("sees bot %d walk"), Other), FString::Printf(TEXT("seen > %.0f cm from its start"), SeenMoving), [this, Body, Other, SeenMoving](FString& Actual)
			{
				const APTTrainerCharacter* OtherBody = Body(Other);
				const float Moved = OtherBody ? FVector::Dist2D(OtherBody->GetActorLocation(), PositionAtStart[Other]) : -1.f;
				Actual = FString::Printf(TEXT("%.0f cm"), Moved);
				return Moved > SeenMoving;
			});
		}
		break;
	}

	case EStep::Buff:
	{
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTBuff MoveSpeed %g %g"), S.BuffMultiplier, S.BuffSeconds)));
			Runner.AddTask(TaskWalkSquare(S.BuffSeconds + 2.f));
			Runner.AddTask(TaskWalkTo([this]() { return Home; }));
			AddCorrectionCheck(TEXT("corrections around the speed buff, no loss"), S.MaxBuffCorrections, 0.f);
		}
		break;
	}

	case EStep::EmoteMash:
	{
		const int32 Burst = GetBurst(PTNetTags::Net_Action_Emote);
		if (BotIndex == 2)
		{
			Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Emote), S.EmoteMashPresses));
			Runner.AddTask(TaskWait(2.f));
		}
		else
		{
			Runner.AddCheck(TEXT("bot 2's emote starts as often as the burst allows"), FString::Printf(TEXT(">= %d starts"), Burst), [this, Body, Burst](FString& Actual)
			{
				const int32 Starts = static_cast<uint8>(EmoteSequence(Body(2)) - EmoteSequenceAtStart[2]);
				Actual = FString::Printf(TEXT("%d starts"), Starts);
				return Starts >= Burst;
			});
			Runner.AddFinalCheck(TEXT("bot 2's mash plays exactly the burst"), FString::Printf(TEXT("%d starts"), Burst), [this, Body, Burst](FString& Actual)
			{
				const int32 Starts = static_cast<uint8>(EmoteSequence(Body(2)) - EmoteSequenceAtStart[2]);
				Actual = FString::Printf(TEXT("%d starts"), Starts);
				return Starts == Burst;
			});
		}
		break;
	}

	case EStep::EmoteCancel:
	{
		if (BotIndex == 2)
		{
			Runner.AddTask(TaskWait(S.EmoteRefillWait));
			Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Emote)));
			Runner.AddTask(TaskWaitUntil([OwnBody]() { return IsEmoting(OwnBody()); }, 3.f));
			Runner.AddTask(TaskWait(S.EmoteHoldBeforeCancel));
			Runner.AddTask(TaskPushMove(FVector::ForwardVector, 1.f));
			Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		}
		else
		{
			Runner.AddCheck(TEXT("bot 2 emotes"), TEXT("emoting"), [Body](FString& Actual)
			{
				const bool bEmoting = IsEmoting(Body(2));
				Actual = bEmoting ? TEXT("emoting") : TEXT("not emoting");
				return bEmoting;
			});
			Runner.AddCheck(TEXT("bot 2's movement cancels the emote"), TEXT("not emoting"), [Body](FString& Actual)
			{
				const bool bEmoting = IsEmoting(Body(2));
				Actual = bEmoting ? TEXT("emoting") : TEXT("not emoting");
				return !bEmoting;
			});
		}
		break;
	}

	case EStep::BodyPartAdd:
	case EStep::BodyPartInvalid:
	case EStep::BodyPartRemove:
	{
		const bool bRemove = Step == EStep::BodyPartRemove;
		if (BotIndex == 1)
		{
			if (Step == EStep::BodyPartInvalid)
			{
				Runner.AddTask(TaskExec(TEXT("PTSetPart Hair 255")));
				Runner.AddTask(TaskWait(0.7f));
				Runner.AddTask(TaskExec(TEXT("PTSetSlider 1 129")));
				Runner.AddTask(TaskWait(1.f));
			}
			else
			{
				Runner.AddTask(TaskExec(bRemove ? TEXT("PTSetPart Hair 0") : TEXT("PTSetPart Hair 1")));
				Runner.AddTask(TaskWait(0.7f));
				Runner.AddTask(TaskExec(bRemove ? TEXT("PTSetPartColor Hair 0") : TEXT("PTSetPartColor Hair 1")));
				Runner.AddTask(TaskWait(0.7f));
				Runner.AddTask(TaskExec(bRemove ? TEXT("PTSetSlider 0 128") : TEXT("PTSetSlider 0 200")));
			}
		}
		// Both the owner and the other bot inspect the replicated record and the actual presentation component.
		Runner.AddFinalCheck(TEXT("local view of bot 1 part/color/height"), bRemove ? TEXT("base restored") : TEXT("hair 1/color 1/height 200"), [Body, bRemove](FString& Actual)
		{
			const FPTAppearance* A = PTTestBots::GetBodyAppearance(Body(1));
			Actual = A ? A->ToString() : TEXT("no body appearance");
			return A && A->Parts[1] == (bRemove ? 0 : 1) && A->HairColor == (bRemove ? 0 : 1)
				&& A->Sliders[0] == (bRemove ? 128 : 200) && A->Sliders[1] == 128;
		});
		Runner.AddCheck(TEXT("cone presentation added or hidden"), bRemove ? TEXT("no visible cone") : TEXT("visible cone on head"), [Body, bRemove](FString& Actual)
		{
			APTTrainerCharacter* Trainer = Body(1);
			if (!Trainer) { Actual = TEXT("no trainer"); return false; }
			TArray<UStaticMeshComponent*> Components;
			Trainer->GetComponents(Components);
			bool bCone = false;
			for (const UStaticMeshComponent* Part : Components)
			{
				if (Part->GetStaticMesh() && Part->GetStaticMesh()->GetPathName() == TEXT("/Engine/BasicShapes/Cone.Cone") && Part->IsVisible())
				{
					bCone = Part->GetAttachSocketName() == TEXT("head");
				}
			}
			Actual = bCone ? TEXT("visible cone") : TEXT("no visible cone");
			return bRemove ? !bCone : bCone;
		});
		Runner.AddTask(TaskWait(2.f));
		break;
	}
	case EStep::ViewGesture:
	{
		if (BotIndex != 1) { break; }
		GestureDexRequests = GestureMapRequests = 0;
		if (APTPlayerController* PC = GetController())
		{
			PC->OnDexToggle.AddWeakLambda(this, [this]() { ++GestureDexRequests; });
			PC->OnMapRequested.AddWeakLambda(this, [this]() { ++GestureMapRequests; });
		}
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Dex), 1));
		Runner.AddTask(TaskWait(0.2f));
		Runner.AddTask(TaskDo([this]() { StepFlags[0] = GestureDexRequests == 1 && GestureMapRequests == 0; }));
		// Repeat injection every frame, just as a held touch action; a single injected frame is only a tap.
		Runner.AddTask([this, GetAction = ActionOf(&UPTInputConfig::Dex), End = -1.0]() mutable
		{
			if (End < 0.0) { End = Now() + GetController()->MapHoldSeconds + 0.2f; }
			if (Now() >= End) { return true; }
			InjectAction(GetAction(), FVector(1.f, 0.f, 0.f));
			return false;
		});
		Runner.AddTask(TaskWait(0.3f));
		Runner.AddTask(TaskDo([this]()
		{
			StepFlags[1] = GestureDexRequests == 1 && GestureMapRequests == 1;
			if (APTPlayerController* PC = GetController())
			{
				PC->OnDexToggle.RemoveAll(this);
				PC->OnMapRequested.RemoveAll(this);
				PC->CloseDialogue();
				// The hold can replace the index with the map. Toggling the index here would open another Full panel.
				// Close the current panel through the same Menu input a player uses.
				if (PC->IsWorldInputBlocked() && PC->GetInputConfig())
				{
					InjectAction(PC->GetInputConfig()->Menu, FVector(1.f, 0.f, 0.f));
				}
			}
		}));
		Runner.AddTask(TaskWaitUntil([this]() { const APTPlayerController* PC = GetController(); return PC && !PC->IsWorldInputBlocked(); }, 2.f));
		Runner.AddFinalCheck(TEXT("view gesture closes its Full panel"), TEXT("world input released"), [this](FString& Actual)
		{
			const APTPlayerController* PC = GetController();
			const bool bReleased = PC && !PC->IsWorldInputBlocked();
			Actual = bReleased ? TEXT("world input released") : TEXT("still blocked");
			return bReleased;
		});
		Runner.AddFinalCheck(TEXT("tap requests only Dex"), TEXT("one Dex, zero Map"), [this](FString& Actual) { Actual = FString::Printf(TEXT("Dex %d Map %d"), GestureDexRequests, GestureMapRequests); return StepFlags[0]; });
		Runner.AddFinalCheck(TEXT("hold requests Map without another Dex"), TEXT("one Dex, one Map"), [this](FString& Actual) { Actual = FString::Printf(TEXT("Dex %d Map %d"), GestureDexRequests, GestureMapRequests); return StepFlags[1]; });
		break;
	}
	case EStep::Dye:
	case EStep::Wear:
	case EStep::Unwear:
	case EStep::SetBody:
	case EStep::Look:
	{
		FString Command;
		switch (Step)
		{
		case EStep::Dye: Command = FString::Printf(TEXT("PTDye %s %d"), *S.DyeRegion, S.DyeIndex); break;
		case EStep::Wear: Command = FString::Printf(TEXT("PTWear %d"), S.OutfitId); break;
		case EStep::Unwear: Command = FString::Printf(TEXT("PTUnwear %d"), S.OutfitId); break;
		case EStep::SetBody: Command = FString::Printf(TEXT("PTSetBody %d"), S.SecondBodyId); break;
		default: Command = FString::Printf(TEXT("PTLook %s %d"), *S.LookLayer, S.LookId); break;
		}
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskExec(Command));
			if (Step == EStep::Dye)
			{
				Runner.AddTask(TaskExec(FString::Printf(TEXT("PTDye Skin %d"), S.SkinIndex)));
			}
			break;
		}
		const FString Name = FString::Printf(TEXT("sees bot 1 after '%s'"), *Command);
		switch (Step)
		{
		case EStep::Dye:
			Runner.AddCheck(Name, FString::Printf(TEXT("Dye[%s]=%d Skin=%d"), *S.DyeRegion, S.DyeIndex, S.SkinIndex), [Body, Region, Dye = S.DyeIndex, Skin = S.SkinIndex](FString& Actual)
			{
				const FPTAppearance* Appearance = PTTestBots::GetBodyAppearance(Body(1));
				Actual = DescribeBody(Body(1));
				return Appearance && Appearance->Dye[Region] == Dye && Appearance->SkinTone == Skin;
			});
			break;
		case EStep::Wear:
			Runner.AddCheck(Name, FString::Printf(TEXT("wearing %d over %d slots, nothing else in them"), S.OutfitId, S.OutfitSlotCount), [Body, Outfit = S.OutfitId, SlotCount = S.OutfitSlotCount](FString& Actual)
			{
				const FPTAppearance* Appearance = PTTestBots::GetBodyAppearance(Body(1));
				const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog();
				const UPTOutfitDefinition* Suit = Catalog ? Catalog->FindOutfit(static_cast<uint16>(Outfit)) : nullptr;
				Actual = DescribeBody(Body(1));
				if (!Appearance || !Suit || !Appearance->IsWearing(static_cast<uint16>(Outfit)))
				{
					return false;
				}
				if (FMath::CountBits(static_cast<uint32>(Suit->Slots)) != SlotCount)
				{
					Actual += FString::Printf(TEXT(" (outfit %d has slot bits 0x%x)"), Outfit, Suit->Slots);
					return false;
				}
				for (uint16 Worn : Appearance->Worn)
				{
					const UPTOutfitDefinition* Other = (Worn != 0 && Worn != Outfit) ? Catalog->FindOutfit(Worn) : nullptr;
					if (Other && (Other->Slots & Suit->Slots) != 0)
					{
						Actual += FString::Printf(TEXT(" (outfit %d shares a slot)"), Worn);
						return false;
					}
				}
				return true;
			});
			break;
		case EStep::Unwear:
			Runner.AddCheck(Name, FString::Printf(TEXT("not wearing %d"), S.OutfitId), [Body, Outfit = S.OutfitId](FString& Actual)
			{
				const FPTAppearance* Appearance = PTTestBots::GetBodyAppearance(Body(1));
				Actual = DescribeBody(Body(1));
				return Appearance && !Appearance->IsWearing(static_cast<uint16>(Outfit));
			});
			break;
		case EStep::SetBody:
			Runner.AddCheck(Name, FString::Printf(TEXT("BodyId=%d, Dye[%s]=%d Skin=%d kept"), S.SecondBodyId, *S.DyeRegion, S.DyeIndex, S.SkinIndex), [Body, Region, NewBody = S.SecondBodyId, Dye = S.DyeIndex, Skin = S.SkinIndex](FString& Actual)
			{
				const FPTAppearance* Appearance = PTTestBots::GetBodyAppearance(Body(1));
				Actual = DescribeBody(Body(1));
				return Appearance && Appearance->BodyId == NewBody && Appearance->Dye[Region] == Dye && Appearance->SkinTone == Skin;
			});
			break;
		default:
			Runner.AddCheck(Name, FString::Printf(TEXT("%s look %d"), *S.LookLayer, S.LookId), [Body, Look = S.LookId, bZone = S.LookLayer == TEXT("Zone")](FString& Actual)
			{
				const APTTrainerCharacter* Bot1 = Body(1);
				const UPTAppearanceComponent* Appearance = Bot1 ? Bot1->GetAppearance() : nullptr;
				const int32 Current = Appearance ? (bZone ? Appearance->GetOverrides().ZoneLookId : Appearance->GetOverrides().TransformLookId) : -1;
				Actual = FString::Printf(TEXT("look %d"), Current);
				return Current == Look;
			});
			break;
		}
		break;
	}

	case EStep::Damage:
	{
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTDamageSelf %g %s"), S.DamagePower, *S.DamageType)));
			// ADR-011: the trainer has a defense set (its own client sees it) and no MP.
			Runner.AddCheck(TEXT("own Defense reaches its owner"), TEXT("Defense > 0"), [State](FString& Actual)
			{
				const float Defense = PTTestBots::GetAttribute(State(1), UPTDefenseSet::GetDefenseAttribute());
				Actual = FString::Printf(TEXT("Defense %.1f"), Defense);
				return Defense > 0.f;
			});
			Runner.AddCheck(TEXT("the trainer has no MP"), TEXT("no mana set"), [State](FString& Actual)
			{
				const APTPlayerState* Own = State(1);
				const UAbilitySystemComponent* ASC = Own ? Own->GetAbilitySystemComponent() : nullptr;
				const bool bHasMana = ASC && ASC->HasAttributeSetForAttribute(UPTManaSet::GetManaAttribute());
				Actual = !ASC ? TEXT("no ability system") : (bHasMana ? TEXT("has a mana set") : TEXT("no mana set"));
				return ASC && !bHasMana;
			});
		}
		else
		{
			Runner.AddCheck(TEXT("bot 1 loses health (world damage always hits)"), TEXT("0 < Health < MaxHealth, alive"), [Body, State](FString& Actual)
			{
				const float Health = PTTestBots::GetAttribute(State(1), UPTVitalSet::GetHealthAttribute());
				const float MaxHealth = PTTestBots::GetAttribute(State(1), UPTVitalSet::GetMaxHealthAttribute());
				const bool bDead = UPTCombatLibrary::IsDead(Body(1));
				Actual = FString::Printf(TEXT("Health %.1f / %.1f, dead %s"), Health, MaxHealth, *YesNo(bDead));
				return Health > 0.f && Health < MaxHealth && !bDead;
			});
			// ADR-011: Health and MaxHealth reach everyone; Defense is owner only, so another client never receives it.
			Runner.AddCheck(TEXT("bot 1's MaxHealth replicates, its Defense doesn't"), TEXT("MaxHealth > 0, Defense 0"), [State](FString& Actual)
			{
				const float MaxHealth = PTTestBots::GetAttribute(State(1), UPTVitalSet::GetMaxHealthAttribute());
				const float Defense = PTTestBots::GetAttribute(State(1), UPTDefenseSet::GetDefenseAttribute());
				Actual = FString::Printf(TEXT("MaxHealth %.1f, Defense %.1f"), MaxHealth, Defense);
				return MaxHealth > 0.f && Defense == 0.f;
			});
		}
		break;
	}

	case EStep::Death:
	{
		bSawDeath = false;
		DeadBody.Reset();
		MaxDeadDrift = 0.f;
		bEmotedWhileDead = false;
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTDamageSelf %g %s"), S.LethalDamagePower, *S.LethalDamageType)));
			Runner.AddTask(TaskWaitUntil([OwnBody]() { return UPTCombatLibrary::IsDead(OwnBody()); }, 5.f));
			// Everything a dead player tries is ignored: move, emote, interact, heal.
			Runner.AddTask(TaskPushMove(FVector::ForwardVector, S.DeadMoveSeconds));
			Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Emote)));
			Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Interact)));
			Runner.AddTask(TaskExec(TEXT("PTHeal")));
			break;
		}
		// Watch bot 1 until a new, living body replaces the dead one.
		Runner.AddTask([this, Body]()
		{
			APTTrainerCharacter* Bot1 = Body(1);
			if (Bot1 && UPTCombatLibrary::IsDead(Bot1))
			{
				if (!bSawDeath)
				{
					bSawDeath = true;
					DeadBody = Bot1;
					DeadLocation = Bot1->GetActorLocation();
				}
				MaxDeadDrift = FMath::Max(MaxDeadDrift, static_cast<float>(FVector::Dist2D(Bot1->GetActorLocation(), DeadLocation)));
				bEmotedWhileDead |= IsEmoting(Bot1);
			}
			return bSawDeath && Bot1 && Bot1 != DeadBody.Get() && !UPTCombatLibrary::IsDead(Bot1);
		});
		Runner.AddCheck(TEXT("bot 1 dies"), TEXT("State.Dead seen"), [this](FString& Actual)
		{
			Actual = bSawDeath ? TEXT("State.Dead seen") : TEXT("never dead");
			return bSawDeath;
		});
		Runner.AddCheck(TEXT("bot 1 respawns as a new, living body"), TEXT("new body, not dead"), [this, Body](FString& Actual)
		{
			const APTTrainerCharacter* Bot1 = Body(1);
			const bool bNew = Bot1 && Bot1 != DeadBody.Get();
			const bool bDead = UPTCombatLibrary::IsDead(Bot1);
			Actual = FString::Printf(TEXT("body %s, new %s, dead %s"), *GetNameSafe(Bot1), *YesNo(bNew), *YesNo(bDead));
			return bNew && !bDead;
		});
		Runner.AddCheck(TEXT("full health after respawn"), TEXT("Health = MaxHealth"), [State](FString& Actual)
		{
			const float Health = PTTestBots::GetAttribute(State(1), UPTVitalSet::GetHealthAttribute());
			const float MaxHealth = PTTestBots::GetAttribute(State(1), UPTVitalSet::GetMaxHealthAttribute());
			Actual = FString::Printf(TEXT("Health %.1f / %.1f"), Health, MaxHealth);
			return MaxHealth > 0.f && FMath::IsNearlyEqual(Health, MaxHealth, 0.5f);
		});
		Runner.AddCheck(TEXT("not in combat after respawn"), TEXT("no State.InCombat"), [Body](FString& Actual)
		{
			const bool bInCombat = UPTCombatLibrary::IsInCombat(Body(1));
			Actual = bInCombat ? TEXT("InCombat") : TEXT("no InCombat");
			return !bInCombat;
		});
		Runner.AddCheck(TEXT("same look after respawn"), PTTestBots::Describe(AppearanceAtStart[1]), [this, Body](FString& Actual)
		{
			const FPTAppearance* Appearance = PTTestBots::GetBodyAppearance(Body(1));
			Actual = DescribeBody(Body(1));
			return Appearance && *Appearance == AppearanceAtStart[1];
		});
		Runner.AddCheck(TEXT("death ends the transform look"), TEXT("look 0"), [Body](FString& Actual)
		{
			const APTTrainerCharacter* Bot1 = Body(1);
			const UPTAppearanceComponent* Appearance = Bot1 ? Bot1->GetAppearance() : nullptr;
			const int32 Look = Appearance ? Appearance->GetOverrides().TransformLookId : -1;
			Actual = FString::Printf(TEXT("look %d"), Look);
			return Look == 0;
		});
		Runner.AddFinalCheck(TEXT("the dead body ignores move input"), FString::Printf(TEXT("drift <= %.0f cm"), S.DeadMoveTolerance), [this, Max = S.DeadMoveTolerance](FString& Actual)
		{
			Actual = FString::Printf(TEXT("%.0f cm"), MaxDeadDrift);
			return MaxDeadDrift <= Max;
		});
		Runner.AddFinalCheck(TEXT("no emote while dead"), TEXT("never emoting while dead"), [this](FString& Actual)
		{
			Actual = bEmotedWhileDead ? TEXT("emoted while dead") : TEXT("never emoting while dead");
			return !bEmotedWhileDead;
		});
		break;
	}

	case EStep::Sign:
	{
		if (BotIndex != 1)
		{
			break;
		}
		auto Sign = Interactable(S.SignLabel);
		auto Chest = Interactable(S.ChestLabel);
		AddApproachPair(Sign, Chest);
		Runner.AddTask(TaskFocus(Sign));
		Runner.AddTask(TaskWait(0.5f)); // the focus timer (0.2 s) updates the highlight
		Runner.AddTask(TaskDo([this, Sign]() { StepFlags[4] = IsLit(Sign()); }));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Interact)));
		Runner.AddTask(TaskWaitUntil([this, Sign]() { return CountAnswers(Sign(), EPTInteractionOutcome::Done) > 0; }, S.InteractAnswerTimeout));
		// ADR-013: interactables are chosen by facing them, not with Tab (Tab cycles creatures).
		Runner.AddTask(TaskFocus(Chest));
		Runner.AddTask(TaskWaitUntil([this, FocusIs, Label = S.ChestLabel]() { return StepFlags[0] = FocusIs(Label); }, 1.5f));
		Runner.AddTask(TaskWait(0.5f));
		// ADR-020: everything usable within range is lit, so both stay lit beside the pair.
		Runner.AddTask(TaskDo([this, Sign, Chest]() { StepFlags[5] = IsLit(Chest()) && IsLit(Sign()); }));
		Runner.AddTask(TaskFocus(Sign));
		Runner.AddTask(TaskWaitUntil([this, FocusIs, Label = S.SignLabel]() { return StepFlags[1] = FocusIs(Label); }, 1.5f));
		Runner.AddCheck(FString::Printf(TEXT("reading %s"), *S.SignLabel), TEXT("Done"), [this, Sign](FString& Actual)
		{
			const int32 Done = CountAnswers(Sign(), EPTInteractionOutcome::Done);
			Actual = Sign() ? FString::Printf(TEXT("%d Done answers"), Done) : FString(TEXT("sign not found"));
			return Done > 0;
		});
		Runner.AddCheck(TEXT("the focused sign is highlighted (rim or outline, ADR-014/020)"), TEXT("lit"), [this](FString& Actual)
		{
			Actual = StepFlags[4] ? TEXT("lit") : TEXT("not lit");
			return StepFlags[4];
		});
		Runner.AddCheck(TEXT("everything usable within range is lit (ADR-020)"), TEXT("chest and sign lit"), [this](FString& Actual)
		{
			Actual = StepFlags[5] ? TEXT("chest and sign lit") : TEXT("wrong");
			return StepFlags[5];
		});
		Runner.AddCheck(TEXT("facing the chest moves the focus sign -> chest"), TEXT("chest focused"), [this](FString& Actual)
		{
			Actual = StepFlags[0] ? TEXT("chest focused") : TEXT("focus did not move to the chest");
			return StepFlags[0];
		});
		Runner.AddCheck(TEXT("facing the sign moves the focus chest -> sign"), TEXT("sign focused"), [this](FString& Actual)
		{
			Actual = StepFlags[1] ? TEXT("sign focused") : TEXT("focus did not come back to the sign");
			return StepFlags[1];
		});
		break;
	}

	case EStep::ChestOnce:
	case EStep::ChestOther:
	{
		const int32 Opener = Step == EStep::ChestOnce ? 1 : 3;
		if (BotIndex != Opener)
		{
			break;
		}
		auto Sign = Interactable(S.SignLabel);
		auto Chest = Interactable(S.ChestLabel);
		AddApproachPair(Sign, Chest);
		Runner.AddTask(TaskFocus(Chest));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Interact)));
		Runner.AddTask(TaskWaitUntil([this, Chest]() { return CountAnswers(Chest(), EPTInteractionOutcome::Done) > 0; }, S.InteractAnswerTimeout));
		if (Step == EStep::ChestOnce)
		{
			// Opened: the chest must drop out of this player's focus, and E must not open it again.
			double WatchEnd = -1.0;
			int32 Presses = 0;
			Runner.AddTask([this, FocusIs, Chest, Label = S.ChestLabel, WatchEnd, Presses]() mutable
			{
				if (WatchEnd < 0.0)
				{
					WatchEnd = Now() + 2.0;
				}
				StepFlags[2] |= FocusIs(Label);
				// Face the opened chest now and then: it must stay out of the focus (ADR-008).
				const APTTrainerCharacter* Body = GetOwnBody();
				const UPTInteractableComponent* Opened = Chest();
				if (Body && Opened && Presses < 4 && GFrameCounter % 20 == 0)
				{
					InjectMoveToward(Opened->GetOwner()->GetActorLocation() - Body->GetActorLocation());
					++Presses;
				}
				return Now() >= WatchEnd;
			});
			Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Interact)));
			Runner.AddTask(TaskWait(S.InteractAnswerTimeout));
		}
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		Runner.AddCheck(FString::Printf(TEXT("%s opens for bot %d"), *S.ChestLabel, Opener), TEXT("Done"), [this, Chest](FString& Actual)
		{
			const int32 Done = CountAnswers(Chest(), EPTInteractionOutcome::Done);
			Actual = Chest() ? FString::Printf(TEXT("%d Done answers"), Done) : FString(TEXT("chest not found"));
			return Done > 0;
		});
		if (Step == EStep::ChestOnce)
		{
			Runner.AddFinalCheck(TEXT("an opened chest leaves the focus"), TEXT("never focused again"), [this](FString& Actual)
			{
				Actual = StepFlags[2] ? TEXT("focused again") : TEXT("never focused again");
				return !StepFlags[2];
			});
			Runner.AddFinalCheck(TEXT("the chest opens only once"), TEXT("1 Done answer"), [this, Chest](FString& Actual)
			{
				const int32 Done = CountAnswers(Chest(), EPTInteractionOutcome::Done);
				Actual = FString::Printf(TEXT("%d Done answers"), Done);
				return Done == 1;
			});
		}
		break;
	}

	case EStep::ChestFar:
	{
		if (BotIndex != 2)
		{
			break;
		}
		auto FarChest = Interactable(S.FarChestLabel);
		Runner.AddTask(TaskWalkTo([this, FarChest]() { return PointNear(FarChest(), nullptr); }));
		Runner.AddTask(TaskFocus(FarChest));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Interact)));
		Runner.AddTask(TaskWaitUntil([this, FarChest]() { return CountAnswers(FarChest(), EPTInteractionOutcome::Done) > 0; }, S.InteractAnswerTimeout));
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		Runner.AddCheck(FString::Printf(TEXT("walking to %s and opening it"), *S.FarChestLabel), TEXT("Done"), [this, FarChest](FString& Actual)
		{
			const int32 Done = CountAnswers(FarChest(), EPTInteractionOutcome::Done);
			Actual = FarChest() ? FString::Printf(TEXT("%d Done answers"), Done) : FString(TEXT("chest not found"));
			return Done > 0;
		});
		break;
	}

	case EStep::InteractMash:
	{
		if (BotIndex != 1)
		{
			break;
		}
		auto Sign = Interactable(S.SignLabel);
		Runner.AddTask(TaskWalkTo([this, Sign]() { return PointNear(Sign(), nullptr); }));
		Runner.AddTask(TaskFocus(Sign));
		Runner.AddTask(TaskWait(S.InteractRefillWait));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Interact), S.InteractMashPresses));
		Runner.AddTask(TaskWait(S.InteractAnswerTimeout));
		Runner.AddCheck(TEXT("the sign still answers during the mash"), TEXT(">= 1 Done"), [this, Sign](FString& Actual)
		{
			const int32 Done = CountAnswers(Sign(), EPTInteractionOutcome::Done);
			Actual = FString::Printf(TEXT("%d Done answers"), Done);
			return Done > 0;
		});
		break;
	}

	case EStep::InteractFarthest:
	{
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskWait(S.InteractRefillWait));
			Runner.AddTask(TaskExec(TEXT("PTTestInteractFarthest")));
			Runner.AddTask(TaskWait(1.5f));
			Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		}
		break;
	}

	case EStep::StaffGate:
	{
		// The ribbon (screen 2.7): bot 1, staff, announces and every bot gets the text; bot 3's own try (in the list
		// below) is refused like every other staff command.
		AnnouncementsSeen = 0;
		LastAnnouncement.Reset();
		if (APTPlayerController* Listener = GetController())
		{
			Listener->OnAnnouncement.RemoveAll(this);
			Listener->OnAnnouncement.AddWeakLambda(this, [this](EPTAnnounceKind Kind, const FText& Message)
			{
				++AnnouncementsSeen;
				LastAnnouncement = FString::Printf(TEXT("%d %s"), static_cast<int32>(Kind), *Message.ToString());
			});
		}
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskExec(TEXT("PTAnnounce 1 \"  Hordes at eight  \"")));
		}
		Runner.AddFinalCheck(TEXT("the staff announcement arrived once, trimmed, with its kind"), TEXT("1 x '1 Hordes at eight'"), [this](FString& Actual)
		{
			Actual = FString::Printf(TEXT("%d x '%s'"), AnnouncementsSeen, *LastAnnouncement);
			return AnnouncementsSeen == 1 && LastAnnouncement == TEXT("1 Hordes at eight");
		});
		if (BotIndex == 3)
		{
			for (const FPTTestStaffCommand& Command : S.StaffGateCommands)
			{
				Runner.AddTask(TaskExec(Command.Command));
				Runner.AddTask(TaskWait(S.StaffCommandGap));
			}
			Runner.AddTask(TaskWait(1.5f));
		}
		else
		{
			Runner.AddTask(TaskWait(S.StaffGateCommands.Num() * S.StaffCommandGap + 2.f));
			Runner.AddFinalCheck(TEXT("bot 3's look is unchanged (no command applied)"), PTTestBots::Describe(AppearanceAtStart[3]), [this, Body](FString& Actual)
			{
				const FPTAppearance* Appearance = PTTestBots::GetBodyAppearance(Body(3));
				Actual = DescribeBody(Body(3));
				return Appearance && *Appearance == AppearanceAtStart[3];
			});
		}
		break;
	}

	case EStep::Team:
	{
		// F5 (ADR-012): bot 1 gives itself creatures; only bot 1 may receive the records (COND_OwnerOnly).
		auto TeamOf = [State](int32 Bot) -> const UPTCreatureTeamComponent*
		{
			const APTPlayerState* PS = State(Bot);
			return PS ? PS->GetCreatureTeam() : nullptr;
		};
		if (BotIndex == 1)
		{
			for (int32 Give = 0; Give < S.TeamGiveCount; ++Give)
			{
				Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveCreature %d"), S.TeamGiveSpecies)));
				Runner.AddTask(TaskWait(S.TeamCommandGap));
			}
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveCreature %d"), S.TeamUnknownSpecies)));
			Runner.AddTask(TaskWait(S.TeamCommandGap));
			// Plus the dev starter every trainer gets at login (M2 S5).
			const int32 Expected = S.TeamGiveCount + (GetDefault<UPTCreatureSettings>()->DevStarterSpecies > 0 ? 1 : 0);
			Runner.AddCheck(TEXT("bot 1 receives its new records (and its dev starter)"), FString::Printf(TEXT("%d records"), Expected), [TeamOf, Count = Expected](FString& Actual)
			{
				const UPTCreatureTeamComponent* Team = TeamOf(1);
				Actual = Team ? FString::Printf(TEXT("%d records"), Team->Num()) : TEXT("no team");
				return Team && Team->Num() == Count;
			});
			// Net.Action.RenameCreature (2026-10-14): a creature of the team takes a nickname, kept on its record.
			Runner.AddTask(TaskDo([this, TeamOf]()
			{
				const UPTCreatureTeamComponent* Team = TeamOf(1);
				const TArray<FPTCreatureInstance> Records = Team ? Team->GetRecords() : TArray<FPTCreatureInstance>();
				if (!Records.IsEmpty() && GetController())
				{
					GetController()->RequestRenameCreature(Records.Last().InstanceId, TEXT("Brasa"));
				}
			}));
			Runner.AddTask(TaskWaitUntil([this, TeamOf]()
			{
				const UPTCreatureTeamComponent* Team = TeamOf(1);
				const TArray<FPTCreatureInstance> Records = Team ? Team->GetRecords() : TArray<FPTCreatureInstance>();
				StepFlags[5] = !Records.IsEmpty() && Records.Last().Nickname == TEXT("Brasa");
				return StepFlags[5];
			}, 6.f));
			Runner.AddFinalCheck(TEXT("a creature renamed through Net.Action.RenameCreature keeps the nickname on its record"), TEXT("Brasa"), [this, TeamOf](FString& Actual)
			{
				const UPTCreatureTeamComponent* Team = TeamOf(1);
				const TArray<FPTCreatureInstance> Records = Team ? Team->GetRecords() : TArray<FPTCreatureInstance>();
				Actual = Records.IsEmpty() ? TEXT("no records") : Records.Last().Nickname;
				return StepFlags[5];
			});
			Runner.AddFinalCheck(TEXT("the records are complete and unique"), TEXT("valid, distinct InstanceIds, species, moves, HP"), [TeamOf, Species = S.TeamGiveSpecies](FString& Actual)
			{
				const UPTCreatureTeamComponent* Team = TeamOf(1);
				const TArray<FPTCreatureInstance> Records = Team ? Team->GetRecords() : TArray<FPTCreatureInstance>();
				TSet<FGuid> Ids;
				bool bComplete = !Records.IsEmpty();
				for (const FPTCreatureInstance& Record : Records)
				{
					Ids.Add(Record.InstanceId);
					bComplete &= Record.IsValid() && Record.SpeciesId == Species && Record.EquippedMoves[0] != 0
						&& Record.CurrentHP > 0.f && Record.Origin == EPTCreatureOrigin::Debug;
				}
				Actual = FString::Printf(TEXT("%d records, %d distinct ids, complete %s"), Records.Num(), Ids.Num(), *YesNo(bComplete));
				return bComplete && Ids.Num() == Records.Num();
			});
		}
		else
		{
			Runner.AddTask(TaskWait(S.TeamCommandGap * (S.TeamGiveCount + 1) + S.TeamSettleWait));
			Runner.AddFinalCheck(TEXT("bot 1's team never reaches this client"), TEXT("0 records"), [TeamOf](FString& Actual)
			{
				const UPTCreatureTeamComponent* Team = TeamOf(1);
				Actual = Team ? FString::Printf(TEXT("%d records"), Team->Num()) : TEXT("no team component");
				return Team && Team->Num() == 0;
			});
		}
		break;
	}

	case EStep::Target:
	{
		// M2 S4 (ADR-013): wild creatures, selection (owner only), the faint and the body's removal.
		auto FindNear = [this](float Radius, int32 Species, bool bDead) -> APTCreatureCharacter*
		{
			const APawn* Pawn = GetController() ? GetController()->GetPawn() : nullptr;
			APTCreatureCharacter* Best = nullptr;
			float BestDist = FMath::Square(Radius);
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Pawn && It; ++It)
			{
				const float Dist = FVector::DistSquared2D(It->GetActorLocation(), Pawn->GetActorLocation());
				if (It->GetSpeciesId() == Species && UPTCombatLibrary::IsDead(*It) == bDead && Dist < BestDist)
				{
					Best = *It;
					BestDist = Dist;
				}
			}
			return Best;
		};
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d"), S.TargetSpawnSpecies))); // a normal wild one is Passive (ADR-019): no fight unless hit
			Runner.AddTask(TaskWait(S.TargetCommandGap * 2.f));
			Runner.AddTask(TaskDo([this, FindNear, Species = S.TargetSpawnSpecies, Radius = S.TargetSearchRadius]()
			{
				TargetCreature = FindNear(Radius, Species, false);
				if (TargetCreature.IsValid() && GetController())
				{
					GetController()->GetTargetSelection()->RequestSelect(TargetCreature.Get());
				}
			}));
			Runner.AddTask(TaskWait(S.TargetCommandGap));
			Runner.AddCheck(TEXT("the spawned creature is selected (the server's answer)"), TEXT("selected"), [this](FString& Actual)
			{
				const AActor* Selected = GetController() ? GetController()->GetTargetSelection()->GetSelected() : nullptr;
				Actual = !TargetCreature.IsValid() ? TEXT("no creature found near bot 1")
					: Selected == TargetCreature.Get() ? TEXT("selected") : FString::Printf(TEXT("selected %s"), *GetNameSafe(Selected));
				return TargetCreature.IsValid() && Selected == TargetCreature.Get();
			});
			Runner.AddCheck(TEXT("selecting doesn't provoke"), TEXT("not in combat"), [this](FString& Actual)
			{
				const bool bInCombat = TargetCreature.IsValid() && UPTCombatLibrary::IsInCombat(TargetCreature.Get());
				Actual = bInCombat ? TEXT("in combat") : TEXT("not in combat");
				return TargetCreature.IsValid() && !bInCombat;
			});
			Runner.AddCheck(TEXT("the creature shows its visual (if this PC has the local placeholders)"), TEXT("as the local asset says"), [this](FString& Actual)
			{
				const bool bHasLocal = IAssetRegistry::GetChecked().GetAssetByObjectPath(UPTLocalCreatureVisuals::AssetPath).IsValid();
				const UPTCreatureVisualComponent* Visual = TargetCreature.IsValid() ? TargetCreature->GetVisual() : nullptr;
				const bool bShown = Visual && Visual->HasVisual();
				Actual = FString::Printf(TEXT("local placeholders %s, visual %s"), *YesNo(bHasLocal), *YesNo(bShown));
				return Visual && bShown == bHasLocal;
			});
			Runner.AddCheck(TEXT("the creature's feet are on the floor (lowest bone at the capsule's bottom)"), FString::Printf(TEXT("within %.0f cm"), S.TargetFootTolerance), [this, Tolerance = S.TargetFootTolerance](FString& Actual)
			{
				// The S4 floor bug: the clips moved the body meters off. Without a visual (no local placeholders) there are no bones.
				const APTCreatureCharacter* Creature = TargetCreature.Get();
				const USkeletalMeshComponent* Mesh = Creature ? Creature->GetMesh() : nullptr;
				if (!Mesh || !Mesh->GetSkeletalMeshAsset() || Mesh->GetNumBones() == 0)
				{
					Actual = Creature ? TEXT("no visual on this PC (nothing to check)")
						: LastFootOffset < TNumericLimits<float>::Max() ? FString::Printf(TEXT("creature gone; last seen: lowest bone %.1f cm from the capsule bottom"), LastFootOffset) : TEXT("no creature");
					return Creature != nullptr;
				}
				float Lowest = TNumericLimits<float>::Max();
				for (int32 Bone = 0; Bone < Mesh->GetNumBones(); ++Bone)
				{
					Lowest = FMath::Min(Lowest, static_cast<float>(Mesh->GetBoneLocation(Mesh->GetBoneName(Bone)).Z));
				}
				const float Bottom = Creature->GetActorLocation().Z - Creature->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
				LastFootOffset = Lowest - Bottom;
				Actual = FString::Printf(TEXT("lowest bone %.1f cm from the capsule bottom"), Lowest - Bottom);
				return FMath::Abs(Lowest - Bottom) <= Tolerance;
			});
			// Hit until it faints, never after (a hit on a fainted body is a correct refusal, not what this step tests).
			TargetHitsSent = 0;
			for (int32 Hit = 0; Hit < S.TargetDamageMaxHits; ++Hit)
			{
				Runner.AddTask(TaskDo([this, Power = S.TargetDamagePower]()
				{
					if (TargetCreature.IsValid() && !UPTCombatLibrary::IsDead(TargetCreature.Get()) && GetController())
					{
						GetController()->ConsoleCommand(FString::Printf(TEXT("PTDamageTarget %.0f Normal"), Power), /*bWriteToLog*/ false);
						++TargetHitsSent;
					}
				}));
				Runner.AddTask(TaskWait(S.TargetCommandGap));
			}
			Runner.AddCheck(TEXT("it takes more than one hit to faint"), TEXT(">= 2 hits"), [this](FString& Actual)
			{
				Actual = FString::Printf(TEXT("%d hits"), TargetHitsSent);
				return TargetHitsSent >= 2;
			});
			Runner.AddCheck(TEXT("the creature fainted (State.Dead reached this client)"), TEXT("fainted"), [this](FString& Actual)
			{
				const bool bDead = TargetCreature.IsValid() && UPTCombatLibrary::IsDead(TargetCreature.Get());
				Actual = !TargetCreature.IsValid() ? TEXT("gone already") : bDead ? TEXT("fainted") : TEXT("alive");
				return bDead;
			});
			Runner.AddCheck(TEXT("the fainted creature's Vitality dimmed"), TEXT("< 0.1"), [this](FString& Actual)
			{
				const UPTCreatureVisualComponent* Visual = TargetCreature.IsValid() ? TargetCreature->GetVisual() : nullptr;
				Actual = Visual ? FString::Printf(TEXT("%.2f"), Visual->GetVitality()) : TEXT("no creature");
				return Visual && Visual->GetVitality() < 0.1f;
			});
			// A fainted body can't be selected: the server refuses it (Invalid, counted on the server).
			Runner.AddTask(TaskDo([this]()
			{
				if (TargetCreature.IsValid() && GetController())
				{
					GetController()->SendSelectTarget(TargetCreature.Get());
				}
			}));
			Runner.AddTask(TaskWait(S.TargetDespawnWait));
			Runner.AddFinalCheck(TEXT("the fainted body is removed"), TEXT("gone"), [this](FString& Actual)
			{
				Actual = TargetCreature.IsValid() ? TEXT("still here") : TEXT("gone");
				return !TargetCreature.IsValid();
			});
			Runner.AddFinalCheck(TEXT("the selection left the fainted body"), TEXT("none, or a living target"), [this](FString& Actual)
			{
				const AActor* Selected = GetController() ? GetController()->GetTargetSelection()->GetSelected() : nullptr;
				Actual = Selected ? FString::Printf(TEXT("%s (%s)"), *GetNameSafe(Selected), UPTCombatLibrary::IsDead(Selected) ? TEXT("fainted") : TEXT("alive")) : TEXT("none");
				return !Selected || !UPTCombatLibrary::IsDead(Selected);
			});
		}
		else
		{
			auto FaintedNearBot1 = [this, State, Species = S.TargetSpawnSpecies, Radius = S.TargetSearchRadius]()
			{
				const APTPlayerState* Bot1 = State(1);
				const APawn* Bot1Pawn = Bot1 ? Bot1->GetPawn() : nullptr;
				for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Bot1Pawn && It; ++It)
				{
					if (It->GetSpeciesId() == Species && UPTCombatLibrary::IsDead(*It)
						&& FVector::Dist2D(It->GetActorLocation(), Bot1Pawn->GetActorLocation()) < Radius)
					{
						return true;
					}
				}
				return false;
			};
			Runner.AddTask(TaskWaitUntil([this, FaintedNearBot1]() { return StepFlags[0] = FaintedNearBot1(); }, S.TargetCommandGap * (S.TargetDamageMaxHits + 4)));
			Runner.AddCheck(TEXT("sees bot 1's creature faint"), TEXT("a fainted creature near bot 1"), [this](FString& Actual)
			{
				Actual = StepFlags[0] ? TEXT("seen fainted") : TEXT("never seen fainted");
				return StepFlags[0];
			});
			Runner.AddFinalCheck(TEXT("bot 1's selection never reaches this client (only its own controller is here)"), TEXT("1 player controller"), [this](FString& Actual)
			{
				int32 Controllers = 0;
				for (TActorIterator<APTPlayerController> It(GetWorld()); It; ++It)
				{
					++Controllers;
				}
				Actual = FString::Printf(TEXT("%d player controller(s)"), Controllers);
				return Controllers == 1;
			});
		}
		break;
	}

	case EStep::Partner:
	{
		// M2 S5 (Vol. 2 ch. 6): release, follow, recall with write-back, faint, the next creature, heal.
		auto OwnPartner = [this]() -> APTCreatureCharacter*
		{
			const APTPlayerController* Controller = GetController();
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Controller && It; ++It)
			{
				if (It->IsPartner() && It->GetOwner() == Controller)
				{
					return *It;
				}
			}
			return nullptr;
		};
		auto Toggle = ActionOf(&UPTInputConfig::TogglePartner);
		if (BotIndex == 1)
		{
			const float Side = Home.Y <= 0.f ? -1.f : 1.f;
			const FVector WalkPoint = Home + FVector(0.f, Side * S.PartnerWalkDistance, 0.f);
			const float FollowLimit = GetDefault<UPTCreatureSettings>()->FollowStartDistance + S.PartnerFollowMargin;

			Runner.AddTask(TaskPress(Toggle));
			Runner.AddTask(TaskWaitUntil([OwnPartner]() { return OwnPartner() != nullptr; }, 6.f));
			Runner.AddTask(TaskDo([this, OwnPartner]() { StepFlags[0] = OwnPartner() != nullptr; }));
			Runner.AddTask(TaskWalkTo([WalkPoint]() { return WalkPoint; }));
			Runner.AddTask(TaskWait(S.PartnerSettleSeconds));
			Runner.AddTask(TaskDo([this, OwnPartner]()
			{
				const APTCreatureCharacter* Partner = OwnPartner();
				const APTTrainerCharacter* Body = GetOwnBody();
				PartnerDistance = Partner && Body ? FVector::Dist2D(Partner->GetActorLocation(), Body->GetActorLocation()) : -1.f;
			}));
			// M2 S8: the player commands the active creature's emotes (the emote wheel's creature page sends this).
			Runner.AddTask(TaskDo([this]()
			{
				StepFlags[5] = false;
				if (APTPlayerController* Controller = GetController())
				{
					Controller->RequestEmote(EPTEmoteBody::Creature, 0);
				}
			}));
			Runner.AddTask(TaskWaitUntil([this, OwnPartner]()
			{
				const APTCreatureCharacter* Partner = OwnPartner();
				StepFlags[5] |= Partner && Partner->GetEmote() && Partner->GetEmote()->IsEmoting();
				return StepFlags[5];
			}, 2.f));
			Runner.AddTask(TaskWalkTo([this]() { return Home; }));
			Runner.AddTask(TaskPress(Toggle)); // recall
			Runner.AddTask(TaskWaitUntil([OwnPartner]() { return OwnPartner() == nullptr; }, 6.f));
			Runner.AddTask(TaskDo([this, OwnPartner]() { StepFlags[1] = OwnPartner() == nullptr; }));
			Runner.AddTask(TaskWait(S.PartnerCommandGap));
			Runner.AddTask(TaskPress(Toggle)); // release again
			Runner.AddTask(TaskWaitUntil([OwnPartner]() { return OwnPartner() != nullptr; }, 6.f));
			for (int32 Hit = 0; Hit < S.PartnerDamageMaxHits; ++Hit)
			{
				Runner.AddTask(TaskDo([this, OwnPartner, Power = S.PartnerDamagePower]()
				{
					const APTCreatureCharacter* Partner = OwnPartner();
					if (Partner && !UPTCombatLibrary::IsDead(Partner) && GetController())
					{
						GetController()->ConsoleCommand(FString::Printf(TEXT("PTDamagePartner %.0f Normal"), Power), /*bWriteToLog*/ false);
					}
					StepFlags[2] |= Partner && UPTCombatLibrary::IsDead(Partner);
				}));
				Runner.AddTask(TaskWait(0.4f));
			}
			// The fainted partner goes back to its ball by itself (PartnerFaintRecallDelay).
			Runner.AddTask(TaskWaitUntil([this, OwnPartner]() { const APTCreatureCharacter* P = OwnPartner(); StepFlags[2] |= P && UPTCombatLibrary::IsDead(P); return P == nullptr; }, 6.f));
			Runner.AddTask(TaskDo([this, OwnPartner]() { StepFlags[3] = OwnPartner() == nullptr; }));
			Runner.AddTask(TaskWait(S.PartnerCommandGap));
			Runner.AddTask(TaskPress(Toggle)); // the next conscious record comes out
			Runner.AddTask(TaskWaitUntil([OwnPartner]() { return OwnPartner() != nullptr; }, 6.f));
			Runner.AddTask(TaskDo([this, OwnPartner]() { StepFlags[4] = OwnPartner() != nullptr && !UPTCombatLibrary::IsDead(OwnPartner()); }));
			Runner.AddTask(TaskWait(S.PartnerCommandGap));
			Runner.AddTask(TaskPress(Toggle)); // recall
			Runner.AddTask(TaskWaitUntil([OwnPartner]() { return OwnPartner() == nullptr; }, 6.f));
			// Hotfix 2026-10-05: the heal service heals the trainer too.
			auto TrainerHurt = [this]()
			{
				const APTPlayerController* Controller = GetController();
				const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
				const UAbilitySystemComponent* ASC = PS ? PS->GetAbilitySystemComponent() : nullptr;
				return ASC && ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) < ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute());
			};
			bTrainerHurt = bTrainerHealed = false;
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTDamageSelf %g Normal"), S.PartnerSelfDamage)));
			Runner.AddTask(TaskWaitUntil([this, TrainerHurt]() { bTrainerHurt = TrainerHurt(); return bTrainerHurt; }, 4.f));
			Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
			Runner.AddTask(TaskWaitUntil([this, TrainerHurt]() { bTrainerHealed = bTrainerHurt && !TrainerHurt(); return bTrainerHealed; }, 4.f));
			Runner.AddTask(TaskWait(S.PartnerCommandGap * 2.f));
			Runner.AddFinalCheck(TEXT("PTHealTeam heals the trainer too (hotfix)"), TEXT("hurt, then full HP"), [this](FString& Actual)
			{
				Actual = FString::Printf(TEXT("hurt %s, healed %s"), *YesNo(bTrainerHurt), *YesNo(bTrainerHealed));
				return bTrainerHurt && bTrainerHealed;
			});

			Runner.AddFinalCheck(TEXT("IA_TogglePartner releases a partner owned by bot 1"), TEXT("out"), [this](FString& Actual)
			{
				Actual = StepFlags[0] ? TEXT("out") : TEXT("never appeared");
				return StepFlags[0];
			});
			Runner.AddFinalCheck(TEXT("the partner follows (within FollowStartDistance + margin after the walk)"), FString::Printf(TEXT("<= %.0f cm"), FollowLimit), [this, FollowLimit](FString& Actual)
			{
				Actual = PartnerDistance < 0.f ? TEXT("no partner") : FString::Printf(TEXT("%.0f cm"), PartnerDistance);
				return PartnerDistance >= 0.f && PartnerDistance <= FollowLimit;
			});
			Runner.AddFinalCheck(TEXT("IA_TogglePartner recalls it (the body is gone)"), TEXT("gone"), [this](FString& Actual)
			{
				Actual = StepFlags[1] ? TEXT("gone") : TEXT("still out");
				return StepFlags[1];
			});
			Runner.AddFinalCheck(TEXT("bot 1's partner plays a commanded emote (S8)"), TEXT("emoting"), [this](FString& Actual)
			{
				Actual = StepFlags[5] ? TEXT("emoting") : TEXT("never emoted");
				return StepFlags[5];
			});
			Runner.AddFinalCheck(TEXT("the release and recall cues reach bot 1 (the ball, block 7)"), TEXT("release >= 2, recall >= 2"), [this](FString& Actual)
			{
				const APTTrainerCharacter* Body = GetOwnBody();
				const int32 Released = Body ? Body->GetBallFxCount(true) : 0;
				const int32 Recalled = Body ? Body->GetBallFxCount(false) : 0;
				Actual = FString::Printf(TEXT("release %d, recall %d"), Released, Recalled);
				return Released >= 2 && Recalled >= 2;
			});
			Runner.AddFinalCheck(TEXT("a knocked-out partner faints and goes back by itself"), TEXT("fainted, then gone"), [this](FString& Actual)
			{
				Actual = FString::Printf(TEXT("fainted %s, gone %s"), *YesNo(StepFlags[2]), *YesNo(StepFlags[3]));
				return StepFlags[2] && StepFlags[3];
			});
			Runner.AddFinalCheck(TEXT("the next conscious creature comes out"), TEXT("a living partner"), [this](FString& Actual)
			{
				Actual = StepFlags[4] ? TEXT("a living partner") : TEXT("none");
				return StepFlags[4];
			});
			Runner.AddFinalCheck(TEXT("PTHealTeam restores every record (owner only sees them)"), TEXT("every record HP > 0"), [this, State](FString& Actual)
			{
				const APTPlayerState* PS = State(1);
				const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
				const TArray<FPTCreatureInstance> Records = Team ? Team->GetRecords() : TArray<FPTCreatureInstance>();
				int32 Healthy = 0;
				for (const FPTCreatureInstance& Record : Records)
				{
					Healthy += Record.CurrentHP > 0.f ? 1 : 0;
				}
				Actual = FString::Printf(TEXT("%d of %d records with HP"), Healthy, Records.Num());
				return !Records.IsEmpty() && Healthy == Records.Num();
			});
		}
		else
		{
			// Everyone sees bot 1's partner (the body replicates), marked as a partner.
			Runner.AddTask(TaskWaitUntil([this, State]()
			{
				const APTPlayerState* Bot1 = State(1);
				const APawn* Bot1Body = Bot1 ? Bot1->GetPawn() : nullptr;
				for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Bot1Body && It; ++It)
				{
					if (It->IsPartner() && FVector::Dist2D(It->GetActorLocation(), Bot1Body->GetActorLocation()) < 1500.f)
					{
						return StepFlags[0] = true;
					}
				}
				return false;
			}, 20.f));
			Runner.AddCheck(TEXT("sees bot 1's partner (replicated, marked as a partner)"), TEXT("seen"), [this](FString& Actual)
			{
				Actual = StepFlags[0] ? TEXT("seen") : TEXT("never seen");
				return StepFlags[0];
			});
		}
		break;
	}

	case EStep::Moves:
	{
		// M2 S6 (ADR-016): Skills command the partner's moves on the selected target; MP, cooldown, no-target refusals.
		auto OwnPartner = [this]() -> APTCreatureCharacter*
		{
			const APTPlayerController* Controller = GetController();
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Controller && It; ++It)
			{
				if (It->IsPartner() && It->GetOwner() == Controller)
				{
					return *It;
				}
			}
			return nullptr;
		};
		auto HealthOf = [](const AActor* Actor) -> float
		{
			const IAbilitySystemInterface* Body = Cast<IAbilitySystemInterface>(Actor);
			const UAbilitySystemComponent* ASC = Body ? Body->GetAbilitySystemComponent() : nullptr;
			return ASC ? ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) : -1.f;
		};
		auto ManaOf = [](const AActor* Actor) -> float
		{
			const IAbilitySystemInterface* Body = Cast<IAbilitySystemInterface>(Actor);
			const UAbilitySystemComponent* ASC = Body ? Body->GetAbilitySystemComponent() : nullptr;
			return ASC ? ASC->GetNumericAttribute(UPTManaSet::GetManaAttribute()) : -1.f;
		};
		auto Skill = [this](int32 Index)
		{
			return [this, Index]() -> const UInputAction*
			{
				const APTPlayerController* Controller = GetController();
				const UPTInputConfig* Config = Controller ? Controller->GetInputConfig() : nullptr;
				return Config && Config->Skills.IsValidIndex(Index) ? Config->Skills[Index].Get() : nullptr;
			};
		};
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::TogglePartner)));
			Runner.AddTask(TaskWaitUntil([OwnPartner]() { return OwnPartner() != nullptr; }, 6.f));
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d"), S.TargetSpawnSpecies))); // a normal wild one is Passive (ADR-019): no fight unless hit
			Runner.AddTask(TaskWait(S.MovesCommandGap * 2.f));
			Runner.AddTask(TaskDo([this, Species = S.TargetSpawnSpecies, Radius = S.TargetSearchRadius, HealthOf]()
			{
				const APawn* Pawn = GetController() ? GetController()->GetPawn() : nullptr;
				float Best = FMath::Square(Radius);
				for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Pawn && It; ++It)
				{
					const float Dist = FVector::DistSquared2D(It->GetActorLocation(), Pawn->GetActorLocation());
					if (!It->IsPartner() && It->GetSpeciesId() == Species && !UPTCombatLibrary::IsDead(*It) && Dist < Best)
					{
						MovesTarget = *It;
						Best = Dist;
					}
				}
				if (MovesTarget.IsValid())
				{
					MovesTargetHealth = HealthOf(MovesTarget.Get());
					GetController()->GetTargetSelection()->RequestSelect(MovesTarget.Get());
				}
			}));
			Runner.AddTask(TaskWait(S.MovesCommandGap));
			// Skill 1 (a melee move): the partner walks in and hits. Accuracy may miss: press again, after its cooldown.
			for (int32 Try = 0; Try < S.MovesMaxTries; ++Try)
			{
				Runner.AddTask(TaskDo([this, HealthOf, Press = Skill(0)]()
				{
					if (MovesTarget.IsValid() && HealthOf(MovesTarget.Get()) >= MovesTargetHealth)
					{
						InjectAction(Press(), FVector(1.f, 0.f, 0.f));
					}
				}));
				Runner.AddTask(TaskWaitUntil([this, HealthOf]() { return MovesTarget.IsValid() && HealthOf(MovesTarget.Get()) < MovesTargetHealth; }, S.MovesTryGap));
			}
			Runner.AddTask(TaskDo([this, HealthOf, OwnPartner]()
			{
				StepFlags[0] = MovesTarget.IsValid() && HealthOf(MovesTarget.Get()) < MovesTargetHealth;
				FacingAngles[0] = FacingAngle(OwnPartner(), MovesTarget.Get()); // it hit: where does it look?
			}));
			// The hit made it fight back (M2 S7, checked on the server): clean it up at once, so the partner stays up.
			AddFinishOffTasks([this]() { return MovesTarget.Get(); });
			Runner.AddFinalCheck(TEXT("the partner faces its target when it hits (hotfix)"), FString::Printf(TEXT("<= %.0f deg"), S.FacingMaxAngle), [this, Max = S.FacingMaxAngle](FString& Actual)
			{
				Actual = FString::Printf(TEXT("%.0f deg"), FacingAngles[0]);
				return FacingAngles[0] >= 0.f && FacingAngles[0] <= Max;
			});
			// Skill 2 (a ranged move with an MP cost) on a second calm creature, then again at once: refused (cooldown).
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d"), S.TargetSpawnSpecies)));
			Runner.AddTask(TaskWait(S.MovesCommandGap * 2.f));
			Runner.AddTask(TaskDo([this, Species = S.TargetSpawnSpecies, Radius = S.TargetSearchRadius]()
			{
				MovesSecondTarget = FindNearestWild(Species, Radius);
				if (MovesSecondTarget.IsValid())
				{
					GetController()->GetTargetSelection()->RequestSelect(MovesSecondTarget.Get());
				}
			}));
			Runner.AddTask(TaskWait(S.MovesCommandGap));
			Runner.AddTask(TaskDo([this, OwnPartner, ManaOf]() { MovesManaBefore = ManaOf(OwnPartner()); }));
			Runner.AddTask(TaskPress(Skill(1)));
			Runner.AddTask(TaskWait(S.MovesCommandGap));
			Runner.AddTask(TaskPress(Skill(1)));
			Runner.AddTask(TaskWait(S.MovesCommandGap));
			Runner.AddTask(TaskDo([this, OwnPartner, ManaOf]() { MovesManaAfter = ManaOf(OwnPartner()); }));
			AddFinishOffTasks([this]() { return MovesSecondTarget.Get(); });
			// No target: Skill 1 is refused.
			Runner.AddTask(TaskDo([this]() { GetController()->SendSelectTarget(nullptr); }));
			Runner.AddTask(TaskWait(S.MovesCommandGap));
			Runner.AddTask(TaskPress(Skill(0)));
			Runner.AddTask(TaskWait(S.MovesCommandGap));
			AddRecallIfOutTasks();
			Runner.AddTask(TaskWaitUntil([OwnPartner]() { return OwnPartner() == nullptr; }, 6.f));

			Runner.AddFinalCheck(TEXT("Skill 1: the partner's melee move hurts the selected target"), TEXT("target HP dropped"), [this, HealthOf](FString& Actual)
			{
				Actual = !MovesTarget.IsValid() ? TEXT("no target found")
					: FString::Printf(TEXT("%.0f -> %.0f"), MovesTargetHealth, HealthOf(MovesTarget.Get()));
				return StepFlags[0];
			});
			Runner.AddFinalCheck(TEXT("Skill 2: the move costs its MP"), TEXT("MP dropped"), [this](FString& Actual)
			{
				Actual = FString::Printf(TEXT("%.0f -> %.0f"), MovesManaBefore, MovesManaAfter);
				return MovesManaBefore >= 0.f && MovesManaAfter >= 0.f && MovesManaAfter < MovesManaBefore;
			});
		}
		else
		{
			Runner.AddTask(TaskWaitUntil([this, State, HealthOf, Species = S.TargetSpawnSpecies]()
			{
				const APTPlayerState* Bot1 = State(1);
				const APawn* Bot1Body = Bot1 ? Bot1->GetPawn() : nullptr;
				for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Bot1Body && It; ++It)
				{
					const IAbilitySystemInterface* Body = *It;
					const UAbilitySystemComponent* ASC = Body->GetAbilitySystemComponent();
					if (!It->IsPartner() && It->GetSpeciesId() == Species && ASC
						&& FVector::Dist2D(It->GetActorLocation(), Bot1Body->GetActorLocation()) < 1500.f
						&& ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) < ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()))
					{
						return StepFlags[0] = true;
					}
				}
				return false;
			}, S.MovesTryGap * (S.MovesMaxTries + 2)));
			Runner.AddCheck(TEXT("sees bot 1's partner hurt the wild creature (its HP replicated)"), TEXT("HP below max"), [this](FString& Actual)
			{
				Actual = StepFlags[0] ? TEXT("HP below max") : TEXT("never hurt");
				return StepFlags[0];
			});
		}
		break;
	}

	case EStep::Wild:
	{
		// M2 S7 (Vol. 2 ch. 8): an Aggressive creature goes for the partner, never the covered trainer; then the leash.
		auto OwnPartner = [this]() -> APTCreatureCharacter*
		{
			const APTPlayerController* Controller = GetController();
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Controller && It; ++It)
			{
				if (It->IsPartner() && It->GetOwner() == Controller)
				{
					return *It;
				}
			}
			return nullptr;
		};
		auto HealthOf = [](const AActor* Actor) -> float
		{
			const IAbilitySystemInterface* Body = Cast<IAbilitySystemInterface>(Actor);
			const UAbilitySystemComponent* ASC = Body ? Body->GetAbilitySystemComponent() : nullptr;
			return ASC ? ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) : -1.f;
		};
		auto IsHealed = [](const AActor* Actor)
		{
			const IAbilitySystemInterface* Body = Cast<IAbilitySystemInterface>(Actor);
			const UAbilitySystemComponent* ASC = Body ? Body->GetAbilitySystemComponent() : nullptr;
			return ASC && ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) >= ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute());
		};
		if (BotIndex == 1)
		{
			WildCreature.Reset();
			// The fight happens at bot 1's start, the other bots wait in a far corner (beyond any AggroRadius).
			// The evasion buff keeps bot 1 alive while it runs (the leash must end the chase, not the trainer's death).
			Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
			Runner.AddTask(TaskWait(S.MovesCommandGap));
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTBuff Evasion %g %g"), S.WildEvasionMultiplier, S.WildEvasionSeconds)));
			Runner.AddTask(TaskWait(S.WildClearSeconds));
			Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::TogglePartner)));
			// Its attributes replicate a moment after the body: the baseline waits for a real HP.
			Runner.AddTask(TaskWaitUntil([OwnPartner, HealthOf]() { return HealthOf(OwnPartner()) > 0.f; }, 6.f));
			Runner.AddTask(TaskDo([this, OwnPartner, HealthOf]()
			{
				WildPartnerHealth = HealthOf(OwnPartner());
				WildTrainerHealth = HealthOf(GetOwnBody());
			}));
			// The hostility hotfix (2026-10-03): a Passive creature picked on purpose fights back at once, the partner first.
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d 1"), S.WildSpecies)));
			Runner.AddTask(TaskWaitUntil([this, Species = S.WildSpecies, Radius = S.TargetSearchRadius]()
			{
				WildCreature = FindNearestWild(Species, Radius);
				return WildCreature.IsValid();
			}, 6.f));
			Runner.AddTask(TaskDo([this]()
			{
				if (WildCreature.IsValid())
				{
					GetController()->GetTargetSelection()->RequestSelect(WildCreature.Get(), /*bProvoke*/ true);
				}
			}));
			Runner.AddTask(TaskWaitUntil([this, OwnPartner, HealthOf]()
			{
				const APTCreatureCharacter* Partner = OwnPartner();
				StepFlags[5] = Partner && HealthOf(Partner) < WildPartnerHealth && HealthOf(GetOwnBody()) >= WildTrainerHealth;
				return StepFlags[5];
			}, S.WildHitTimeout));
			AddFinishOffTasks([this]() { return WildCreature.Get(); });
			Runner.AddTask(TaskWaitUntil([this]() { return !WildCreature.IsValid(); }, 12.f));
			Runner.AddTask(TaskDo([this, OwnPartner, HealthOf]()
			{
				WildPartnerHealth = HealthOf(OwnPartner());
				WildTrainerHealth = HealthOf(GetOwnBody());
			}));
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d 1 1"), S.WildSpecies))); // a Leader: Aggressive (ADR-019)
			// The Aggressive creature attacks: the partner's HP drops, the trainer's never does while it is covered.
			Runner.AddTask(TaskWaitUntil([this, OwnPartner, HealthOf, Species = S.WildSpecies, Radius = S.TargetSearchRadius]()
			{
				const APTCreatureCharacter* Partner = OwnPartner();
				const bool bCovered = Partner && !UPTCombatLibrary::IsDead(Partner);
				StepFlags[1] |= bCovered && HealthOf(GetOwnBody()) < WildTrainerHealth;
				StepFlags[0] = Partner && HealthOf(Partner) < WildPartnerHealth;
				if (StepFlags[0])
				{
					FacingAngles[1] = FacingAngle(FindNearestWild(Species, Radius), Partner); // it hit: where does it look?
				}
				return StepFlags[0];
			}, S.WildHitTimeout));
			// Hurt it once with world damage (never provokes), so "healed at home" means something.
			Runner.AddTask(TaskDo([this, Species = S.WildSpecies, Radius = S.TargetSearchRadius]()
			{
				WildCreature = FindNearestWild(Species, Radius);
				if (WildCreature.IsValid())
				{
					WildFoundAt = WildCreature->GetActorLocation();
					GetController()->GetTargetSelection()->RequestSelect(WildCreature.Get());
				}
			}));
			Runner.AddTask(TaskWait(S.TargetCommandGap));
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTDamageTarget %.0f Normal"), S.WildHurtPower)));
			Runner.AddTask(TaskWaitUntil([this, IsHealed]()
			{
				StepFlags[3] = WildCreature.IsValid() && !IsHealed(WildCreature.Get());
				return StepFlags[3];
			}, 3.f));
			AddRecallIfOutTasks(); // the trainer is uncovered now
			// Let it pick the uncovered trainer (the evasion buff keeps bot 1 up), then run out of its leash.
			Runner.AddTask(TaskWait(S.WildChaseSeconds));
			// Watched in parallel with the run: it follows bot 1 away from where it was found.
			Runner.AddCheck(TEXT("the creature chases bot 1 away from its place"), FString::Printf(TEXT("> %.0f cm away"), S.WildChaseDistance), [this, Distance = S.WildChaseDistance](FString& Actual)
			{
				const float Away = WildCreature.IsValid() ? FVector::Dist2D(WildCreature->GetActorLocation(), WildFoundAt) : 0.f;
				Actual = FString::Printf(TEXT("%.0f cm away"), Away);
				StepFlags[4] = StepFlags[4] || Away > Distance;
				return StepFlags[4];
			});
			// Run out of its leash; it gives up, goes home and heals (the server checks its brain, this bot sees the HP).
			Runner.AddTask(TaskWalkTo([Point = S.WildEscapePoint]() { return Point; }));
			Runner.AddTask(TaskWaitUntil([this, IsHealed, BackDistance = S.WildBackDistance]()
			{
				StepFlags[2] = StepFlags[3] && StepFlags[4] && WildCreature.IsValid() && !UPTCombatLibrary::IsDead(WildCreature.Get())
					&& FVector::Dist2D(WildCreature->GetActorLocation(), WildFoundAt) < BackDistance && IsHealed(WildCreature.Get());
				return StepFlags[2];
			}, S.WildReturnTimeout));
			// Hotfix 2026-10-05: it gave up and went home, so bot 1's selection of it was dropped (the leash, or the range).
			Runner.AddTask(TaskDo([this]() { bSelectionDropped = GetController() && GetController()->GetTargetSelection()->GetSelected() == nullptr; }));
			// Come back inside the selection range and select it again (the cleanup below does), so later steps aren't hunted.
			Runner.AddTask(TaskWalkTo([this, Escape = S.WildEscapePoint, Distance = S.WildFinishDistance]()
			{
				return WildFoundAt + (Escape - WildFoundAt).GetSafeNormal2D() * Distance;
			}));
			AddFinishOffTasks([this]() { return WildCreature.Get(); });
			Runner.AddTask(TaskWalkTo([this]() { return Home; }));

			Runner.AddFinalCheck(TEXT("a Passive creature picked on purpose attacks the partner at once, not the covered trainer"), TEXT("partner HP dropped"), [this](FString& Actual)
			{
				Actual = StepFlags[5] ? TEXT("partner HP dropped") : TEXT("never answered");
				return StepFlags[5];
			});
			Runner.AddFinalCheck(TEXT("the Aggressive creature attacks the partner"), TEXT("partner HP dropped"), [this](FString& Actual)
			{
				Actual = StepFlags[0] ? TEXT("partner HP dropped") : TEXT("never hit");
				return StepFlags[0];
			});
			Runner.AddFinalCheck(TEXT("the covered trainer is never hit (combate.md 8)"), TEXT("trainer HP unchanged while covered"), [this](FString& Actual)
			{
				Actual = StepFlags[1] ? TEXT("the trainer was hit while covered") : TEXT("unchanged");
				return !StepFlags[1];
			});
			Runner.AddFinalCheck(TEXT("out of the leash, the hurt creature is back at its place, healed (seen on this client)"), TEXT("alive at full HP"), [this](FString& Actual)
			{
				Actual = !StepFlags[3] ? TEXT("never hurt first") : !StepFlags[4] ? TEXT("never chased") : StepFlags[2] ? TEXT("alive at full HP") : TEXT("not back and healed");
				return StepFlags[2];
			});
			Runner.AddFinalCheck(TEXT("the wild creature faces the partner when it hits (hotfix)"), FString::Printf(TEXT("<= %.0f deg"), S.FacingMaxAngle), [this, Max = S.FacingMaxAngle](FString& Actual)
			{
				Actual = FString::Printf(TEXT("%.0f deg"), FacingAngles[1]);
				return FacingAngles[1] >= 0.f && FacingAngles[1] <= Max;
			});
			Runner.AddFinalCheck(TEXT("when it gives up and goes home, bot 1's selection is dropped; back in range it selects again (hotfix)"), TEXT("dropped, then selected and cleaned up"), [this](FString& Actual)
			{
				const bool bDone = !WildCreature.IsValid() || UPTCombatLibrary::IsDead(WildCreature.Get());
				Actual = FString::Printf(TEXT("dropped %s, cleaned up %s"), *YesNo(bSelectionDropped), *YesNo(bDone));
				return bSelectionDropped && bDone;
			});
			Runner.AddFinalCheck(TEXT("the creature is cleaned up at the end"), TEXT("fainted or gone"), [this](FString& Actual)
			{
				const bool bDone = !WildCreature.IsValid() || UPTCombatLibrary::IsDead(WildCreature.Get());
				Actual = bDone ? TEXT("fainted or gone") : TEXT("still up");
				return bDone;
			});
		}
		else
		{
			// Bots 2 and 3 wait far away (no wild creature may pick them), and see bot 1's partner hurt (replicated HP).
			Runner.AddTask(TaskWalkTo([this, Point = S.WildBystanderPoint]() { return Point + FVector(0.f, BotIndex == 2 ? -150.f : 150.f, 0.f); }));
			// One poll for both facts: bot 1's partner hurt (the only partner out in this step; its HP replicates to
			// everyone), and then the creature fainted (bot 1 cleaned it up), which sends this bot home.
			Runner.AddTask(TaskWaitUntil([this, Species = S.WildSpecies]()
			{
				for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It; ++It)
				{
					const UAbilitySystemComponent* ASC = It->GetAbilitySystemComponent();
					if (It->IsPartner() && ASC && ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) < ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()))
					{
						StepFlags[0] = true;
					}
					if (!It->IsPartner() && It->GetSpeciesId() == Species && UPTCombatLibrary::IsDead(*It))
					{
						StepFlags[1] = true;
					}
				}
				return StepFlags[1];
			}, S.WildReturnTimeout + S.WildHitTimeout + S.WildClearSeconds + 20.f));
			Runner.AddCheck(TEXT("sees bot 1's partner hurt by the wild creature"), TEXT("HP below max"), [this](FString& Actual)
			{
				Actual = StepFlags[0] ? TEXT("HP below max") : TEXT("never hurt");
				return StepFlags[0];
			});
			Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		}
		break;
	}

	case EStep::Items:
	{
		// M3 (ADR-021, itens.md): items and money reach their owner only; a move is validated by the server; a refused
		// move changes nothing and comes back as an honest "no".
		auto OwnInventory = [this]() -> const UPTInventoryComponent*
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			return PS ? PS->GetInventory() : nullptr;
		};
		auto OwnBalance = [this]() -> int64
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			return PS && PS->GetWallet() ? PS->GetWallet()->GetBalance() : -1;
		};
		auto FirstOf = [OwnInventory](int32 ItemId, EPTContainerKind Kind) -> const FPTItemInstance*
		{
			const UPTInventoryComponent* Inventory = OwnInventory();
			return Inventory ? Inventory->GetItems().FindByPredicate([ItemId, Kind](const FPTItemInstance& Item) { return Item.ItemId == ItemId && Item.Location.Kind == Kind; }) : nullptr;
		};
		if (BotIndex == 1)
		{
			ItemRefusals = 0;
			if (APTPlayerController* Controller = GetController(); Controller && !ItemResultHandle.IsValid())
			{
				ItemResultHandle = Controller->OnItemResult.AddWeakLambda(this, [this](EPTItemResult Result) { ItemRefusals += Result == EPTItemResult::NestingNotAllowed ? 1 : 0; });
			}
			// Since M4 the earlier steps' defeats drop items and money for bot 1: start from an empty bag and the balance it has.
			Runner.AddTask(TaskExec(TEXT("PTClearItems")));
			Runner.AddTask(TaskWaitUntil([OwnInventory]() { return OwnInventory() && OwnInventory()->GetItems().IsEmpty(); }, 4.f));
			Runner.AddTask(TaskDo([this, OwnBalance]() { ItemsMoneyBefore = OwnBalance(); }));
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d %d"), S.ItemsStackItem, S.ItemsStackCount)));
			Runner.AddTask(TaskWaitUntil([this, OwnInventory, Item = S.ItemsStackItem, Count = S.ItemsStackCount]()
			{
				StepFlags[0] = OwnInventory() && OwnInventory()->CountOf(Item) == Count;
				return StepFlags[0];
			}, 6.f));
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveMoney %lld"), S.ItemsMoney)));
			Runner.AddTask(TaskWaitUntil([this, OwnBalance, Money = S.ItemsMoney]() { StepFlags[1] = OwnBalance() == ItemsMoneyBefore + Money; return StepFlags[1]; }, 6.f));
			Runner.AddTask(TaskExec(TEXT("PTGiveMoney -5"))); // refused: counted as Invalid by the server, the balance stays
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 1"), S.ItemsBackpackItem)));
			Runner.AddTask(TaskWaitUntil([FirstOf, Item = S.ItemsBackpackItem]() { return FirstOf(Item, EPTContainerKind::Bag) != nullptr; }, 6.f));
			// A stack from the bag into the backpack.
			Runner.AddTask(TaskDo([this, FirstOf, Stack = S.ItemsStackItem, Backpack = S.ItemsBackpackItem]()
			{
				const FPTItemInstance* Item = FirstOf(Stack, EPTContainerKind::Bag);
				const FPTItemInstance* Pack = FirstOf(Backpack, EPTContainerKind::Bag);
				if (Item && Pack && GetController())
				{
					GetController()->RequestMoveItem(Item->InstanceId, FPTItemLocation(EPTContainerKind::Backpack, INDEX_NONE, Pack->InstanceId));
				}
			}));
			Runner.AddTask(TaskWaitUntil([this, FirstOf, Stack = S.ItemsStackItem]() { StepFlags[2] = FirstOf(Stack, EPTContainerKind::Backpack) != nullptr; return StepFlags[2]; }, 6.f));
			// The backpack into itself: an honest "no" (no nesting), nothing changes.
			Runner.AddTask(TaskDo([this, FirstOf, Backpack = S.ItemsBackpackItem]()
			{
				if (const FPTItemInstance* Pack = FirstOf(Backpack, EPTContainerKind::Bag); Pack && GetController())
				{
					GetController()->RequestMoveItem(Pack->InstanceId, FPTItemLocation(EPTContainerKind::Backpack, INDEX_NONE, Pack->InstanceId));
				}
			}));
			Runner.AddTask(TaskWaitUntil([this]() { return ItemRefusals > 0; }, 6.f));
			// Net.Action.DiscardItem (2026-10-14): one unit of the stack thrown away is gone, the rest stays.
			Runner.AddTask(TaskDo([this, FirstOf, Stack = S.ItemsStackItem]()
			{
				if (const FPTItemInstance* Units = FirstOf(Stack, EPTContainerKind::Backpack); Units && GetController())
				{
					GetController()->RequestDiscardItem(Units->InstanceId, 1);
				}
			}));
			Runner.AddTask(TaskWaitUntil([this, OwnInventory, Stack = S.ItemsStackItem, Count = S.ItemsStackCount]()
			{
				StepFlags[3] = OwnInventory() && OwnInventory()->CountOf(Stack) == Count - 1;
				return StepFlags[3];
			}, 6.f));

			Runner.AddFinalCheck(TEXT("PTGiveItem: the items reach their owner"), FString::Printf(TEXT("%d units"), S.ItemsStackCount), [this, OwnInventory, Item = S.ItemsStackItem](FString& Actual)
			{
				Actual = FString::Printf(TEXT("%d units"), OwnInventory() ? OwnInventory()->CountOf(Item) : -1);
				return StepFlags[0];
			});
			Runner.AddFinalCheck(TEXT("PTGiveMoney: the wallet grows by the amount; a negative amount changes nothing"), FString::Printf(TEXT("+%lld"), S.ItemsMoney), [this, OwnBalance, Money = S.ItemsMoney](FString& Actual)
			{
				Actual = FString::Printf(TEXT("+%lld"), OwnBalance() - ItemsMoneyBefore);
				return OwnBalance() == ItemsMoneyBefore + Money;
			});
			Runner.AddFinalCheck(TEXT("a stack moves from the bag into the backpack"), TEXT("in the backpack"), [this](FString& Actual)
			{
				Actual = StepFlags[2] ? TEXT("in the backpack") : TEXT("still in the bag");
				return StepFlags[2];
			});
			Runner.AddFinalCheck(TEXT("a backpack into itself is refused as an honest no, and nothing changes"), TEXT("refused, invariants ok"), [this, OwnInventory, FirstOf, Backpack = S.ItemsBackpackItem, Stack = S.ItemsStackItem, Count = S.ItemsStackCount](FString& Actual)
			{
				const UPTInventoryComponent* Inventory = OwnInventory();
				FString Why;
				const bool bOk = Inventory && ItemRefusals > 0 && FirstOf(Backpack, EPTContainerKind::Bag) && Inventory->CountOf(Stack) == Count - 1
					&& PTInventory::CheckInvariants(Inventory->GetItems(), Inventory->MakeRules(), &Why);
				Actual = bOk ? TEXT("refused, invariants ok") : FString::Printf(TEXT("refusals %d, %s"), ItemRefusals, *Why);
				return bOk;
			});
			Runner.AddFinalCheck(TEXT("a unit thrown away (Net.Action.DiscardItem) is gone and the rest stays"), FString::Printf(TEXT("%d units"), S.ItemsStackCount - 1),
				[this, OwnInventory, Stack = S.ItemsStackItem](FString& Actual)
			{
				Actual = FString::Printf(TEXT("%d units"), OwnInventory() ? OwnInventory()->CountOf(Stack) : -1);
				return StepFlags[3];
			});
		}
		else
		{
			// Private data: bots 2 and 3 never receive bot 1's items or balance (owner only).
			Runner.AddTask(TaskWait(S.ItemsBystanderSeconds));
			Runner.AddFinalCheck(TEXT("bot 1's items and money never reach this client (owner only)"), TEXT("0 items, 0 money"), [State](FString& Actual)
			{
				const APTPlayerState* PS = State(1);
				const int32 Items = PS && PS->GetInventory() ? PS->GetInventory()->GetItems().Num() : 0;
				const int64 Money = PS && PS->GetWallet() ? PS->GetWallet()->GetBalance() : 0;
				Actual = FString::Printf(TEXT("%d items, %lld money"), Items, Money);
				return Items == 0 && Money == 0;
			});
		}
		break;
	}

	case EStep::ItemsFlow:
	{
		// M3 end to end: a reward bigger than the bag -> the rest waits in a system mail (F4) -> a claim with a full bag is
		// an honest no -> the depot (only at its point) makes room -> the claim empties the mail -> far from the point the
		// depot is closed again. Nothing is lost on the way.
		if (BotIndex != 1)
		{
			break;
		}
		auto OwnInventory = [this]() -> const UPTInventoryComponent*
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			return PS ? PS->GetInventory() : nullptr;
		};
		auto CountIn = [OwnInventory](EPTContainerKind Kind)
		{
			int32 Count = 0;
			for (const FPTItemInstance& Item : OwnInventory() ? OwnInventory()->GetItems() : TArray<FPTItemInstance>())
			{
				Count += Item.Location.Kind == Kind ? 1 : 0;
			}
			return Count;
		};
		auto FirstIn = [OwnInventory](int32 ItemId, EPTContainerKind Kind) -> FGuid
		{
			const UPTInventoryComponent* Inventory = OwnInventory();
			const FPTItemInstance* Item = Inventory ? Inventory->GetItems().FindByPredicate([ItemId, Kind](const FPTItemInstance& I) { return I.ItemId == ItemId && I.Location.Kind == Kind; }) : nullptr;
			return Item ? Item->InstanceId : FGuid();
		};
		auto ClaimFirstMail = [this, OwnInventory]()
		{
			if (const UPTInventoryComponent* Inventory = OwnInventory(); Inventory && !Inventory->GetMails().IsEmpty() && GetController())
			{
				GetController()->RequestClaimMail(Inventory->GetMails()[0].MailId);
			}
		};
		auto Depot = Interactable(S.ItemsDepotLabel);
		const int32 Unique = S.ItemsUniqueItem;
		FlowFlags = 0;
		FlowFullAnswers = 0;
		if (APTPlayerController* Controller = GetController(); Controller && !FlowResultHandle.IsValid())
		{
			FlowResultHandle = Controller->OnItemResult.AddWeakLambda(this, [this](EPTItemResult Result) { FlowFullAnswers += Result == EPTItemResult::ContainerFull ? 1 : 0; });
		}
		// 1. The reward: more unique items than the bag and the backpack hold.
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d %d"), Unique, S.ItemsUniqueCount)));
		Runner.AddTask(TaskWaitUntil([this, OwnInventory, Unique, Count = S.ItemsUniqueCount]()
		{
			const UPTInventoryComponent* Inventory = OwnInventory();
			const bool bAll = Inventory && Inventory->CountOf(Unique) == Count && Inventory->GetMails().Num() == 1;
			FlowFlags |= bAll ? 1 : 0;
			return bAll;
		}, 8.f));
		Runner.AddTask(TaskDo([this, CountIn]() { FlowMailedAtStart = CountIn(EPTContainerKind::Mail); }));
		// 2. The bag is full: the claim is an honest no and the mail keeps everything.
		Runner.AddTask(TaskDo(ClaimFirstMail));
		Runner.AddTask(TaskWaitUntil([this]() { return FlowFullAnswers > 0; }, 6.f));
		Runner.AddTask(TaskDo([this, CountIn]() { FlowFlags |= FlowFullAnswers > 0 && FlowMailedAtStart > 0 && CountIn(EPTContainerKind::Mail) == FlowMailedAtStart ? 2 : 0; }));
		// 3. The depot point opens the depot.
		AddApproachPair(Depot, Depot);
		Runner.AddTask(TaskFocus(Depot));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Interact)));
		Runner.AddTask(TaskWaitUntil([this]() { const bool bOpen = GetController() && GetController()->IsDepotOpen(); FlowFlags |= bOpen ? 4 : 0; return bOpen; }, S.InteractAnswerTimeout));
		// 4. Store some items to make room, one request each.
		for (int32 Index = 0; Index < S.ItemsStoreCount; ++Index)
		{
			Runner.AddTask(TaskDo([this, FirstIn, Unique]()
			{
				if (const FGuid Id = FirstIn(Unique, EPTContainerKind::Bag); Id.IsValid() && GetController())
				{
					GetController()->RequestMoveItem(Id, FPTItemLocation(EPTContainerKind::Depot));
				}
			}));
			Runner.AddTask(TaskWaitUntil([CountIn, Expected = Index + 1]() { return CountIn(EPTContainerKind::Depot) >= Expected; }, 4.f));
		}
		Runner.AddTask(TaskDo([this, CountIn, Stored = S.ItemsStoreCount]() { FlowFlags |= CountIn(EPTContainerKind::Depot) == Stored ? 8 : 0; }));
		// 5. Now the claim empties the mail.
		Runner.AddTask(TaskDo(ClaimFirstMail));
		Runner.AddTask(TaskWaitUntil([this, OwnInventory, CountIn]()
		{
			const bool bEmpty = OwnInventory() && OwnInventory()->GetMails().IsEmpty() && CountIn(EPTContainerKind::Mail) == 0;
			FlowFlags |= bEmpty ? 16 : 0;
			return bEmpty;
		}, 6.f));
		// 6. A valid move back: one item from the depot to the bag (there is one free slot left).
		Runner.AddTask(TaskDo([this, FirstIn, Unique]()
		{
			if (const FGuid Id = FirstIn(Unique, EPTContainerKind::Depot); Id.IsValid() && GetController())
			{
				GetController()->RequestMoveItem(Id, FPTItemLocation(EPTContainerKind::Bag));
			}
		}));
		Runner.AddTask(TaskWaitUntil([this, CountIn, Stored = S.ItemsStoreCount]() { const bool bBack = CountIn(EPTContainerKind::Depot) == Stored - 1; FlowFlags |= bBack ? 32 : 0; return bBack; }, 4.f));
		// 7. Away from the point the depot closes; a depot move from there is refused by the server (Invalid).
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		Runner.AddTask(TaskWaitUntil([this]() { const bool bClosed = GetController() && !GetController()->IsDepotOpen(); FlowFlags |= bClosed ? 64 : 0; return bClosed; }, 6.f));
		Runner.AddTask(TaskDo([this, FirstIn, Unique]()
		{
			if (const FGuid Id = FirstIn(Unique, EPTContainerKind::Depot); Id.IsValid() && GetController())
			{
				GetController()->RequestMoveItem(Id, FPTItemLocation(EPTContainerKind::Bag));
			}
		}));
		Runner.AddTask(TaskWait(1.f));

		const TCHAR* Names[] = { TEXT("the reward arrives: part in the bag, the rest in one system mail, no unit lost"),
			TEXT("claiming with a full bag is an honest no and the mail keeps everything"), TEXT("the depot point opens the depot"),
			TEXT("items are stored in the depot"), TEXT("with room, the claim empties the mail"),
			TEXT("an item comes back from the depot to the bag"), TEXT("away from the point the depot closes") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (FlowFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : TEXT("no");
				return bOk;
			});
		}
		Runner.AddFinalCheck(TEXT("at the end every unit is still there and the invariants hold (this client's copy)"), FString::Printf(TEXT("%d units"), S.ItemsUniqueCount), [OwnInventory, Unique, Count = S.ItemsUniqueCount](FString& Actual)
		{
			const UPTInventoryComponent* Inventory = OwnInventory();
			FString Why;
			const bool bOk = Inventory && Inventory->CountOf(Unique) == Count && PTInventory::CheckInvariants(Inventory->GetItems(), Inventory->MakeRules(), &Why);
			Actual = Inventory ? FString::Printf(TEXT("%d units %s"), Inventory->CountOf(Unique), *Why) : TEXT("no inventory");
			return bOk;
		});
		Runner.AddFinalCheck(TEXT("every unit kept its binding through bag, mail and depot (items.csv: bound to the character)"), TEXT("all Character"), [OwnInventory, Unique](FString& Actual)
		{
			int32 Units = 0;
			int32 Bound = 0;
			for (const FPTItemInstance& Item : OwnInventory() ? OwnInventory()->GetItems() : TArray<FPTItemInstance>())
			{
				Units += Item.ItemId == Unique ? 1 : 0;
				Bound += Item.ItemId == Unique && Item.Binding == EPTBinding::Character ? 1 : 0;
			}
			Actual = FString::Printf(TEXT("%d of %d Character"), Bound, Units);
			return Units > 0 && Bound == Units;
		});
		break;
	}

	case EStep::Loot:
	{
		// M4 (Vol. 2 ch. 10, F10, F15): the partner defeats a wild creature; its trainer owns the defeat and receives the
		// drops in its bag and wallet, and is told; nobody else gets anything.
		auto OwnPartner = [this]() -> APTCreatureCharacter*
		{
			const APTPlayerController* Controller = GetController();
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Controller && It; ++It)
			{
				if (It->IsPartner() && It->GetOwner() == Controller)
				{
					return *It;
				}
			}
			return nullptr;
		};
		auto HealthFraction = [](const AActor* Actor) -> float
		{
			const IAbilitySystemInterface* Body = Cast<IAbilitySystemInterface>(Actor);
			const UAbilitySystemComponent* ASC = Body ? Body->GetAbilitySystemComponent() : nullptr;
			const float Max = ASC ? ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()) : 0.f;
			return Max > 0.f ? ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) / Max : -1.f;
		};
		auto OwnState = [this]() -> const APTPlayerState*
		{
			const APTPlayerController* Controller = GetController();
			return Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
		};
		if (APTPlayerController* Controller = GetController(); Controller && !LootHandle.IsValid())
		{
			LootHandle = Controller->OnLootReceived.AddWeakLambda(this, [this](const TArray<FPTItemGrant>& Items, int64 Money, int32 Mailed)
			{
				++LootNotices;
				LootNoticeMoney = Money;
				LootNoticeItems = Items;
			});
		}
		LootNotices = 0;
		if (BotIndex != 1)
		{
			Runner.AddTask(TaskWait(S.ItemsBystanderSeconds * 3.f));
			Runner.AddFinalCheck(TEXT("this bot is told of no loot (it owned nothing)"), TEXT("0 notices"), [this](FString& Actual)
			{
				Actual = FString::Printf(TEXT("%d notices"), LootNotices);
				return LootNotices == 0;
			});
			break;
		}
		LootTarget.Reset();
		LootWindowSeen = false;
		Runner.AddTask(TaskExec(TEXT("PTClearItems"))); // a clean bag: the drops must land in it, not in the mail
		Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
		Runner.AddTask(TaskWait(S.MovesCommandGap));
		Runner.AddTask(TaskDo([this, OwnState]() { LootMoneyBefore = OwnState() && OwnState()->GetWallet() ? OwnState()->GetWallet()->GetBalance() : 0; }));
		AddRecallIfOutTasks();
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::TogglePartner)));
		Runner.AddTask(TaskWaitUntil([OwnPartner]() { return OwnPartner() != nullptr; }, 6.f));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d"), S.TargetSpawnSpecies)));
		Runner.AddTask(TaskWaitUntil([this, Species = S.TargetSpawnSpecies, Radius = S.TargetSearchRadius]()
		{
			LootTarget = FindNearestWild(Species, Radius);
			return LootTarget.IsValid();
		}, 6.f));
		Runner.AddTask(TaskDo([this]()
		{
			if (LootTarget.IsValid())
			{
				GetController()->GetTargetSelection()->RequestSelect(LootTarget.Get());
			}
		}));
		Runner.AddTask(TaskWait(S.TargetCommandGap));
		// Weaken it with world damage (no attacker: it claims no credit and provokes nothing), never to the end.
		for (int32 Hit = 0; Hit < S.TargetDamageMaxHits * 2; ++Hit)
		{
			Runner.AddTask(TaskDo([this, HealthFraction, Fraction = S.LootWeakenFraction, Power = S.LootWeakenPower]()
			{
				if (LootTarget.IsValid() && HealthFraction(LootTarget.Get()) > Fraction && GetController())
				{
					GetController()->ConsoleCommand(FString::Printf(TEXT("PTDamageTarget %.0f Normal"), Power), /*bWriteToLog*/ false);
				}
			}));
			Runner.AddTask(TaskWait(S.TargetCommandGap));
		}
		// The partner finishes it with Skill 1: the only damage with an attacker, so bot 1 owns the defeat.
		auto Skill1 = [this]() -> const UInputAction*
		{
			const APTPlayerController* Controller = GetController();
			const UPTInputConfig* Config = Controller ? Controller->GetInputConfig() : nullptr;
			return Config && Config->Skills.IsValidIndex(0) ? Config->Skills[0].Get() : nullptr;
		};
		for (int32 Try = 0; Try < S.MovesMaxTries * 2; ++Try)
		{
			Runner.AddTask(TaskDo([this, Press = Skill1]()
			{
				if (LootTarget.IsValid() && !UPTCombatLibrary::IsDead(LootTarget.Get()))
				{
					InjectAction(Press(), FVector(1.f, 0.f, 0.f));
				}
			}));
			Runner.AddTask(TaskWaitUntil([this]() { return !LootTarget.IsValid() || UPTCombatLibrary::IsDead(LootTarget.Get()) || LootNotices > 0; }, S.MovesTryGap));
		}
		// The drops wait on the fainted body (Vol. 2 ch. 10): nothing is given until its owner takes them with Interact.
		auto BodyLoot = [this]() -> UPTInteractableComponent* { return LootTarget.IsValid() ? LootTarget->GetLootPoint() : nullptr; };
		Runner.AddTask(TaskWaitUntil([this]() { return LootTarget.IsValid() && LootTarget->HasBodyLoot(); }, 4.f));
		Runner.AddTask(TaskDo([this]() { LootBeforeInteract = LootNotices == 0 && LootTarget.IsValid() && LootTarget->HasBodyLoot(); }));
		AddRecallIfOutTasks();
		Runner.AddTask(TaskWalkTo([this, BodyLoot]() { return PointNear(BodyLoot(), nullptr); }));
		Runner.AddTask(TaskFocus(BodyLoot));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Interact)));
		// The loot window (ui.md 2.5): the first press only lists what waits; the second takes everything.
		Runner.AddTask(TaskWaitUntil([this]() { return GetController() && GetController()->GetLootOffer(); }, 4.f));
		Runner.AddTask(TaskDo([this]()
		{
			const FPTLootOffer* Offer = GetController() ? GetController()->GetLootOffer() : nullptr;
			LootWindowSeen = Offer && Offer->Body == LootTarget && Offer->NumLines() > 0 && LootNotices == 0 && LootTarget.IsValid() && LootTarget->HasBodyLoot();
		}));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Interact)));
		Runner.AddTask(TaskWaitUntil([this]() { return LootNotices > 0; }, 6.f));
		Runner.AddTask(TaskWait(1.f)); // the bag and the wallet replicate

		Runner.AddFinalCheck(TEXT("the loot window listed the drops and gave nothing until asked; then it closed"), TEXT("listed first, closed after"), [this](FString& Actual)
		{
			const bool bClosed = GetController() && !GetController()->GetLootOffer();
			Actual = FString::Printf(TEXT("%s, %s"), LootWindowSeen ? TEXT("listed first") : TEXT("no list, or loot given before"), bClosed ? TEXT("closed after") : TEXT("still open"));
			return LootWindowSeen && bClosed;
		});

		Runner.AddFinalCheck(TEXT("the drops waited on the fainted body until its owner took them"), TEXT("loot on the body, no notice before"), [this](FString& Actual)
		{
			Actual = LootBeforeInteract ? TEXT("loot on the body, no notice before") : TEXT("no loot on the body, or given before the interaction");
			return LootBeforeInteract;
		});
		Runner.AddFinalCheck(TEXT("the wild creature was defeated by the partner"), TEXT("fainted or gone"), [this](FString& Actual)
		{
			const bool bDone = !LootTarget.IsValid() || UPTCombatLibrary::IsDead(LootTarget.Get());
			Actual = bDone ? TEXT("fainted or gone") : TEXT("still up");
			return bDone;
		});
		Runner.AddFinalCheck(TEXT("bot 1 is told what it looted, once"), TEXT("1 notice with the item"), [this, Item = S.LootItem](FString& Actual)
		{
			const bool bItem = LootNoticeItems.ContainsByPredicate([Item](const FPTItemGrant& Grant) { return Grant.ItemId == Item && Grant.Count > 0; });
			Actual = FString::Printf(TEXT("%d notices, item %s, %lld money"), LootNotices, bItem ? TEXT("yes") : TEXT("no"), LootNoticeMoney);
			return LootNotices == 1 && bItem && LootNoticeMoney >= 0; // creatures drop no money since 2026-10-13
		});
		Runner.AddFinalCheck(TEXT("the dropped item is in bot 1's bag and the money in its wallet"), TEXT("in the bag, wallet up by the notice"), [this, OwnState, Item = S.LootItem](FString& Actual)
		{
			const APTPlayerState* PS = OwnState();
			const UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
			int32 InBag = 0;
			for (const FPTItemInstance& Instance : Inventory ? Inventory->GetItems() : TArray<FPTItemInstance>())
			{
				InBag += Instance.ItemId == Item && Instance.Location.Kind == EPTContainerKind::Bag ? Instance.Count : 0;
			}
			const int64 Gained = PS && PS->GetWallet() ? PS->GetWallet()->GetBalance() - LootMoneyBefore : -1;
			int32 Told = 0;
			for (const FPTItemGrant& Grant : LootNoticeItems)
			{
				Told += Grant.ItemId == Item ? Grant.Count : 0;
			}
			Actual = FString::Printf(TEXT("%d in the bag (told %d), wallet +%lld (told %lld)"), InBag, Told, Gained, LootNoticeMoney);
			return Told > 0 && InBag == Told && Gained == LootNoticeMoney;
		});
		break;
	}

	case EStep::UseItem:
	{
		// M4 (itens.md §11): IA_QuickItem uses a Health potion on the hurt partner (healed, one unit consumed); a Mana
		// potion at full mana and a potion with no creature out are honest "no"s that consume nothing; an item with no
		// use is refused by the server as Invalid.
		if (BotIndex != 1)
		{
			break;
		}
		auto OwnPartner = [this]() -> APTCreatureCharacter*
		{
			const APTPlayerController* Controller = GetController();
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Controller && It; ++It)
			{
				if (It->IsPartner() && It->GetOwner() == Controller)
				{
					return *It;
				}
			}
			return nullptr;
		};
		auto HealthOf = [](const AActor* Actor) -> float
		{
			const IAbilitySystemInterface* Body = Cast<IAbilitySystemInterface>(Actor);
			const UAbilitySystemComponent* ASC = Body ? Body->GetAbilitySystemComponent() : nullptr;
			return ASC ? ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) : -1.f;
		};
		auto CountOf = [this](int32 ItemId)
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			return PS && PS->GetInventory() ? PS->GetInventory()->CountOf(ItemId) : -1;
		};
		auto UseFirst = [this](int32 ItemId)
		{
			APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			const FPTItemInstance* Item = PS && PS->GetInventory() ? PS->GetInventory()->GetItems().FindByPredicate([ItemId](const FPTItemInstance& I) { return I.ItemId == ItemId; }) : nullptr;
			if (Item)
			{
				Controller->RequestUseItem(Item->InstanceId);
			}
		};
		UseFlags = 0;
		UseAnswers.Reset();
		if (APTPlayerController* Controller = GetController(); Controller && !UseResultHandle.IsValid())
		{
			UseResultHandle = Controller->OnItemResult.AddWeakLambda(this, [this](EPTItemResult Result) { UseAnswers.Add(Result); });
		}
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 2"), S.UseHealthItem)));
		Runner.AddTask(TaskWait(S.MovesCommandGap));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 2"), S.UseManaItem)));
		Runner.AddTask(TaskWait(S.MovesCommandGap));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 1"), S.UseUselessItem)));
		Runner.AddTask(TaskWaitUntil([CountOf, Item = S.UseUselessItem]() { return CountOf(Item) == 1; }, 6.f));
		AddRecallIfOutTasks();
		// 1. No creature out: the quick item is an honest "no", nothing consumed.
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::QuickItem)));
		Runner.AddTask(TaskWaitUntil([this]() { return UseAnswers.Contains(EPTItemResult::NoTarget); }, 4.f));
		Runner.AddTask(TaskDo([this, CountOf, Item = S.UseHealthItem]() { UseFlags |= UseAnswers.Contains(EPTItemResult::NoTarget) && CountOf(Item) == 2 ? 1 : 0; }));
		Runner.AddTask(TaskWait(GetDefault<UPTItemSettings>()->ItemUseCooldown + 0.3f));
		// 2. The partner out and hurt: the quick item picks the Health potion; it heals and one unit is gone.
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::TogglePartner)));
		Runner.AddTask(TaskWaitUntil([OwnPartner, HealthOf]() { return HealthOf(OwnPartner()) > 0.f; }, 6.f));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTDamagePartner %.0f Normal"), S.UseHurtPower)));
		Runner.AddTask(TaskWait(1.f));
		Runner.AddTask(TaskDo([this, OwnPartner, HealthOf]() { UseHealthBefore = HealthOf(OwnPartner()); }));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::QuickItem)));
		Runner.AddTask(TaskWaitUntil([this, OwnPartner, HealthOf, CountOf, Item = S.UseHealthItem]()
		{
			const bool bHealed = UseHealthBefore > 0.f && HealthOf(OwnPartner()) > UseHealthBefore && CountOf(Item) == 1;
			UseFlags |= bHealed ? 2 : 0;
			return bHealed;
		}, 5.f));
		Runner.AddTask(TaskWait(GetDefault<UPTItemSettings>()->ItemUseCooldown + 0.3f));
		// 3. A Mana potion at full mana: "no effect", kept.
		Runner.AddTask(TaskDo([UseFirst, Item = S.UseManaItem]() { UseFirst(Item); }));
		Runner.AddTask(TaskWaitUntil([this]() { return UseAnswers.Contains(EPTItemResult::NoEffect); }, 4.f));
		Runner.AddTask(TaskDo([this, CountOf, Item = S.UseManaItem]() { UseFlags |= UseAnswers.Contains(EPTItemResult::NoEffect) && CountOf(Item) == 2 ? 4 : 0; }));
		// 4. An item with no use: refused by the server (Invalid), kept.
		Runner.AddTask(TaskDo([UseFirst, Item = S.UseUselessItem]() { UseFirst(Item); }));
		Runner.AddTask(TaskWait(1.f));
		Runner.AddTask(TaskDo([this, CountOf, Item = S.UseUselessItem]() { UseFlags |= CountOf(Item) == 1 ? 8 : 0; }));
		// 5. Night item 31: a revive with nobody fainted is "no effect"; the partner faints and goes back to its ball;
		// the revive wakes it (one more conscious record, the unit gone).
		auto Conscious = [this]()
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
			int32 Count = 0;
			for (const FPTCreatureInstance& Record : Team ? Team->GetRecords() : TArray<FPTCreatureInstance>())
			{
				Count += Record.CurrentHP > 0.f ? 1 : 0;
			}
			return Team ? Count : -1;
		};
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 1"), S.UseReviveItem)));
		Runner.AddTask(TaskWaitUntil([CountOf, Item = S.UseReviveItem]() { return CountOf(Item) == 1; }, 6.f));
		Runner.AddTask(TaskWait(GetDefault<UPTItemSettings>()->ItemUseCooldown + 0.3f));
		Runner.AddTask(TaskDo([this]() { UseAnswers.Reset(); }));
		Runner.AddTask(TaskDo([UseFirst, Item = S.UseReviveItem]() { UseFirst(Item); }));
		Runner.AddTask(TaskWaitUntil([this]() { return UseAnswers.Contains(EPTItemResult::NoEffect); }, 4.f));
		Runner.AddTask(TaskDo([this, CountOf, Item = S.UseReviveItem]() { UseFlags |= UseAnswers.Contains(EPTItemResult::NoEffect) && CountOf(Item) == 1 ? 16 : 0; }));
		Runner.AddTask(TaskDo([this, Conscious]() { UseConsciousBefore = Conscious(); }));
		// Hit until it faints (a staff hit has a ceiling: the same hits as 2.3 Partner).
		for (int32 Hit = 0; Hit < S.PartnerDamageMaxHits; ++Hit)
		{
			Runner.AddTask(TaskDo([this, OwnPartner, Power = S.PartnerDamagePower]()
			{
				const APTCreatureCharacter* Partner = OwnPartner();
				if (Partner && !UPTCombatLibrary::IsDead(Partner) && GetController())
				{
					GetController()->ConsoleCommand(FString::Printf(TEXT("PTDamagePartner %.0f Normal"), Power), /*bWriteToLog*/ false);
				}
			}));
			Runner.AddTask(TaskWait(0.4f));
		}
		Runner.AddTask(TaskWaitUntil([this, OwnPartner, Conscious]() { return !OwnPartner() && UseConsciousBefore > 0 && Conscious() == UseConsciousBefore - 1; }, 12.f));
		Runner.AddTask(TaskWait(GetDefault<UPTItemSettings>()->ItemUseCooldown + 0.3f));
		Runner.AddTask(TaskDo([UseFirst, Item = S.UseReviveItem]() { UseFirst(Item); }));
		Runner.AddTask(TaskWaitUntil([this, Conscious, CountOf, Item = S.UseReviveItem]()
		{
			const bool bWoken = UseConsciousBefore > 0 && Conscious() == UseConsciousBefore && CountOf(Item) == 0;
			UseFlags |= bWoken ? 32 : 0;
			return bWoken;
		}, 6.f));
		AddRecallIfOutTasks();
		Runner.AddTask(TaskExec(TEXT("PTHealTeam")));

		const TCHAR* Names[] = { TEXT("no creature out: the quick item is an honest no and the potion is kept"),
			TEXT("IA_QuickItem uses a Health potion on the hurt partner: it heals and one unit is consumed"),
			TEXT("a Mana potion at full mana: no effect, kept"), TEXT("an item with no use is not consumed"),
			TEXT("a revive with nobody fainted: no effect, kept"),
			TEXT("the partner fainted and back in its ball: the revive wakes it and is consumed") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (UseFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : TEXT("no");
				return bOk;
			});
		}
		break;
	}

	case EStep::Status:
	{
		// M4 (combate.md 12): Poison ticks Health away with no attack; Paralysis slows; a Fire body is immune to Burn. The
		// status tags and MoveSpeed are seen on this client (replicated to everyone).
		if (BotIndex != 1)
		{
			break;
		}
		auto Attribute = [](const AActor* Actor, const FGameplayAttribute& Which) -> float
		{
			const IAbilitySystemInterface* Body = Cast<IAbilitySystemInterface>(Actor);
			const UAbilitySystemComponent* ASC = Body ? Body->GetAbilitySystemComponent() : nullptr;
			return ASC ? ASC->GetNumericAttribute(Which) : -1.f;
		};
		auto HasTag = [](const AActor* Actor, const FGameplayTag& Tag)
		{
			const IAbilitySystemInterface* Body = Cast<IAbilitySystemInterface>(Actor);
			const UAbilitySystemComponent* ASC = Body ? Body->GetAbilitySystemComponent() : nullptr;
			return ASC && ASC->HasMatchingGameplayTag(Tag);
		};
		StatusFlags = 0;
		StatusTarget.Reset();
		AddRecallIfOutTasks();
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d"), S.TargetSpawnSpecies)));
		Runner.AddTask(TaskWaitUntil([this, Species = S.TargetSpawnSpecies, Radius = S.TargetSearchRadius]()
		{
			StatusTarget = FindNearestWild(Species, Radius);
			return StatusTarget.IsValid();
		}, 6.f));
		Runner.AddTask(TaskDo([this]()
		{
			if (StatusTarget.IsValid())
			{
				GetController()->GetTargetSelection()->RequestSelect(StatusTarget.Get());
			}
		}));
		Runner.AddTask(TaskWaitUntil([this, Attribute]() { return Attribute(StatusTarget.Get(), UPTVitalSet::GetHealthAttribute()) > 0.f; }, 4.f));
		Runner.AddTask(TaskDo([this, Attribute]()
		{
			StatusHealthBefore = Attribute(StatusTarget.Get(), UPTVitalSet::GetHealthAttribute());
			StatusSpeedBefore = Attribute(StatusTarget.Get(), UPTMovementSet::GetMoveSpeedAttribute());
		}));
		// Burn on a Fire body: immune (no tag, no damage).
		Runner.AddTask(TaskExec(TEXT("PTStatusTarget Burn")));
		Runner.AddTask(TaskWait(GetDefault<UPTCombatSettings>()->StatusTickPeriod + 1.f));
		Runner.AddTask(TaskDo([this, Attribute, HasTag]()
		{
			StatusFlags |= !HasTag(StatusTarget.Get(), PTTags::Status_Burn) && Attribute(StatusTarget.Get(), UPTVitalSet::GetHealthAttribute()) >= StatusHealthBefore ? 1 : 0;
		}));
		// Poison: the tag is seen here and Health drops with no attack.
		Runner.AddTask(TaskExec(TEXT("PTStatusTarget Poison")));
		Runner.AddTask(TaskWaitUntil([this, Attribute, HasTag]()
		{
			StatusFlags |= HasTag(StatusTarget.Get(), PTTags::Status_Poison) ? 2 : 0;
			const bool bHurt = Attribute(StatusTarget.Get(), UPTVitalSet::GetHealthAttribute()) < StatusHealthBefore;
			StatusFlags |= bHurt ? 4 : 0;
			return (StatusFlags & 6) == 6;
		}, GetDefault<UPTCombatSettings>()->StatusTickPeriod * 3.f + 2.f));
		// Paralysis: MoveSpeed (replicated to everyone) drops.
		Runner.AddTask(TaskExec(TEXT("PTStatusTarget Paralysis")));
		Runner.AddTask(TaskWaitUntil([this, Attribute]()
		{
			const float Speed = Attribute(StatusTarget.Get(), UPTMovementSet::GetMoveSpeedAttribute());
			const bool bSlow = StatusSpeedBefore > 0.f && Speed > 0.f && Speed < StatusSpeedBefore;
			StatusFlags |= bSlow ? 8 : 0;
			return bSlow;
		}, 4.f));
		Runner.AddTask(TaskExec(TEXT("PTStatusTarget Nonsense"))); // refused by the server: Invalid
		AddFinishOffTasks([this]() { return StatusTarget.Get(); });
		// Nothing selected and the partner out: the command falls on the partner; a full heal ends the status.
		Runner.AddTask(TaskDo([this]()
		{
			if (GetController())
			{
				GetController()->GetTargetSelection()->RequestSelect(nullptr);
			}
		}));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::TogglePartner)));
		Runner.AddTask(TaskWaitUntil([this]() { return FindOwnPartner() != nullptr; }, 6.f));
		Runner.AddTask(TaskWaitUntil([this]() { return GetController() && GetController()->GetTargetSelection()->GetSelected() == nullptr; }, 3.f));
		Runner.AddTask(TaskExec(TEXT("PTStatusTarget Poison")));
		Runner.AddTask(TaskWaitUntil([this, HasTag]() { return HasTag(FindOwnPartner(), PTTags::Status_Poison); }, 4.f));
		Runner.AddTask(TaskDo([this, HasTag]() { StatusFlags |= HasTag(FindOwnPartner(), PTTags::Status_Poison) ? 16 : 0; }));
		Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
		Runner.AddTask(TaskWaitUntil([this, HasTag]() { return FindOwnPartner() && !HasTag(FindOwnPartner(), PTTags::Status_Poison); }, 4.f));
		Runner.AddTask(TaskDo([this, HasTag]() { StatusFlags |= (StatusFlags & 16) && FindOwnPartner() && !HasTag(FindOwnPartner(), PTTags::Status_Poison) ? 32 : 0; }));
		AddRecallIfOutTasks();

		const TCHAR* Names[] = { TEXT("a Fire creature is immune to Burn (no tag, no damage)"), TEXT("Poison's tag reaches this client"),
			TEXT("Poison takes Health with no attack"), TEXT("Paralysis lowers the creature's MoveSpeed"),
			TEXT("with nothing selected the status command falls on the bot's own partner"), TEXT("a full heal ends the partner's status") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (StatusFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : TEXT("no");
				return bOk;
			});
		}
		break;
	}

	case EStep::Capture:
	{
		// M4 (Vol. 2 ch. 11): bot 1 weakens a wild creature until it faints, then throws balls at the body. With no ball:
		// an honest no. Forced to fail: the ball is gone, the body stays, the team is the same. Forced to succeed: the
		// creature is in the team (or the creature depot), caught with that ball, and the body is gone.
		if (BotIndex != 1)
		{
			break;
		}
		auto OwnState = [this]() -> const APTPlayerState*
		{
			const APTPlayerController* Controller = GetController();
			return Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
		};
		auto Balls = [OwnState, Item = S.CaptureBallItem]()
		{
			const APTPlayerState* PS = OwnState();
			return PS && PS->GetInventory() ? PS->GetInventory()->CountOf(Item) : -1;
		};
		auto Creatures = [OwnState]()
		{
			const APTPlayerState* PS = OwnState();
			return PS && PS->GetCreatureTeam() && PS->GetCreatureDepot() ? PS->GetCreatureTeam()->Num() + PS->GetCreatureDepot()->Num() : -1;
		};
		auto Fainted = [this]() { return CaptureTarget.IsValid() && CaptureTarget->IsBody(); };
		auto Throw = ActionOf(&UPTInputConfig::ThrowBall);
		CaptureFlags = 0;
		CaptureAnswers.Reset();
		CaptureTarget.Reset();
		if (APTPlayerController* Controller = GetController(); Controller && !CaptureHandle.IsValid())
		{
			CaptureHandle = Controller->OnCaptureResult.AddWeakLambda(this, [this](EPTCaptureResult Result, int32) { CaptureAnswers.Add(Result); });
		}
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		AddRecallIfOutTasks();
		Runner.AddTask(TaskWalkTo([this]() { return Home; })); // away from the dev zone's Leader
		// A clean stage: bodies left by the steps before (they last BatteryBodyLifetime) would compete for the ball.
		Runner.AddTask(TaskWaitUntil([this]()
		{
			const APawn* Pawn = GetController() ? GetController()->GetPawn() : nullptr;
			const float Reach = GetDefault<UPTCreatureSettings>()->CaptureRange * 1.5f;
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Pawn && It; ++It)
			{
				if (It->IsBody() && FVector::Dist(It->GetActorLocation(), Pawn->GetActorLocation()) < Reach)
				{
					return false;
				}
			}
			return Pawn != nullptr;
		}, S.BatteryBodyLifetime + 5.f));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d"), S.TargetSpawnSpecies)));
		Runner.AddTask(TaskWaitUntil([this, Species = S.TargetSpawnSpecies, Radius = S.TargetSearchRadius]()
		{
			CaptureTarget = FindNearestWild(Species, Radius);
			return CaptureTarget.IsValid();
		}, 6.f));
		Runner.AddTask(TaskDo([this]()
		{
			if (CaptureTarget.IsValid())
			{
				GetController()->GetTargetSelection()->RequestSelect(CaptureTarget.Get());
			}
		}));
		Runner.AddTask(TaskWait(S.TargetCommandGap));
		for (int32 Hit = 0; Hit < S.TargetDamageMaxHits; ++Hit)
		{
			Runner.AddTask(TaskDo([this, Power = S.TargetDamagePower]()
			{
				if (CaptureTarget.IsValid() && !UPTCombatLibrary::IsDead(CaptureTarget.Get()) && GetController())
				{
					GetController()->ConsoleCommand(FString::Printf(TEXT("PTDamageTarget %.0f Normal"), Power), /*bWriteToLog*/ false);
				}
			}));
			Runner.AddTask(TaskWaitUntil(Fainted, S.TargetCommandGap));
		}
		// No walk: the body lies within the ball's reach of where it was spawned, and the stage has no other body. (A
		// walk to it could take longer than the battery's short body lifetime when something stood in the way.)
		Runner.AddTask(TaskDo([this, Creatures]()
		{
			CaptureCreaturesBefore = Creatures();
			CaptureAimed = GetController() && CaptureTarget.IsValid() && GetController()->FindCaptureBody() == CaptureTarget.Get();
		}));
		// 1. No ball: nothing is sent, the player is told.
		Runner.AddTask(TaskPress(Throw));
		Runner.AddTask(TaskWaitUntil([this]() { return CaptureAnswers.Contains(EPTCaptureResult::NoBall); }, 3.f));
		Runner.AddTask(TaskDo([this]() { CaptureFlags |= CaptureAnswers.Contains(EPTCaptureResult::NoBall) ? 1 : 0; }));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 3"), S.CaptureBallItem)));
		Runner.AddTask(TaskWaitUntil([Balls]() { return Balls() == 3; }, 6.f));
		// 2. Forced to fail: one chance (captura.md 8). The ball breaks, the creature got away: the body is removed and
		// nothing joins the team.
		Runner.AddTask(TaskExec(TEXT("PTForceCapture 2")));
		Runner.AddTask(TaskWait(S.TargetCommandGap));
		Runner.AddTask(TaskPress(Throw));
		Runner.AddTask(TaskWaitUntil([this]() { return CaptureAnswers.Contains(EPTCaptureResult::Failed); }, S.CaptureAnswerTimeout));
		Runner.AddTask(TaskWaitUntil([this]() { return !CaptureTarget.IsValid(); }, 3.f)); // the body goes; the bag replicates
		Runner.AddTask(TaskWait(0.5f));
		Runner.AddTask(TaskDo([this, Balls, Creatures]()
		{
			CaptureFlags |= CaptureAnswers.Contains(EPTCaptureResult::Failed) && Balls() == 2 && !CaptureTarget.IsValid()
				&& Creatures() == CaptureCreaturesBefore ? 2 : 0;
		}));
		// 3. Forced to succeed, on another creature (there is no second ball for the first): the creature is the bot's.
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d"), S.TargetSpawnSpecies)));
		Runner.AddTask(TaskWaitUntil([this, Species = S.TargetSpawnSpecies, Radius = S.TargetSearchRadius]()
		{
			CaptureTarget = FindNearestWild(Species, Radius);
			return CaptureTarget.IsValid();
		}, 6.f));
		Runner.AddTask(TaskDo([this]()
		{
			if (CaptureTarget.IsValid())
			{
				GetController()->GetTargetSelection()->RequestSelect(CaptureTarget.Get());
			}
		}));
		Runner.AddTask(TaskWait(S.TargetCommandGap));
		for (int32 Hit = 0; Hit < S.TargetDamageMaxHits; ++Hit)
		{
			Runner.AddTask(TaskDo([this, Power = S.TargetDamagePower]()
			{
				if (CaptureTarget.IsValid() && !UPTCombatLibrary::IsDead(CaptureTarget.Get()) && GetController())
				{
					GetController()->ConsoleCommand(FString::Printf(TEXT("PTDamageTarget %.0f Normal"), Power), /*bWriteToLog*/ false);
				}
			}));
			Runner.AddTask(TaskWaitUntil(Fainted, S.TargetCommandGap));
		}
		Runner.AddTask(TaskExec(TEXT("PTForceCapture 1")));
		Runner.AddTask(TaskWait(FMath::Max(S.TargetCommandGap, GetDefault<UPTCreatureSettings>()->CaptureCooldown + 0.3f)));
		Runner.AddTask(TaskPress(Throw));
		Runner.AddTask(TaskWaitUntil([this]()
		{
			return CaptureAnswers.Contains(EPTCaptureResult::Captured) || CaptureAnswers.Contains(EPTCaptureResult::CapturedToDepot);
		}, S.CaptureAnswerTimeout));
		Runner.AddTask(TaskWaitUntil([this, Creatures]() { return Creatures() == CaptureCreaturesBefore + 1 && !CaptureTarget.IsValid(); }, 4.f));
		Runner.AddTask(TaskExec(TEXT("PTForceCapture 0")));
		Runner.AddTask(TaskDo([this, Balls, Creatures, OwnState, Species = S.TargetSpawnSpecies, Ball = S.CaptureBallItem]()
		{
			const APTPlayerState* PS = OwnState();
			bool bRecord = false;
			for (const UPTCreatureTeamComponent* List : { PS ? PS->GetCreatureTeam() : nullptr, PS ? PS->GetCreatureDepot() : nullptr })
			{
				for (const FPTCreatureInstance& Record : List ? List->GetRecords() : TArray<FPTCreatureInstance>())
				{
					bRecord |= Record.SpeciesId == Species && Record.BallType == Ball && Record.Origin == EPTCreatureOrigin::Capture && Record.CurrentHP > 0.f;
				}
			}
			const bool bToldCaught = CaptureAnswers.Contains(EPTCaptureResult::Captured) || CaptureAnswers.Contains(EPTCaptureResult::CapturedToDepot);
			CaptureFlags |= bToldCaught && bRecord && Creatures() == CaptureCreaturesBefore + 1 ? 4 : 0;
			CaptureFlags |= Balls() == 1 ? 8 : 0;
			CaptureFlags |= !CaptureTarget.IsValid() ? 16 : 0;
		}));

		Runner.AddFinalCheck(TEXT("the ball would go to the body the bot fainted"), TEXT("yes"), [this](FString& Actual)
		{
			Actual = CaptureAimed ? TEXT("yes") : TEXT("no: another body, or none");
			return CaptureAimed;
		});
		const TCHAR* Names[] = { TEXT("no ball: nothing is thrown and the player is told"),
			TEXT("a failed capture is the only chance: the ball is gone, the body is removed, nothing joins the team"),
			TEXT("a capture: the creature is in the team (or the creature depot), caught with that ball"),
			TEXT("two throws consumed two balls"), TEXT("the captured body is gone") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (CaptureFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : FString::Printf(TEXT("no (%d answers)"), CaptureAnswers.Num());
				return bOk;
			});
		}
		break;
	}

	case EStep::Shapes:
	{
		// M4 (Vol. 2 ch. 7.1): the partner's Area move, aimed at one wild creature, hits the two that stand in the mark
		// and never the trainer standing in it too (combate.md §8); the mark is drawn first. Then its move on itself
		// heals it with no target at all.
		if (BotIndex != 1)
		{
			break;
		}
		auto OwnPartner = [this]() -> APTCreatureCharacter*
		{
			const APTPlayerController* Controller = GetController();
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Controller && It; ++It)
			{
				if (It->IsPartner() && It->GetOwner() == Controller)
				{
					return *It;
				}
			}
			return nullptr;
		};
		auto HealthOf = [](const AActor* Actor) -> float
		{
			const IAbilitySystemInterface* Body = Cast<IAbilitySystemInterface>(Actor);
			const UAbilitySystemComponent* ASC = Body ? Body->GetAbilitySystemComponent() : nullptr;
			return ASC ? ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) : -1.f;
		};
		auto EquippedIn = [this](int32 Slot) -> int32
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			const FPTCreatureInstance* Lead = PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->FindFirstConscious() : nullptr;
			return Lead && Slot >= 1 && Slot <= PTCreature::NumMoveSlots ? Lead->EquippedMoves[Slot - 1] : 0;
		};
		auto SkillOf = [this](int32 Slot) -> TFunction<const UInputAction*()>
		{
			return [this, Slot]() -> const UInputAction*
			{
				const APTPlayerController* Controller = GetController();
				const UPTInputConfig* Config = Controller ? Controller->GetInputConfig() : nullptr;
				return Config && Config->Skills.IsValidIndex(Slot - 1) ? Config->Skills[Slot - 1].Get() : nullptr;
			};
		};
		auto BothHurt = [this, HealthOf]()
		{
			return ShapeTargets[0].IsValid() && ShapeTargets[1].IsValid() && HealthOf(ShapeTargets[0].Get()) < ShapeHealthBefore[0]
				&& HealthOf(ShapeTargets[1].Get()) < ShapeHealthBefore[1];
		};
		ShapeFlags = 0;
		ShapeTargets[0].Reset();
		ShapeTargets[1].Reset();
		Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
		AddRecallIfOutTasks();
		// Back home first: the steps before left the bot near the dev zone, where a Leader would join the fight.
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		// The two moves go into the lead's slots (the creature is in its ball, so nothing has to be recalled).
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTEquipMove %d %d"), S.ShapeAreaMove, S.ShapeAreaSlot)));
		Runner.AddTask(TaskWaitUntil([EquippedIn, Move = S.ShapeAreaMove, Slot = S.ShapeAreaSlot]() { return EquippedIn(Slot) == Move; }, 5.f));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTEquipMove %d %d"), S.ShapeSelfMove, S.ShapeSelfSlot)));
		Runner.AddTask(TaskWaitUntil([EquippedIn, Move = S.ShapeSelfMove, Slot = S.ShapeSelfSlot]() { return EquippedIn(Slot) == Move; }, 5.f));
		Runner.AddTask(TaskDo([this, EquippedIn, &S]() { ShapeFlags |= EquippedIn(S.ShapeAreaSlot) == S.ShapeAreaMove && EquippedIn(S.ShapeSelfSlot) == S.ShapeSelfMove ? 1 : 0; }));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::TogglePartner)));
		Runner.AddTask(TaskWaitUntil([OwnPartner]() { return OwnPartner() != nullptr; }, 6.f));
		// The move on itself first, while nothing fights the partner: hurt, then healed with nothing selected.
		Runner.AddTask(TaskExec(TEXT("PTDamagePartner 30 Normal")));
		Runner.AddTask(TaskWait(1.f));
		Runner.AddTask(TaskDo([this, HealthOf, OwnPartner]() { ShapePartnerHealthBefore = HealthOf(OwnPartner()); }));
		for (int32 Try = 0; Try < S.MovesMaxTries; ++Try)
		{
			Runner.AddTask(TaskDo([this, HealthOf, OwnPartner, Press = SkillOf(S.ShapeSelfSlot)]()
			{
				const float Health = HealthOf(OwnPartner());
				if (Health <= ShapePartnerHealthBefore + 10.f)
				{
					ShapePartnerHealthBefore = FMath::Min(ShapePartnerHealthBefore, Health); // it may still be taking hits
					InjectAction(Press(), FVector(1.f, 0.f, 0.f));
				}
			}));
			Runner.AddTask(TaskWaitUntil([this, HealthOf, OwnPartner]() { return HealthOf(OwnPartner()) > ShapePartnerHealthBefore + 10.f; }, S.MovesTryGap));
		}
		Runner.AddTask(TaskDo([this, HealthOf, OwnPartner]() { ShapeFlags |= ShapePartnerHealthBefore > 0.f && HealthOf(OwnPartner()) > ShapePartnerHealthBefore + 10.f ? 32 : 0; }));
		// Two wild creatures side by side in front of the trainer; the two nearest to where they appear are the targets.
		Runner.AddTask(TaskDo([this]()
		{
			const APawn* Pawn = GetController() ? GetController()->GetPawn() : nullptr;
			ShapeSpawnSpot = Pawn ? Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * GetDefault<UPTCreatureSettings>()->DebugSpawnDistance : FVector::ZeroVector;
		}));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d 2"), S.TargetSpawnSpecies)));
		Runner.AddTask(TaskWaitUntil([this, Species = S.TargetSpawnSpecies]()
		{
			TArray<APTCreatureCharacter*> Found;
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It; ++It)
			{
				if (!It->IsPartner() && It->GetSpeciesId() == Species && !UPTCombatLibrary::IsDead(*It)
					&& FVector::Dist2D(It->GetActorLocation(), ShapeSpawnSpot) < 250.f)
				{
					Found.Add(*It);
				}
			}
			if (Found.Num() < 2)
			{
				return false;
			}
			ShapeTargets[0] = Found[0];
			ShapeTargets[1] = Found[1];
			return true;
		}, 6.f));
		// The trainer walks up to the first one: it stands inside the area the move will cover.
		// (Two steps short of it: a living creature blocks, and a walk into it never arrives while the other one wanders off.)
		Runner.AddTask(TaskWalkTo([this]()
		{
			const APawn* Pawn = GetController() ? GetController()->GetPawn() : nullptr;
			if (!Pawn || !ShapeTargets[0].IsValid())
			{
				return ShapeSpawnSpot;
			}
			const FVector Target = ShapeTargets[0]->GetActorLocation();
			return Target + (Pawn->GetActorLocation() - Target).GetSafeNormal2D() * 200.f;
		}));
		Runner.AddTask(TaskDo([this, HealthOf, Radius = S.ShapeAreaRadius]()
		{
			APTPlayerController* Controller = GetController();
			if (Controller && ShapeTargets[0].IsValid() && ShapeTargets[1].IsValid())
			{
				ShapeHealthBefore[0] = HealthOf(ShapeTargets[0].Get());
				ShapeHealthBefore[1] = HealthOf(ShapeTargets[1].Get());
				ShapeTrainerHealthBefore = HealthOf(Controller->GetPawn());
				// Measured now, right after the walk and before the cast: once the fight starts the wild creatures move
				// (measured at the end, this check failed whenever the target had walked off to the partner).
				const APawn* Trainer = Controller->GetPawn();
				ShapeFlags |= Trainer && FVector::Dist2D(Trainer->GetActorLocation(), ShapeTargets[0]->GetActorLocation()) < Radius ? 8 : 0;
				Controller->GetTargetSelection()->RequestSelect(ShapeTargets[0].Get());
			}
		}));
		Runner.AddTask(TaskWait(S.TargetCommandGap));
		for (int32 Try = 0; Try < S.MovesMaxTries * 2; ++Try)
		{
			Runner.AddTask(TaskDo([this, BothHurt, Press = SkillOf(S.ShapeAreaSlot)]()
			{
				if (!BothHurt())
				{
					// The move rolls accuracy per target: a miss asks for another cast, so the partner gets its MP and HP
					// back first (two wild creatures faint it otherwise, and the trainer becomes their target).
					if (GetController())
					{
						GetController()->ConsoleCommand(TEXT("PTHealTeam"), /*bWriteToLog*/ false);
					}
					InjectAction(Press(), FVector(1.f, 0.f, 0.f));
				}
			}));
			Runner.AddTask(TaskWaitUntil([this, BothHurt, OwnPartner]()
			{
				// The mark is counted while the partner is still out (a fainted partner goes back to its ball).
				const APTCreatureCharacter* Partner = OwnPartner();
				ShapeFlags |= Partner && Partner->GetTelegraphFxCount() > 0 ? 16 : 0;
				return BothHurt();
			}, S.MovesTryGap));
		}
		Runner.AddTask(TaskDo([this, BothHurt, HealthOf, OwnPartner]()
		{
			const APawn* Pawn = GetController() ? GetController()->GetPawn() : nullptr;
			const APTCreatureCharacter* Partner = OwnPartner();
			ShapeFlags |= BothHurt() ? 2 : 0;
			ShapeFlags |= Pawn && ShapeTrainerHealthBefore > 0.f && HealthOf(Pawn) >= ShapeTrainerHealthBefore ? 4 : 0;
			ShapeFlags |= Partner && Partner->GetTelegraphFxCount() > 0 ? 16 : 0;
		}));
		// The two wild creatures are finished off, so nothing angry is left behind.
		AddFinishOffTasks([this]() { return ShapeTargets[0].Get(); });
		AddFinishOffTasks([this]() { return ShapeTargets[1].Get(); });
		AddRecallIfOutTasks();

		const TCHAR* Names[] = { TEXT("the staff command put the Area move and the Self move in the lead's slots"),
			TEXT("one Area move hurt the two wild creatures standing in it"), TEXT("the trainer took no damage from its partner's area"),
			TEXT("the trainer stood inside that area"), TEXT("the area was marked on the ground first (GameplayCue.Move.Telegraph)"),
			TEXT("the move on itself healed the partner") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (ShapeFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : TEXT("no");
				return bOk;
			});
		}
		break;
	}

	case EStep::Evolve:
	{
		// M4 (Vol. 2 ch. 12.3): bot 1 uses a stone on a spare creature of its team. Below the trainer level the data
		// asks: an honest no, the stone is kept. At that level: the same instance is the new species, it kept its moves
		// and its potential and gained the new species' moves, and one stone is gone.
		if (BotIndex != 1)
		{
			break;
		}
		auto OwnState = [this]() -> const APTPlayerState*
		{
			const APTPlayerController* Controller = GetController();
			return Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
		};
		auto Stones = [OwnState, Item = S.EvolveStoneItem]()
		{
			const APTPlayerState* PS = OwnState();
			return PS && PS->GetInventory() ? PS->GetInventory()->CountOf(Item) : -1;
		};
		auto Now = [this, OwnState]() -> const FPTCreatureInstance*
		{
			const APTPlayerState* PS = OwnState();
			return PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->FindRecord(EvolveBefore.InstanceId) : nullptr;
		};
		auto Ask = [this, OwnState, Item = S.EvolveStoneItem]()
		{
			APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = OwnState();
			const FPTItemInstance* Stone = PS && PS->GetInventory() ? PS->GetInventory()->GetItems().FindByPredicate([Item](const FPTItemInstance& I) { return I.ItemId == Item; }) : nullptr;
			if (Controller && Stone && EvolveBefore.IsValid())
			{
				Controller->RequestEvolve(Stone->InstanceId, EvolveBefore.InstanceId);
			}
		};
		auto Level = [OwnState]() { return OwnState() ? OwnState()->GetTrainerLevel() : -1; };
		EvolveFlags = 0;
		EvolveAnswers.Reset();
		EvolveBefore = FPTCreatureInstance();
		if (APTPlayerController* Controller = GetController(); Controller && !EvolveHandle.IsValid())
		{
			EvolveHandle = Controller->OnEvolveResult.AddWeakLambda(this, [this](EPTEvolveResult Result, int32, int32) { EvolveAnswers.Add(Result); });
		}
		AddRecallIfOutTasks();
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		Runner.AddTask(TaskDo([this, Level]() { EvolveLevelBefore = FMath::Max(Level(), 1); }));
		// A spare creature, so the bot's lead stays what the other steps expect (refused if the team is full: then the
		// last one of the species is used anyway).
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveCreature %d"), S.EvolveFromSpecies)));
		Runner.AddTask(TaskWait(1.5f));
		Runner.AddTask(TaskDo([this, OwnState, Species = S.EvolveFromSpecies]()
		{
			const APTPlayerState* PS = OwnState();
			for (const FPTCreatureInstance& Record : PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->GetRecords() : TArray<FPTCreatureInstance>())
			{
				if (Record.SpeciesId == Species)
				{
					EvolveBefore = Record; // the last one of the species
				}
			}
		}));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSetTrainerLevel %d"), FMath::Max(S.EvolveTrainerLevel - 1, 1))));
		Runner.AddTask(TaskWaitUntil([Level, Wanted = FMath::Max(S.EvolveTrainerLevel - 1, 1)]() { return Level() == Wanted; }, 5.f));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 2"), S.EvolveStoneItem)));
		Runner.AddTask(TaskWaitUntil([Stones]() { return Stones() == 2; }, 6.f));
		// 1. One level short: an honest no, nothing consumed, nothing changed.
		Runner.AddTask(TaskDo(Ask));
		Runner.AddTask(TaskWaitUntil([this]() { return EvolveAnswers.Contains(EPTEvolveResult::LevelTooLow); }, 5.f));
		Runner.AddTask(TaskDo([this, Stones, Now, Species = S.EvolveFromSpecies]()
		{
			EvolveFlags |= EvolveAnswers.Contains(EPTEvolveResult::LevelTooLow) && Stones() == 2 && Now() && Now()->SpeciesId == Species ? 1 : 0;
		}));
		// 2. At the level the data asks: it evolves.
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSetTrainerLevel %d"), S.EvolveTrainerLevel)));
		Runner.AddTask(TaskWaitUntil([Level, Wanted = S.EvolveTrainerLevel]() { return Level() == Wanted; }, 5.f));
		Runner.AddTask(TaskWait(1.2f)); // the action's rate limit
		Runner.AddTask(TaskDo(Ask));
		Runner.AddTask(TaskWaitUntil([this]() { return EvolveAnswers.Contains(EPTEvolveResult::Evolved); }, 6.f));
		Runner.AddTask(TaskWaitUntil([Now, Species = S.EvolveToSpecies]() { return Now() && Now()->SpeciesId == Species; }, 4.f));
		Runner.AddTask(TaskDo([this, Stones, Now, Species = S.EvolveToSpecies]()
		{
			const FPTCreatureInstance* After = Now();
			const bool bEvolved = EvolveAnswers.Contains(EPTEvolveResult::Evolved) && After && After->SpeciesId == Species;
			EvolveFlags |= bEvolved ? 2 : 0;
			EvolveFlags |= Stones() == 1 ? 4 : 0;
			int32 MovesBefore = 0;
			int32 MovesAfter = 0;
			bool bKept = After != nullptr;
			for (int32 Slot = 0; After && Slot < PTCreature::NumMoveSlots; ++Slot)
			{
				MovesBefore += EvolveBefore.EquippedMoves[Slot] != 0 ? 1 : 0;
				MovesAfter += After->EquippedMoves[Slot] != 0 ? 1 : 0;
				bKept &= EvolveBefore.EquippedMoves[Slot] == 0 || After->EquippedMoves[Slot] == EvolveBefore.EquippedMoves[Slot];
			}
			EvolveFlags |= bEvolved && bKept && MovesAfter > MovesBefore ? 8 : 0;
			bool bSame = After && After->Origin == EvolveBefore.Origin && After->bShiny == EvolveBefore.bShiny && After->Binding == EvolveBefore.Binding
				&& After->BallType == EvolveBefore.BallType;
			for (int32 Stat = 0; After && Stat < static_cast<int32>(EPTPotentialStat::Count); ++Stat)
			{
				bSame &= After->Potential[Stat] == EvolveBefore.Potential[Stat];
			}
			EvolveFlags |= bEvolved && bSame ? 16 : 0;
		}));
		Runner.AddTask(TaskDo([this]()
		{
			if (GetController())
			{
				GetController()->ConsoleCommand(FString::Printf(TEXT("PTSetTrainerLevel %d"), EvolveLevelBefore), /*bWriteToLog*/ false);
			}
		}));
		Runner.AddTask(TaskWait(S.TargetCommandGap));

		const TCHAR* Names[] = { TEXT("one trainer level short: an honest no, the stone is kept, the creature is the same"),
			TEXT("at the level the data asks the same instance is the new species"), TEXT("one stone was consumed, only by the evolution"),
			TEXT("it kept its moves in their slots and gained moves of the new species"),
			TEXT("its potential, origin, ball, shiny and binding are untouched") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (EvolveFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : FString::Printf(TEXT("no (%d answers)"), EvolveAnswers.Num());
				return bOk;
			});
		}
		break;
	}

	case EStep::MoveUpgrade:
	{
		// M4 (docs/gdd/golpes.md): bot 1's lead has exactly three upgrade points (two from the trainer's level, one
		// bonus). Three upgrades of one move, the third with a path; a fourth is an honest "no points". The bar's two
		// first moves swap and swap back. A refund costs money and gives the points back.
		if (BotIndex != 1)
		{
			break;
		}
		auto OwnState = [this]() -> const APTPlayerState*
		{
			const APTPlayerController* Controller = GetController();
			return Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
		};
		auto Lead = [this, OwnState]() -> const FPTCreatureInstance*
		{
			const APTPlayerState* PS = OwnState();
			return PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->FindRecord(UpgradeCreature) : nullptr;
		};
		auto Level = [OwnState]() { return OwnState() ? OwnState()->GetTrainerLevel() : -1; };
		auto Money = [OwnState]() -> int64 { return OwnState() && OwnState()->GetWallet() ? OwnState()->GetWallet()->GetBalance() : -1; };
		auto CountAnswersOf = [this](EPTMoveChangeResult Result)
		{
			int32 Count = 0;
			for (const EPTMoveChangeResult Answer : UpgradeAnswers)
			{
				Count += Answer == Result ? 1 : 0;
			}
			return Count;
		};
		auto WaitAnswers = [this](int32 Wanted) { return TaskWaitUntil([this, Wanted]() { return UpgradeAnswers.Num() >= Wanted; }, 5.f); };
		UpgradeFlags = 0;
		UpgradeAnswers.Reset();
		UpgradeCreature = FGuid();
		if (APTPlayerController* Controller = GetController(); Controller && !UpgradeHandle.IsValid())
		{
			UpgradeHandle = Controller->OnMoveChangeResult.AddWeakLambda(this, [this](EPTMoveChangeResult Result, int32) { UpgradeAnswers.Add(Result); });
			MovesToggleHandle = Controller->OnMovesToggle.AddWeakLambda(this, [this]() { ++MovesToggles; });
		}
		Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
		AddRecallIfOutTasks();
		Runner.AddTask(TaskWait(GetDefault<UPTCombatSettings>()->InCombatDuration + 0.5f)); // nothing here happens in combat
		Runner.AddTask(TaskDo([this, OwnState, Level, Move = S.UpgradeMove, Other = S.UpgradeOtherMove]()
		{
			const APTPlayerState* PS = OwnState();
			const FPTCreatureInstance* First = PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->FindFirstConscious() : nullptr;
			UpgradeCreature = First ? First->InstanceId : FGuid();
			UpgradeLevelBefore = FMath::Max(Level(), 1);
			UpgradeSpentBefore = First ? PTMoveUpgrades::SpentPoints(*First) : 0;
			// The fixture: the lead has the two moves in its first two slots (the starter does).
			UpgradeFlags |= First && First->EquippedMoves[0] == Move && First->EquippedMoves[1] == Other && UpgradeSpentBefore == 0 ? 1 : 0;
		}));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSetTrainerLevel %d"), S.UpgradeTrainerLevel)));
		Runner.AddTask(TaskWaitUntil([Level, Wanted = S.UpgradeTrainerLevel]() { return Level() == Wanted; }, 5.f));
		Runner.AddTask(TaskDo([this, Money]() { UpgradeMoneyBefore = Money(); }));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveMoney %d"), S.UpgradeMoney)));
		Runner.AddTask(TaskWaitUntil([this, Money, Given = S.UpgradeMoney]() { return Money() >= UpgradeMoneyBefore + Given; }, 5.f));
		Runner.AddTask(TaskExec(TEXT("PTGiveMovePoints 1 1")));
		Runner.AddTask(TaskWaitUntil([Lead]() { return Lead() && Lead()->BonusMovePoints >= 1; }, 5.f));
		Runner.AddTask(TaskDo([this, Money]() { UpgradeMoneyBefore = Money(); }));
		// 0. The input action opens and closes the moves panel (the same action on the three devices).
		Runner.AddTask(TaskDo([this]() { MovesToggles = 0; }));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Moves)));
		Runner.AddTask(TaskWait(0.5f));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Moves)));
		Runner.AddTask(TaskWaitUntil([this]() { return MovesToggles >= 2; }, 3.f));
		Runner.AddTask(TaskDo([this]() { UpgradeFlags |= MovesToggles == 2 ? 64 : 0; }));
		// 1. Three upgrades; the third level has a choice: path A.
		Runner.AddTask(TaskDo([this, Move = S.UpgradeMove]() { GetController()->RequestUpgradeMove(UpgradeCreature, Move); }));
		Runner.AddTask(WaitAnswers(1));
		Runner.AddTask(TaskDo([this, Move = S.UpgradeMove]() { GetController()->RequestUpgradeMove(UpgradeCreature, Move); }));
		Runner.AddTask(WaitAnswers(2));
		Runner.AddTask(TaskDo([this, Move = S.UpgradeMove]() { GetController()->RequestUpgradeMove(UpgradeCreature, Move, EPTMovePath::A); }));
		Runner.AddTask(WaitAnswers(3));
		Runner.AddTask(TaskWaitUntil([Lead, Move = S.UpgradeMove]() { return Lead() && PTMoveUpgrades::GetLevel(*Lead(), Move) == 3; }, 4.f));
		Runner.AddTask(TaskDo([this, Lead, CountAnswersOf, Level, Move = S.UpgradeMove]()
		{
			const FPTCreatureInstance* Record = Lead();
			const FPTMoveProgress* Progress = Record ? PTMoveUpgrades::Find(*Record, Move) : nullptr;
			const bool bDone = CountAnswersOf(EPTMoveChangeResult::Ok) == 3 && Progress && Progress->UpgradeLevel == 3 && Progress->FirstPath == EPTMovePath::A
				&& PTMoveUpgrades::AvailablePoints(*Record, Level(), *GetDefault<UPTMoveUpgradeSettings>()) == 0;
			UpgradeFlags |= bDone ? 2 : 0;
		}));
		// 2. No point left: an honest no, nothing changes.
		Runner.AddTask(TaskDo([this, Move = S.UpgradeMove]() { GetController()->RequestUpgradeMove(UpgradeCreature, Move); }));
		Runner.AddTask(WaitAnswers(4));
		Runner.AddTask(TaskDo([this, Lead, CountAnswersOf, Move = S.UpgradeMove]()
		{
			UpgradeFlags |= CountAnswersOf(EPTMoveChangeResult::NoPoints) == 1 && Lead() && PTMoveUpgrades::GetLevel(*Lead(), Move) == 3 ? 4 : 0;
		}));
		// 3. The bar: slot 1 is the basic attack and stays (ui.md 2.1); the second move goes to the third slot, and back.
		Runner.AddTask(TaskDo([this, Other = S.UpgradeOtherMove]() { GetController()->RequestEquipMove(UpgradeCreature, 0, Other); }));
		Runner.AddTask(WaitAnswers(5));
		Runner.AddTask(TaskDo([this, Other = S.UpgradeOtherMove]() { GetController()->RequestEquipMove(UpgradeCreature, 2, Other); }));
		Runner.AddTask(WaitAnswers(6));
		Runner.AddTask(TaskWaitUntil([Lead, Other = S.UpgradeOtherMove]() { return Lead() && Lead()->EquippedMoves[2] == Other; }, 4.f));
		Runner.AddTask(TaskDo([this, Lead, CountAnswersOf, Move = S.UpgradeMove, Other = S.UpgradeOtherMove]()
		{
			UpgradeFlags |= Lead() && Lead()->EquippedMoves[0] == Move && Lead()->EquippedMoves[2] == Other && CountAnswersOf(EPTMoveChangeResult::FixedSlot) == 1 ? 8 : 0;
		}));
		Runner.AddTask(TaskDo([this, Other = S.UpgradeOtherMove]() { GetController()->RequestEquipMove(UpgradeCreature, 1, Other); }));
		Runner.AddTask(WaitAnswers(7));
		Runner.AddTask(TaskWaitUntil([Lead, Other = S.UpgradeOtherMove]() { return Lead() && Lead()->EquippedMoves[1] == Other; }, 4.f));
		// 4. The refund: the three levels are undone, the money is paid, the points are back.
		Runner.AddTask(TaskDo([this, Move = S.UpgradeMove]() { GetController()->RequestRefundMove(UpgradeCreature, Move); }));
		Runner.AddTask(WaitAnswers(8));
		Runner.AddTask(TaskWaitUntil([Lead, Move = S.UpgradeMove]() { return Lead() && PTMoveUpgrades::GetLevel(*Lead(), Move) == 0; }, 4.f));
		Runner.AddTask(TaskWait(0.5f)); // the wallet replicates
		Runner.AddTask(TaskDo([this, Lead, Money, Level, CountAnswersOf, Move = S.UpgradeMove, Other = S.UpgradeOtherMove]()
		{
			const FPTCreatureInstance* Record = Lead();
			const UPTMoveUpgradeSettings* Rules = GetDefault<UPTMoveUpgradeSettings>();
			const bool bRefunded = Record && PTMoveUpgrades::GetLevel(*Record, Move) == 0 && PTMoveUpgrades::AvailablePoints(*Record, Level(), *Rules) == 3
				&& UpgradeMoneyBefore - Money() == Rules->RefundCostPerLevel * 3;
			UpgradeFlags |= bRefunded ? 16 : 0;
			UpgradeFlags |= Record && Record->EquippedMoves[0] == Move && Record->EquippedMoves[1] == Other && CountAnswersOf(EPTMoveChangeResult::Ok) == 6 ? 32 : 0;
		}));
		Runner.AddTask(TaskDo([this]()
		{
			if (GetController())
			{
				GetController()->ConsoleCommand(FString::Printf(TEXT("PTSetTrainerLevel %d"), UpgradeLevelBefore), /*bWriteToLog*/ false);
			}
		}));
		Runner.AddTask(TaskWait(S.TargetCommandGap));

		const TCHAR* Names[] = { TEXT("fixture: the lead has the two moves in its first slots and no upgrade yet"),
			TEXT("three upgrades of one move, the third on path A, used the creature's three points"),
			TEXT("a fourth upgrade with no point left is an honest no"), TEXT("slot 1 (the basic attack) refused the swap; the second move went to the third slot"),
			TEXT("the refund undid the three levels, cost the money in the table and gave the points back"),
			TEXT("the bar is back as it was and every allowed request was answered Ok"),
			TEXT("the Moves input action opened and closed the moves panel") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (UpgradeFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : FString::Printf(TEXT("no (%d answers)"), UpgradeAnswers.Num());
				return bOk;
			});
		}
		break;
	}

	case EStep::Dex:
	{
		// M4 (Vol. 2 ch. 9 and 11.3). Every bot: a shiny wild creature is shiny on its machine too (replicated once), and
		// nobody receives bot 1's index (owner only). Bot 1: its index already has what it owns as caught; IA_Dex toggles
		// the panel; a shiny it captures is a shiny record and is registered as caught shiny.
		auto AnyShiny = [this, Species = S.TargetSpawnSpecies]()
		{
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It; ++It)
			{
				if (!It->IsPartner() && It->IsShiny() && It->GetSpeciesId() == Species)
				{
					return true;
				}
			}
			return false;
		};
		if (BotIndex != 1)
		{
			DexFlags = 0;
			Runner.AddTask(TaskWaitUntil([this, AnyShiny]() { DexFlags |= AnyShiny() ? 1 : 0; return (DexFlags & 1) != 0; }, 40.f));
			Runner.AddFinalCheck(TEXT("the shiny wild creature is shiny on this machine too"), TEXT("yes"), [this](FString& Actual)
			{
				Actual = (DexFlags & 1) != 0 ? TEXT("yes") : TEXT("no");
				return (DexFlags & 1) != 0;
			});
			Runner.AddFinalCheck(TEXT("this bot receives nothing of bot 1's index (owner only)"), TEXT("0 entries"), [State](FString& Actual)
			{
				const APTPlayerState* Bot1 = State(1);
				const int32 Entries = Bot1 && Bot1->GetDex() ? Bot1->GetDex()->NumSeen() : -1;
				Actual = FString::Printf(TEXT("%d entries"), Entries);
				return Entries == 0;
			});
			break;
		}
		auto OwnDex = [this]() -> const UPTDexComponent*
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			return PS ? PS->GetDex() : nullptr;
		};
		auto Balls = [this, Item = S.CaptureBallItem]()
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			return PS && PS->GetInventory() ? PS->GetInventory()->CountOf(Item) : -1;
		};
		auto Fainted = [this]() { return DexTarget.IsValid() && DexTarget->IsBody(); };
		DexFlags = 0;
		DexToggles = 0;
		DexTarget.Reset();
		if (APTPlayerController* Controller = GetController(); Controller && !DexToggleHandle.IsValid())
		{
			DexToggleHandle = Controller->OnDexToggle.AddWeakLambda(this, [this]() { ++DexToggles; });
		}
		AddRecallIfOutTasks();
		// 1. What the bot owns is registered: its starter's species, and the evolved one from step 4.6.
		Runner.AddTask(TaskDo([this, OwnDex, &S]()
		{
			const UPTDexComponent* Dex = OwnDex();
			DexFlags |= Dex && Dex->IsCaught(S.EvolveFromSpecies) && Dex->IsCaught(S.EvolveToSpecies) && Dex->IsSeen(S.EvolveFromSpecies)
				&& Dex->NumSeen() >= Dex->NumCaught() ? 1 : 0;
			DexFlags |= Dex && !Dex->IsCaughtShiny(S.TargetSpawnSpecies) ? 2 : 0;
		}));
		// 2. The input action opens and closes the panel (the same action on the three devices).
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Dex)));
		Runner.AddTask(TaskWait(0.5f));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Dex)));
		Runner.AddTask(TaskWaitUntil([this]() { return DexToggles >= 2; }, 3.f));
		Runner.AddTask(TaskDo([this]() { DexFlags |= DexToggles == 2 ? 4 : 0; }));
		// 3. A shiny wild creature (staff), fainted, captured: a shiny record, registered as caught shiny.
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		Runner.AddTask(TaskWalkTo([this]() { return Home; })); // away from the dev zone
		Runner.AddTask(TaskWaitUntil([this]()
		{
			const APawn* Pawn = GetController() ? GetController()->GetPawn() : nullptr;
			const float Reach = GetDefault<UPTCreatureSettings>()->CaptureRange * 1.5f;
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Pawn && It; ++It)
			{
				if (It->IsBody() && FVector::Dist(It->GetActorLocation(), Pawn->GetActorLocation()) < Reach)
				{
					return false; // a body left by a step before would compete for the ball
				}
			}
			return Pawn != nullptr;
		}, S.BatteryBodyLifetime + 5.f));
		Runner.AddTask(TaskExec(TEXT("PTForceShiny 1")));
		Runner.AddTask(TaskWait(S.TargetCommandGap));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d"), S.TargetSpawnSpecies)));
		Runner.AddTask(TaskWaitUntil([this, Species = S.TargetSpawnSpecies, Radius = S.TargetSearchRadius]()
		{
			APTCreatureCharacter* Found = FindNearestWild(Species, Radius);
			DexTarget = Found && Found->IsShiny() ? Found : nullptr;
			return DexTarget.IsValid();
		}, 6.f));
		Runner.AddTask(TaskExec(TEXT("PTForceShiny 0")));
		Runner.AddTask(TaskDo([this]()
		{
			DexFlags |= DexTarget.IsValid() ? 8 : 0;
			if (DexTarget.IsValid())
			{
				GetController()->GetTargetSelection()->RequestSelect(DexTarget.Get());
			}
		}));
		Runner.AddTask(TaskWait(S.TargetCommandGap));
		for (int32 Hit = 0; Hit < S.TargetDamageMaxHits; ++Hit)
		{
			Runner.AddTask(TaskDo([this, Power = S.TargetDamagePower]()
			{
				if (DexTarget.IsValid() && !UPTCombatLibrary::IsDead(DexTarget.Get()) && GetController())
				{
					GetController()->ConsoleCommand(FString::Printf(TEXT("PTDamageTarget %.0f Normal"), Power), /*bWriteToLog*/ false);
				}
			}));
			Runner.AddTask(TaskWaitUntil(Fainted, S.TargetCommandGap));
		}
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 1"), S.CaptureBallItem)));
		Runner.AddTask(TaskWaitUntil([Balls]() { return Balls() == 1; }, 6.f));
		Runner.AddTask(TaskExec(TEXT("PTForceCapture 1")));
		Runner.AddTask(TaskWait(S.TargetCommandGap));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::ThrowBall)));
		Runner.AddTask(TaskWaitUntil([OwnDex, Species = S.TargetSpawnSpecies]() { return OwnDex() && OwnDex()->IsCaughtShiny(Species); }, S.CaptureAnswerTimeout));
		Runner.AddTask(TaskExec(TEXT("PTForceCapture 0")));
		Runner.AddTask(TaskDo([this, OwnDex, Species = S.TargetSpawnSpecies]()
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			bool bShinyRecord = false;
			for (const UPTCreatureTeamComponent* List : { PS ? PS->GetCreatureTeam() : nullptr, PS ? PS->GetCreatureDepot() : nullptr })
			{
				for (const FPTCreatureInstance& Record : List ? List->GetRecords() : TArray<FPTCreatureInstance>())
				{
					bShinyRecord |= Record.SpeciesId == Species && Record.bShiny && Record.Origin == EPTCreatureOrigin::Capture;
				}
			}
			DexFlags |= bShinyRecord ? 16 : 0;
			DexFlags |= OwnDex() && OwnDex()->IsCaughtShiny(Species) ? 32 : 0;
		}));

		const TCHAR* Names[] = { TEXT("the index has what bot 1 owns as caught (its starter's species and the evolved one), seen >= caught"),
			TEXT("no shiny of the species was registered before"), TEXT("IA_Dex toggles the panel (two presses, two toggles)"),
			TEXT("PTForceShiny: the spawned wild creature is shiny on the client"), TEXT("the captured shiny is a shiny record"),
			TEXT("the index registers the shiny capture") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (DexFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : TEXT("no");
				return bOk;
			});
		}
		break;
	}

	case EStep::CreatureDepot:
	{
		// M4 (equipe.md §5): away from a depot point a store request is an honest no. At the point the last creature of
		// the team goes to the creature depot whole and the team shrinks; storing goes on until one is left, and that
		// one is refused; everything is withdrawn again and the team is as it was, with the same lead.
		if (BotIndex != 1)
		{
			break;
		}
		auto DepotNpc = Interactable(S.ItemsDepotLabel);
		auto MyState = [this]() -> const APTPlayerState*
		{
			const APTPlayerController* Controller = GetController();
			return Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
		};
		auto TeamRecords = [MyState]() { return MyState() && MyState()->GetCreatureTeam() ? MyState()->GetCreatureTeam()->GetRecords() : TArray<FPTCreatureInstance>(); };
		auto StoredRecords = [MyState]() { return MyState() && MyState()->GetCreatureDepot() ? MyState()->GetCreatureDepot()->GetRecords() : TArray<FPTCreatureInstance>(); };
		auto CountOf = [this](EPTCreatureMoveResult Result)
		{
			int32 Count = 0;
			for (const EPTCreatureMoveResult Answer : DepotMoveAnswers)
			{
				Count += Answer == Result ? 1 : 0;
			}
			return Count;
		};
		DepotFlags = 0;
		DepotMoveAnswers.Reset();
		if (APTPlayerController* Controller = GetController(); Controller && !DepotMoveHandle.IsValid())
		{
			DepotMoveHandle = Controller->OnCreatureMoveResult.AddWeakLambda(this, [this](EPTCreatureMoveResult Result, int32) { DepotMoveAnswers.Add(Result); });
		}
		Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
		AddRecallIfOutTasks();
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		Runner.AddTask(TaskWait(GetDefault<UPTCombatSettings>()->InCombatDuration + 0.5f)); // nothing here happens in combat
		Runner.AddTask(TaskDo([this, TeamRecords, StoredRecords]()
		{
			const TArray<FPTCreatureInstance> Team = TeamRecords();
			DepotTeamBefore = Team.Num();
			DepotCountBefore = StoredRecords().Num();
			DepotLeadBefore = Team.Num() > 0 ? Team[0].InstanceId : FGuid();
			DepotMoved = Team.Num() > 0 ? Team.Last() : FPTCreatureInstance();
			// 1. Away from a depot point: an honest no.
			if (GetController() && DepotMoved.IsValid())
			{
				GetController()->RequestMoveCreature(DepotMoved.InstanceId, /*bToDepot*/ true);
			}
		}));
		Runner.AddTask(TaskWaitUntil([this]() { return DepotMoveAnswers.Num() >= 1; }, 5.f));
		Runner.AddTask(TaskDo([this, TeamRecords, StoredRecords, CountOf]()
		{
			DepotFlags |= DepotTeamBefore >= 2 ? 1 : 0; // the fixture: more than one creature (the steps before left a few)
			DepotFlags |= CountOf(EPTCreatureMoveResult::NotAtDepot) == 1 && TeamRecords().Num() == DepotTeamBefore && StoredRecords().Num() == DepotCountBefore ? 2 : 0;
		}));
		// 2. At the depot point: the last creature is stored whole.
		AddApproachPair(DepotNpc, DepotNpc);
		Runner.AddTask(TaskFocus(DepotNpc));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Interact)));
		Runner.AddTask(TaskWaitUntil([this]() { return GetController() && GetController()->IsDepotOpen(); }, S.InteractAnswerTimeout));
		Runner.AddTask(TaskDo([this]()
		{
			if (GetController() && DepotMoved.IsValid())
			{
				GetController()->RequestMoveCreature(DepotMoved.InstanceId, /*bToDepot*/ true);
			}
		}));
		Runner.AddTask(TaskWaitUntil([this, StoredRecords]() { return StoredRecords().ContainsByPredicate([this](const FPTCreatureInstance& Record) { return Record.InstanceId == DepotMoved.InstanceId; }); }, 5.f));
		Runner.AddTask(TaskDo([this, TeamRecords, StoredRecords]()
		{
			const TArray<FPTCreatureInstance> Stored = StoredRecords();
			const FPTCreatureInstance* Record = Stored.FindByPredicate([this](const FPTCreatureInstance& Entry) { return Entry.InstanceId == DepotMoved.InstanceId; });
			DepotFlags |= Record && *Record == DepotMoved && TeamRecords().Num() == DepotTeamBefore - 1 && Stored.Num() == DepotCountBefore + 1 ? 4 : 0;
		}));
		// 3. Storing goes on until one creature is left; that one stays.
		for (int32 Index = 0; Index < 6; ++Index)
		{
			Runner.AddTask(TaskDo([this, TeamRecords]()
			{
				const TArray<FPTCreatureInstance> Team = TeamRecords();
				if (GetController() && Team.Num() > 1)
				{
					GetController()->RequestMoveCreature(Team.Last().InstanceId, /*bToDepot*/ true);
				}
			}));
			Runner.AddTask(TaskWait(0.6f));
		}
		Runner.AddTask(TaskDo([this, TeamRecords]()
		{
			const TArray<FPTCreatureInstance> Team = TeamRecords();
			if (GetController() && Team.Num() == 1)
			{
				GetController()->RequestMoveCreature(Team[0].InstanceId, /*bToDepot*/ true);
			}
		}));
		Runner.AddTask(TaskWaitUntil([CountOf]() { return CountOf(EPTCreatureMoveResult::LastCreature) >= 1; }, 5.f));
		Runner.AddTask(TaskDo([this, TeamRecords, CountOf]()
		{
			const TArray<FPTCreatureInstance> Team = TeamRecords();
			DepotFlags |= Team.Num() == 1 && Team[0].InstanceId == DepotLeadBefore && CountOf(EPTCreatureMoveResult::LastCreature) == 1 ? 8 : 0;
		}));
		// 4. Everything comes back, the last stored first.
		for (int32 Index = 0; Index < 6; ++Index)
		{
			Runner.AddTask(TaskDo([this, StoredRecords]()
			{
				const TArray<FPTCreatureInstance> Stored = StoredRecords();
				if (GetController() && Stored.Num() > DepotCountBefore)
				{
					GetController()->RequestMoveCreature(Stored.Last().InstanceId, /*bToDepot*/ false);
				}
			}));
			Runner.AddTask(TaskWait(0.6f));
		}
		Runner.AddTask(TaskDo([this, TeamRecords, StoredRecords]()
		{
			const TArray<FPTCreatureInstance> Team = TeamRecords();
			const bool bBack = Team.Num() == DepotTeamBefore && StoredRecords().Num() == DepotCountBefore && Team[0].InstanceId == DepotLeadBefore
				&& Team.ContainsByPredicate([this](const FPTCreatureInstance& Record) { return Record == DepotMoved; });
			DepotFlags |= bBack ? 16 : 0;
		}));
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));

		const TCHAR* Names[] = { TEXT("fixture: bot 1 has more than one creature"), TEXT("away from a depot point a store request is an honest no"),
			TEXT("at the depot point the creature is stored whole: the same record, the team one smaller"),
			TEXT("the last creature of the team can't be stored"), TEXT("everything was withdrawn: the team is as it was, with the same lead") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (DepotFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : FString::Printf(TEXT("no (%d answers)"), DepotMoveAnswers.Num());
				return bOk;
			});
		}
		break;
	}

	case EStep::Swap:
	{
		// The party bar's swap (equipe.md §2): F2 releases slot 2; F3 at once is ignored (the swap cooldown, a game rule,
		// not an invalid request); F3 after the cooldown swaps.
		auto PartyKey = [this](int32 Index)
		{
			return [this, Index]() -> const UInputAction*
			{
				const APTPlayerController* Controller = GetController();
				const UPTInputConfig* Config = Controller ? Controller->GetInputConfig() : nullptr;
				return Config && Config->PartySlots.IsValidIndex(Index) ? Config->PartySlots[Index].Get() : nullptr;
			};
		};
		auto ActiveIs = [this](int32 Index)
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
			const TArray<FPTCreatureInstance> Records = Team ? Team->GetRecords() : TArray<FPTCreatureInstance>();
			return Records.IsValidIndex(Index) && PS->GetActiveInstanceId() == Records[Index].InstanceId && FindOwnPartner() != nullptr;
		};
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
			Runner.AddTask(TaskWait(S.MovesCommandGap));
			AddRecallIfOutTasks();
			Runner.AddTask(TaskPress(PartyKey(1)));
			Runner.AddTask(TaskWaitUntil([this, ActiveIs]() { StepFlags[0] = ActiveIs(1); return StepFlags[0]; }, 6.f));
			Runner.AddTask(TaskPress(PartyKey(2))); // at once: inside the swap cooldown
			Runner.AddTask(TaskWait(S.MovesCommandGap));
			Runner.AddTask(TaskDo([this, ActiveIs]() { StepFlags[1] = ActiveIs(1); }));
			Runner.AddTask(TaskWait(GetDefault<UPTCreatureSettings>()->PartnerSwapCooldown));
			Runner.AddTask(TaskPress(PartyKey(2)));
			Runner.AddTask(TaskWaitUntil([this, ActiveIs]() { StepFlags[2] = ActiveIs(2); return StepFlags[2]; }, 6.f));
			AddRecallIfOutTasks();

			Runner.AddFinalCheck(TEXT("F2 releases team slot 2"), TEXT("slot 2 out"), [this](FString& Actual)
			{
				Actual = StepFlags[0] ? TEXT("slot 2 out") : TEXT("not out");
				return StepFlags[0];
			});
			Runner.AddFinalCheck(TEXT("F3 at once is ignored (the swap cooldown)"), TEXT("slot 2 still out"), [this](FString& Actual)
			{
				Actual = StepFlags[1] ? TEXT("slot 2 still out") : TEXT("it swapped");
				return StepFlags[1];
			});
			Runner.AddFinalCheck(TEXT("F3 after the cooldown swaps to slot 3"), TEXT("slot 3 out"), [this](FString& Actual)
			{
				Actual = StepFlags[2] ? TEXT("slot 3 out") : TEXT("not out");
				return StepFlags[2];
			});
		}
		break;
	}

	case EStep::DebugRateLimit:
	{
		const FPTTestStaffCommand* Mash = BotIndex == 1 ? &S.HealMash : (BotIndex == 2 ? &S.DyeMash : nullptr);
		if (Mash)
		{
			Runner.AddTask(TaskWait(S.DebugRefillWait));
			Runner.AddTask(TaskDo([this, Command = Mash->Command, Count = S.DebugMashCount]()
			{
				APTPlayerController* Controller = GetController();
				for (int32 Index = 0; Controller && Index < Count; ++Index)
				{
					Controller->ConsoleCommand(Command, /*bWriteToLog*/ false);
				}
				UE_LOG(LogPTTest, Display, TEXT("Bot %d: %s x%d"), BotIndex, *Command, Count);
			}));
			Runner.AddTask(TaskWait(S.DebugLateCallWait));
			Runner.AddTask(TaskExec(Mash->Command));
			Runner.AddTask(TaskWait(1.f));
		}
		break;
	}

	case EStep::SeasonPass:
	{
		Runner.AddTask([this]()
		{
			const APTPlayerState* PS = GetController()->GetPlayerState<APTPlayerState>();
			const FPTSeasonPassDef* Season = GetDefault<UPTSeasonPassSettings>()->Active(FDateTime::UtcNow());
			return PS && Season && PS->GetSeasonPass()->Xp(Season->SeasonId) >= 100;
		});
		Runner.AddTask(TaskDo([this]()
		{
			const FPTSeasonPassDef* Season = GetDefault<UPTSeasonPassSettings>()->Active(FDateTime::UtcNow());
			GetController()->ServerPassClaim(Season->SeasonId, 1);
		}));
		Runner.AddTask([this]()
		{
			const APTPlayerState* PS = GetController()->GetPlayerState<APTPlayerState>();
			const FPTSeasonPassDef* Season = GetDefault<UPTSeasonPassSettings>()->Active(FDateTime::UtcNow());
			return PS && Season && PS->GetSeasonPass()->Claimed(Season->SeasonId, 1);
		});
		Runner.AddTask(TaskWait(0.7f));
		Runner.AddTask(TaskDo([this]()
		{
			const FPTSeasonPassDef* Season = GetDefault<UPTSeasonPassSettings>()->Active(FDateTime::UtcNow());
			GetController()->ServerPassClaim(Season->SeasonId, 1);
		}));
		Runner.AddTask(TaskWait(1.f));
		Runner.AddFinalCheck(TEXT("owner receives the reward item"), TEXT("5 potions"), [this](FString& Actual)
		{
			const APTPlayerState* PS = GetController()->GetPlayerState<APTPlayerState>();
			int32 Count = 0;
			for (const FPTItemInstance& Item : PS->GetInventory()->GetItems())
			{
				Count += Item.ItemId == 1 ? Item.Count : 0;
			}
			Actual = FString::FromInt(Count);
			return Count == 5;
		});
		break;
	}
	case EStep::Quests:
	{
		// M8 (missoes.md): the game tells a character's quests what happened; an open quest moves, a finished one pays at
		// once and opens the next; a quest that is not open yet does not count; only the owner receives its quests.
		// Bot 1 (staff) says what happened with PTQuestEvent, exactly what the game's own hooks call.
		auto QuestsOf = [State](int32 Bot) -> const UPTQuestComponent*
		{
			const APTPlayerState* PS = State(Bot);
			return PS ? PS->GetQuests() : nullptr;
		};
		if (BotIndex != 1)
		{
			Runner.AddTask(TaskWait(9.f));
			Runner.AddFinalCheck(TEXT("bot 1's quests never reach another player"), TEXT("0 states"), [QuestsOf](FString& Actual)
			{
				const UPTQuestComponent* Theirs = QuestsOf(1);
				Actual = Theirs ? FString::Printf(TEXT("%d states"), Theirs->GetStates().Num()) : TEXT("no component");
				return Theirs && Theirs->GetStates().Num() == 0;
			});
			Runner.AddFinalCheck(TEXT("what bot 1 did moved nobody else's quests"), TEXT("MeetProfessor open"), [this, QuestsOf](FString& Actual)
			{
				const UPTQuestComponent* Mine = QuestsOf(BotIndex);
				Actual = Mine && !Mine->IsDone(TEXT("MeetProfessor")) ? TEXT("MeetProfessor open") : TEXT("done or no component");
				return Mine && !Mine->IsDone(TEXT("MeetProfessor"));
			});
			break;
		}
		auto Mine = [this, QuestsOf]() { return QuestsOf(BotIndex); };
		auto Bag = [this, State]() -> const UPTInventoryComponent*
		{
			const APTPlayerState* PS = State(BotIndex);
			return PS ? PS->GetInventory() : nullptr;
		};
		auto Money = [this, State]() -> int64
		{
			const APTPlayerState* PS = State(BotIndex);
			return PS && PS->GetWallet() ? PS->GetWallet()->GetBalance() : -1;
		};
		auto FirstMain = [Mine]() -> FString
		{
			const TArray<const FPTQuestDef*> Open = Mine() ? Mine()->GetOpen(EPTQuestKind::Main) : TArray<const FPTQuestDef*>();
			return Open.Num() > 0 ? Open[0]->Id.ToString() : TEXT("none");
		};
		Runner.AddCheck(TEXT("the story starts with the professor"), TEXT("MeetProfessor"), [FirstMain](FString& Actual)
		{
			Actual = FirstMain();
			return Actual == TEXT("MeetProfessor");
		});
		Runner.AddTask(TaskDo([this, Mine, Bag, Money]()
		{
			QuestBallsBefore = Bag() ? Bag()->CountOf(10) : 0;
			QuestDefeatsBefore = Mine() ? Mine()->GetCount(TEXT("AchDefeat200")) : 0;
		}));
		// A happening for a quest that is not open yet moves nothing.
		Runner.AddTask(TaskExec(TEXT("PTQuestEvent Event Starter 1")));
		Runner.AddTask(TaskWait(1.f));
		Runner.AddCheck(TEXT("the second quest does not move before the first is done"), TEXT("FirstPartner 0, not done"), [Mine](FString& Actual)
		{
			const bool bFine = Mine() && !Mine()->IsDone(TEXT("FirstPartner")) && Mine()->GetCount(TEXT("FirstPartner")) == 0;
			Actual = bFine ? TEXT("FirstPartner 0, not done") : TEXT("it moved");
			return bFine;
		});
		Runner.AddCheck(TEXT("...but the achievement for the same happening is done"), TEXT("AchFirstSteps done"), [Mine](FString& Actual)
		{
			Actual = Mine() && Mine()->IsDone(TEXT("AchFirstSteps")) ? TEXT("AchFirstSteps done") : TEXT("not done");
			return Mine() && Mine()->IsDone(TEXT("AchFirstSteps"));
		});
		Runner.AddTask(TaskExec(TEXT("PTQuestEvent Talk Professor 1")));
		Runner.AddTask(TaskWait(1.f));
		Runner.AddCheck(TEXT("talking to the professor finishes the first quest and opens the second"), TEXT("FirstPartner"), [FirstMain](FString& Actual)
		{
			Actual = FirstMain();
			return Actual == TEXT("FirstPartner");
		});
		Runner.AddTask(TaskExec(TEXT("PTQuestEvent Event Starter 1")));
		Runner.AddTask(TaskWait(1.f));
		Runner.AddCheck(TEXT("the first creature finishes the second quest; it pays 5 balls"), TEXT("LeaveTown, +5 balls"), [this, FirstMain, Bag](FString& Actual)
		{
			const int32 Gained = (Bag() ? Bag()->CountOf(10) : 0) - QuestBallsBefore;
			Actual = FString::Printf(TEXT("%s, +%d balls"), *FirstMain(), Gained);
			return Actual == TEXT("LeaveTown, +5 balls");
		});
		// Defeats: the achievement counts them, the story's quest about defeats is not open yet.
		Runner.AddTask(TaskExec(TEXT("PTQuestEvent Defeat 4 2")));
		Runner.AddTask(TaskWait(1.f));
		Runner.AddCheck(TEXT("two defeats count for the achievement, not for a quest still closed"), TEXT("+2, RouteCleanup 0"), [this, Mine](FString& Actual)
		{
			Actual = FString::Printf(TEXT("+%d, RouteCleanup %d"), Mine() ? Mine()->GetCount(TEXT("AchDefeat200")) - QuestDefeatsBefore : -1, Mine() ? Mine()->GetCount(TEXT("RouteCleanup")) : -1);
			return Actual == TEXT("+2, RouteCleanup 0");
		});
		// A place: standing on the test map is not Route 1 (the server looks every second).
		Runner.AddTask(TaskWait(2.5f));
		Runner.AddCheck(TEXT("standing somewhere else does not finish a quest about a place"), TEXT("LeaveTown"), [FirstMain](FString& Actual)
		{
			Actual = FirstMain();
			return Actual == TEXT("LeaveTown");
		});
		Runner.AddTask(TaskDo([this, Bag, Money]()
		{
			QuestPotionsBefore = Bag() ? Bag()->CountOf(1) : 0;
			QuestMoneyBefore = Money();
		}));
		Runner.AddTask(TaskExec(TEXT("PTQuestEvent Reach L_Starter 1")));
		Runner.AddTask(TaskWait(1.f));
		Runner.AddTask(TaskExec(TEXT("PTQuestEvent Defeat 4 5")));
		Runner.AddTask(TaskWait(1.2f));
		// The money is the quest's own number (the economy changes as data: this check must not carry a copy of it).
		const FPTQuestDef* Cleanup = GetDefault<UPTQuestSettings>()->Find(TEXT("RouteCleanup"));
		const FString QuestExpected = FString::Printf(TEXT("+3 potions, +%lld money, RouteCleanup done"), Cleanup ? Cleanup->RewardMoney : -1);
		Runner.AddFinalCheck(TEXT("reaching the route pays 3 potions; five defeats finish the next and pay its money"), QuestExpected,
			[this, Mine, Bag, Money, QuestExpected](FString& Actual)
		{
			Actual = FString::Printf(TEXT("+%d potions, +%lld money, RouteCleanup %s"), (Bag() ? Bag()->CountOf(1) : 0) - QuestPotionsBefore, Money() - QuestMoneyBefore,
				Mine() && Mine()->IsDone(TEXT("RouteCleanup")) ? TEXT("done") : TEXT("open"));
			return Actual == QuestExpected;
		});
		break;
	}

	case EStep::Shots:
		BuildShotsStep();
		break;

	case EStep::Panels:
	{
		// The moves panel and the bag through the gamepad (controles.md "List panels"): with the input type on gamepad,
		// IA_Moves opens the panel, the right stick walks its lines and IA_Interact uses them: a move is selected, put
		// in another slot and upgraded, exactly as a player's hands would. Then the bag: the stick and Interact move an
		// item. Mouse and touch click the same lines (unit tests cover the lines themselves).
		if (BotIndex != 1)
		{
			break;
		}
		auto MyState = [this]() -> const APTPlayerState*
		{
			const APTPlayerController* Controller = GetController();
			return Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
		};
		auto Record = [this, MyState]() -> const FPTCreatureInstance*
		{
			const APTPlayerState* PS = MyState();
			return PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->FindRecord(PanelCreature) : nullptr;
		};
		auto Panel = [this]() -> UPTMovesWidget*
		{
			for (TObjectIterator<UPTMovesWidget> It; It; ++It)
			{
				if (It->GetOwningPlayer() == GetController() && It->GetWorld() == GetWorld())
				{
					return *It;
				}
			}
			return nullptr;
		};
		auto SetGamepad = [this](bool bGamepad)
		{
			const APTPlayerController* Controller = GetController();
			if (UCommonInputSubsystem* Input = UCommonInputSubsystem::Get(Controller ? Controller->GetLocalPlayer() : nullptr))
			{
				Input->SetCurrentInputType(bGamepad ? ECommonInputType::Gamepad : ECommonInputType::MouseAndKeyboard);
			}
		};
		// Walks the gamepad's line to the first row that Wanted accepts (one stick push per call), then uses it.
		auto AddUseRowTasks = [this, Panel, Stick = ActionOf(&UPTInputConfig::SwitchTarget), Use = ActionOf(&UPTInputConfig::Interact)](TFunction<bool(const FPTMovesRow&)> Wanted)
		{
			auto Find = [Panel, Wanted]()
			{
				const UPTMovesWidget* Widget = Panel();
				return Widget ? Widget->GetRows().IndexOfByPredicate(Wanted) : INDEX_NONE;
			};
			for (int32 Push = 0; Push < 16; ++Push)
			{
				Runner.AddTask(TaskDo([this, Panel, Find, Stick]()
				{
					const UPTMovesWidget* Widget = Panel();
					const int32 Index = Find();
					if (Widget && Index != INDEX_NONE && Index != Widget->GetHighlight())
					{
						// Up on the stick is the line above (Y > 0).
						InjectAction(Stick(), FVector(0.f, Index < Widget->GetHighlight() ? 1.f : -1.f, 0.f));
					}
				}));
				Runner.AddTask(TaskWait(0.1f));
			}
			Runner.AddTask(TaskDo([this, Panel, Find, Use]()
			{
				const UPTMovesWidget* Widget = Panel();
				if (Widget && Find() != INDEX_NONE && Find() == Widget->GetHighlight())
				{
					InjectAction(Use(), FVector(1.f, 0.f, 0.f));
				}
			}));
			Runner.AddTask(TaskWait(0.3f));
		};
		PanelFlags = 0;
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
		AddRecallIfOutTasks();
		Runner.AddTask(TaskWait(GetDefault<UPTCombatSettings>()->InCombatDuration + 0.5f)); // the bar is chosen out of combat
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		Runner.AddTask(TaskDo([this, MyState]()
		{
			const APTPlayerState* PS = MyState();
			const FPTCreatureInstance* First = PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->FindFirstConscious() : nullptr;
			PanelCreature = First ? First->InstanceId : FGuid();
			PanelLevelBefore = PS ? FMath::Max(PS->GetTrainerLevel(), 1) : 1;
		}));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSetTrainerLevel %d"), S.PanelTrainerLevel)));
		Runner.AddTask(TaskWaitUntil([MyState, Wanted = S.PanelTrainerLevel]() { return MyState() && MyState()->GetTrainerLevel() == Wanted; }, 5.f));

		// 1. On the gamepad the input action opens the panel on the lead, with one line per move it knows.
		Runner.AddTask(TaskDo([SetGamepad]() { SetGamepad(true); }));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Moves)));
		Runner.AddTask(TaskWaitUntil([Panel, Move = S.PanelMove]()
		{
			const UPTMovesWidget* Widget = Panel();
			return Widget && Widget->IsOpen() && Widget->GetRows().ContainsByPredicate([Move](const FPTMovesRow& Row) { return Row.Action == EPTMovesRowAction::SelectMove && Row.MoveId == Move; });
		}, 6.f));
		Runner.AddTask(TaskDo([this, Panel, Record, Move = S.PanelMove]()
		{
			const UPTMovesWidget* Widget = Panel();
			const FPTCreatureInstance* Lead = Record();
			PanelFlags |= Widget && Widget->IsOpen() && GetController() && GetController()->IsUsingGamepad() && Lead ? 1 : 0;
			PanelUpgradesBefore = Lead ? PTMoveUpgrades::GetLevel(*Lead, Move) : 0;
			// The slot the move will be sent to: the last one it is not in.
			PanelSlot = Lead && Lead->EquippedMoves[UPTMoveUpgradeSettings::NumEquippedSlots() - 1] != Move ? UPTMoveUpgradeSettings::NumEquippedSlots() - 1 : PTCreature::NumMoveSlots - 2;
		}));
		// 2. The stick reaches the move's line and Interact opens its own lines.
		AddUseRowTasks([Move = S.PanelMove](const FPTMovesRow& Row) { return Row.Action == EPTMovesRowAction::SelectMove && Row.MoveId == Move; });
		Runner.AddTask(TaskDo([this, Panel, Move = S.PanelMove]()
		{
			const UPTMovesWidget* Widget = Panel();
			PanelFlags |= Widget && Widget->GetRows().ContainsByPredicate([Move](const FPTMovesRow& Row) { return Row.Action == EPTMovesRowAction::Equip && Row.MoveId == Move; }) ? 2 : 0;
		}));
		// 3. "Put in slot N": the server equips it there.
		AddUseRowTasks([this, Move = S.PanelMove](const FPTMovesRow& Row) { return Row.Action == EPTMovesRowAction::Equip && Row.MoveId == Move && Row.Slot == PanelSlot; });
		Runner.AddTask(TaskWaitUntil([this, Record, Move = S.PanelMove]() { return Record() && PanelSlot != INDEX_NONE && Record()->EquippedMoves[PanelSlot] == Move; }, 5.f));
		Runner.AddTask(TaskDo([this, Record, Move = S.PanelMove]()
		{
			PanelFlags |= Record() && PanelSlot != INDEX_NONE && Record()->EquippedMoves[PanelSlot] == Move ? 4 : 0;
		}));
		Runner.AddTask(TaskWait(0.6f)); // the panel redraws on its timer
		// 4. "Upgrade" (or its path A where the level has a choice): one more level.
		AddUseRowTasks([Move = S.PanelMove](const FPTMovesRow& Row)
		{
			return Row.MoveId == Move && (Row.Action == EPTMovesRowAction::Upgrade || Row.Action == EPTMovesRowAction::UpgradeA);
		});
		Runner.AddTask(TaskWaitUntil([this, Record, Move = S.PanelMove]() { return Record() && PTMoveUpgrades::GetLevel(*Record(), Move) == PanelUpgradesBefore + 1; }, 5.f));
		Runner.AddTask(TaskDo([this, Record, Move = S.PanelMove]()
		{
			PanelFlags |= Record() && PTMoveUpgrades::GetLevel(*Record(), Move) == PanelUpgradesBefore + 1 ? 8 : 0;
		}));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Moves)));
		Runner.AddTask(TaskWaitUntil([Panel]() { return Panel() && !Panel()->IsOpen(); }, 3.f));

		// 5. The bag on the gamepad: the first line is the potion; Interact sends it to the backpack, like a click.
		auto ItemIn = [MyState](int32 ItemId, EPTContainerKind Kind)
		{
			const UPTInventoryComponent* Inventory = MyState() ? MyState()->GetInventory() : nullptr;
			return Inventory && Inventory->GetItems().ContainsByPredicate([ItemId, Kind](const FPTItemInstance& Item) { return Item.ItemId == ItemId && Item.Location.Kind == Kind; });
		};
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 1"), S.ItemsStackItem)));
		Runner.AddTask(TaskWaitUntil([ItemIn, Item = S.ItemsStackItem]() { return ItemIn(Item, EPTContainerKind::Bag); }, 5.f));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 1"), S.ItemsBackpackItem)));
		Runner.AddTask(TaskWaitUntil([ItemIn, Item = S.ItemsBackpackItem]() { return ItemIn(Item, EPTContainerKind::Bag); }, 5.f));
		auto Bag = [this]() -> UPTBagWidget*
		{
			for (TObjectIterator<UPTBagWidget> It; It; ++It)
			{
				if (It->GetOwningPlayer() == GetController() && It->GetWorld() == GetWorld())
				{
					return *It;
				}
			}
			return nullptr;
		};
		// The potion's own line (not its "use" line): a click there sends it to the backpack.
		auto PotionLine = [Bag, MyState, Item = S.ItemsStackItem]()
		{
			const UPTBagWidget* Widget = Bag();
			const UPTInventoryComponent* Inventory = MyState() ? MyState()->GetInventory() : nullptr;
			const FPTItemInstance* Potion = Inventory ? Inventory->GetItems().FindByPredicate([Item](const FPTItemInstance& Entry) { return Entry.ItemId == Item; }) : nullptr;
			return Widget && Potion ? Widget->GetRows().IndexOfByPredicate([Potion](const FPTBagRow& Row)
			{
				return Row.InstanceId == Potion->InstanceId && Row.bClickable && !Row.bUse && !Row.bEvolve;
			}) : INDEX_NONE;
		};
		Runner.AddTask(TaskDo([this, Bag, Open = ActionOf(&UPTInputConfig::Bag)]()
		{
			if (Bag() && !Bag()->IsOpen()) // an earlier step may have left it open: the action toggles
			{
				InjectAction(Open(), FVector(1.f, 0.f, 0.f));
			}
		}));
		Runner.AddTask(TaskWaitUntil([PotionLine]() { return PotionLine() != INDEX_NONE; }, 5.f));
		for (int32 Push = 0; Push < 24; ++Push)
		{
			Runner.AddTask(TaskDo([this, Bag, PotionLine, Stick = ActionOf(&UPTInputConfig::SwitchTarget)]()
			{
				const UPTBagWidget* Widget = Bag();
				const int32 Index = PotionLine();
				if (Widget && Index != INDEX_NONE && Index != Widget->GetHighlight())
				{
					InjectAction(Stick(), FVector(0.f, Index < Widget->GetHighlight() ? 1.f : -1.f, 0.f));
				}
			}));
			Runner.AddTask(TaskWait(0.1f));
		}
		Runner.AddTask(TaskDo([this, Bag, PotionLine, Use = ActionOf(&UPTInputConfig::Interact)]()
		{
			if (Bag() && PotionLine() != INDEX_NONE && PotionLine() == Bag()->GetHighlight())
			{
				InjectAction(Use(), FVector(1.f, 0.f, 0.f));
			}
		}));
		Runner.AddTask(TaskWaitUntil([ItemIn, Item = S.ItemsStackItem]() { return ItemIn(Item, EPTContainerKind::Backpack); }, 5.f));
		Runner.AddTask(TaskDo([this, ItemIn, Item = S.ItemsStackItem]() { PanelFlags |= ItemIn(Item, EPTContainerKind::Backpack) ? 16 : 0; }));
		Runner.AddTask(TaskDo([this, Bag, Close = ActionOf(&UPTInputConfig::Bag)]()
		{
			if (Bag() && Bag()->IsOpen())
			{
				InjectAction(Close(), FVector(1.f, 0.f, 0.f));
			}
		}));
		Runner.AddTask(TaskWait(0.3f));

		// Back to how it was: keyboard and mouse, the trainer's level, an empty bag.
		Runner.AddTask(TaskDo([this, SetGamepad]()
		{
			SetGamepad(false);
			if (GetController())
			{
				GetController()->ConsoleCommand(FString::Printf(TEXT("PTSetTrainerLevel %d"), PanelLevelBefore), /*bWriteToLog*/ false);
			}
		}));
		Runner.AddTask(TaskWait(S.TargetCommandGap));
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		Runner.AddTask(TaskWait(S.TargetCommandGap));

		const TCHAR* Names[] = { TEXT("on the gamepad, the Moves action opened the panel on the lead creature"),
			TEXT("the stick reached the move's line and Interact opened its own lines"),
			TEXT("\"put in slot\" from the panel equipped the move in that slot"),
			TEXT("\"upgrade\" from the panel gave the move one more level"),
			TEXT("the bag on the gamepad: Interact on the potion's line sent it to the backpack") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (PanelFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : FString::Printf(TEXT("no (flags %d, slot %d)"), PanelFlags, PanelSlot);
				return bOk;
			});
		}
		break;
	}

	case EStep::PartnerOrders:
	{
		// M4 (Vol. 2 ch. 6.3): Stay / Come back through IA_PartnerStay, then the automatic Attack. The server turns
		// bAutoBasicAttack on for this step only: one commanded Attack, then the partner goes on by itself until the
		// selection is dropped.
		if (BotIndex != 1)
		{
			break;
		}
		auto HealthOf = [](const AActor* Actor) -> float
		{
			const IAbilitySystemInterface* Body = Cast<IAbilitySystemInterface>(Actor);
			const UAbilitySystemComponent* ASC = Body ? Body->GetAbilitySystemComponent() : nullptr;
			return ASC ? ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) : -1.f;
		};
		auto Heard = [this](EPTPartnerNotice Notice) { return OrderNotices.Num() > 0 && OrderNotices.Last() == static_cast<uint8>(Notice); };
		auto DistanceToPartner = [this]() -> float
		{
			const APTCreatureCharacter* Partner = FindOwnPartner();
			const APawn* Body = GetController() ? GetController()->GetPawn() : nullptr;
			return Partner && Body ? FVector::Dist2D(Partner->GetActorLocation(), Body->GetActorLocation()) : -1.f;
		};
		auto Stay = ActionOf(&UPTInputConfig::PartnerStay);
		auto Attack = [this]() -> const UInputAction*
		{
			const APTPlayerController* Controller = GetController();
			const UPTInputConfig* Config = Controller ? Controller->GetInputConfig() : nullptr;
			return Config && Config->Skills.IsValidIndex(0) ? Config->Skills[0].Get() : nullptr;
		};
		OrderNotices.Reset();
		OrderTarget.Reset();
		OrderDrift = OrderAway = OrderBack = -1.f;
		OrderCommands = 0;
		OrderSeen = 0;
		for (float& Health : OrderHealth)
		{
			Health = -1.f;
		}
		if (APTPlayerController* Controller = GetController(); Controller && !OrderNoticeHandle.IsValid())
		{
			OrderNoticeHandle = Controller->OnPartnerNotice.AddWeakLambda(this, [this](EPTPartnerNotice Notice) { OrderNotices.Add(static_cast<uint8>(Notice)); });
		}
		const float Side = Home.Y <= 0.f ? -1.f : 1.f;
		const FVector Away = Home + FVector(0.f, Side * S.OrderWalkDistance, 0.f);
		const float FollowLimit = GetDefault<UPTCreatureSettings>()->FollowStartDistance + S.PartnerFollowMargin;

		auto DropSelection = [this]()
		{
			// A selected creature draws the partner to it instead of to its trainer (the follow's own rule): this part runs
			// with nothing selected, and the log says what was.
			APTPlayerController* Controller = GetController();
			AActor* Selected = Controller ? Controller->GetTargetSelection()->GetSelected() : nullptr;
			if (Selected)
			{
				UE_LOG(LogPTTest, Display, TEXT("Bot %d: PartnerOrders drops the selection of %s (%.0f cm away)"), BotIndex, *Selected->GetName(),
					Controller->GetPawn() ? FVector::Dist2D(Selected->GetActorLocation(), Controller->GetPawn()->GetActorLocation()) : -1.f);
				Controller->GetTargetSelection()->RequestSelect(nullptr);
			}
			return Selected == nullptr;
		};
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
		AddRecallIfOutTasks();
		Runner.AddTask(TaskWaitUntil(DropSelection, 3.f));
		// No partner out: an honest no.
		Runner.AddTask(TaskPress(Stay));
		Runner.AddTask(TaskWaitUntil([Heard]() { return Heard(EPTPartnerNotice::NoPartnerOut); }, 4.f));
		Runner.AddTask(TaskDo([this, Heard]() { StepFlags[0] = Heard(EPTPartnerNotice::NoPartnerOut); }));
		// Released and told to stay: the trainer walks away, the partner doesn't.
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::TogglePartner)));
		Runner.AddTask(TaskWaitUntil([this]() { return FindOwnPartner() != nullptr; }, 6.f));
		Runner.AddTask(TaskWait(2.f));
		Runner.AddTask(TaskPress(Stay));
		Runner.AddTask(TaskWaitUntil([Heard]() { return Heard(EPTPartnerNotice::Staying); }, 4.f));
		Runner.AddTask(TaskDo([this, Heard]()
		{
			StepFlags[1] = Heard(EPTPartnerNotice::Staying);
			const APTCreatureCharacter* Partner = FindOwnPartner();
			OrderStaySpot = Partner ? Partner->GetActorLocation() : FVector::ZeroVector;
		}));
		Runner.AddTask(TaskWaitUntil([this]()
		{
			OrderSeen |= GetController() && GetController()->GetPartnerOrder() == EPTPartnerOrder::Stay ? 1 : 0;
			return (OrderSeen & 1) != 0;
		}, 3.f));
		Runner.AddTask(TaskWalkTo([Away]() { return Away; }));
		Runner.AddTask(TaskWait(S.PartnerSettleSeconds));
		Runner.AddTask(TaskDo([this, DistanceToPartner]()
		{
			const APTCreatureCharacter* Partner = FindOwnPartner();
			OrderDrift = Partner ? FVector::Dist2D(Partner->GetActorLocation(), OrderStaySpot) : -1.f;
			OrderAway = DistanceToPartner();
		}));
		// The same button again: it comes back.
		Runner.AddTask(TaskWaitUntil(DropSelection, 3.f));
		Runner.AddTask(TaskPress(Stay));
		Runner.AddTask(TaskWaitUntil([Heard]() { return Heard(EPTPartnerNotice::Following); }, 4.f));
		Runner.AddTask(TaskDo([this, Heard]() { StepFlags[2] = Heard(EPTPartnerNotice::Following); }));
		Runner.AddTask(TaskWaitUntil([DistanceToPartner, DropSelection, FollowLimit]()
		{
			DropSelection();
			const float Distance = DistanceToPartner();
			return Distance >= 0.f && Distance <= FollowLimit;
		}, 10.f));
		Runner.AddTask(TaskWait(1.f));
		Runner.AddTask(TaskDo([this, DistanceToPartner]() { OrderBack = DistanceToPartner(); }));

		// The automatic Attack: one command, then none.
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		Runner.AddTask(TaskWait(S.PartnerSettleSeconds));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d"), S.TargetSpawnSpecies)));
		Runner.AddTask(TaskWait(S.MovesCommandGap * 2.f));
		Runner.AddTask(TaskDo([this, Species = S.TargetSpawnSpecies, Radius = S.TargetSearchRadius, HealthOf]()
		{
			OrderTarget = FindNearestWild(Species, Radius);
			if (OrderTarget.IsValid() && GetController())
			{
				OrderHealth[0] = HealthOf(OrderTarget.Get());
				GetController()->GetTargetSelection()->RequestSelect(OrderTarget.Get());
			}
		}));
		Runner.AddTask(TaskWaitUntil([this]() { return GetController() && OrderTarget.IsValid() && GetController()->GetTargetSelection()->GetSelected() == OrderTarget.Get(); }, 4.f));
		Runner.AddTask(TaskPress(Attack));
		Runner.AddTask(TaskDo([this]() { ++OrderCommands; }));
		// The first hit may miss (accuracy): the automatic Attack lands one sooner or later, with no second command.
		Runner.AddTask(TaskWaitUntil([this, HealthOf]() { return HealthOf(OrderTarget.Get()) < OrderHealth[0] - 0.5f; }, 10.f));
		Runner.AddTask(TaskDo([this, HealthOf]() { OrderHealth[1] = HealthOf(OrderTarget.Get()); }));
		// Watched for the whole window, not at one instant: the state is a replicated property and arrives on its own time.
		Runner.AddTask(TaskWaitUntil([this]()
		{
			OrderSeen |= GetController() && GetController()->GetPartnerOrder() == EPTPartnerOrder::Attack ? 2 : 0;
			for (TActorIterator<APTSelectionRing> It(GetWorld()); It; ++It)
			{
				OrderSeen |= It->IsEngaged() && It->GetAttachParentActor() == OrderTarget.Get() ? 4 : 0;
			}
			return false;
		}, S.OrderAutoSeconds));
		Runner.AddTask(TaskDo([this, HealthOf]() { OrderHealth[2] = HealthOf(OrderTarget.Get()); }));
		Runner.AddTask(TaskExec(TEXT("PTHealTeam"))); // the provoked creature keeps hitting a partner that stands still
		// Stay with the target still selected: the automatic Attack ends, the selection stays.
		Runner.AddTask(TaskPress(Stay));
		Runner.AddTask(TaskWaitUntil([Heard]() { return Heard(EPTPartnerNotice::Staying); }, 4.f));
		Runner.AddTask(TaskWait(2.f)); // a hit already on its way lands
		Runner.AddTask(TaskDo([this, HealthOf]() { OrderHealth[3] = HealthOf(OrderTarget.Get()); }));
		Runner.AddTask(TaskExec(TEXT("PTHealTeam"))); 
		Runner.AddTask(TaskWait(S.OrderAutoSeconds * 0.5f));
		Runner.AddTask(TaskDo([this, HealthOf]()
		{
			OrderHealth[4] = HealthOf(OrderTarget.Get());
			StepFlags[3] = GetController() && OrderTarget.IsValid() && GetController()->GetTargetSelection()->GetSelected() == OrderTarget.Get();
		}));
		Runner.AddTask(TaskExec(TEXT("PTHealTeam"))); // the provoked creature keeps hitting a partner that stands still
		// Come back with the target still selected: the partner goes to its trainer, not to the target.
		Runner.AddTask(TaskPress(Stay));
		Runner.AddTask(TaskWaitUntil([Heard]() { return Heard(EPTPartnerNotice::Following); }, 4.f));
		Runner.AddTask(TaskWalkTo([Away]() { return Away; }));
		Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
		Runner.AddTask(TaskWait(S.PartnerSettleSeconds));
		Runner.AddTask(TaskDo([this, DistanceToPartner]()
		{
			OrderCalledBack = DistanceToPartner();
			StepFlags[4] = GetController() && OrderTarget.IsValid() && GetController()->GetTargetSelection()->GetSelected() == OrderTarget.Get();
		}));
		AddFinishOffTasks([this]() { return OrderTarget.Get(); });
		Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
		AddRecallIfOutTasks();
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));

		Runner.AddFinalCheck(TEXT("IA_PartnerStay with no creature out is answered with the notice NoPartnerOut"), TEXT("notice"), [this](FString& Actual)
		{
			Actual = StepFlags[0] ? TEXT("notice") : TEXT("no notice");
			return StepFlags[0];
		});
		Runner.AddFinalCheck(TEXT("IA_PartnerStay with the partner out is answered with the notice Staying"), TEXT("notice"), [this](FString& Actual)
		{
			Actual = StepFlags[1] ? TEXT("notice") : TEXT("no notice");
			return StepFlags[1];
		});
		Runner.AddFinalCheck(TEXT("a staying partner stays where it was while its trainer walks away"),
			FString::Printf(TEXT("moved <= %.0f cm, trainer >= %.0f cm away"), S.OrderStayDrift, S.OrderWalkDistance * 0.75f), [this, &S](FString& Actual)
		{
			Actual = FString::Printf(TEXT("moved %.0f cm, trainer %.0f cm away"), OrderDrift, OrderAway);
			return OrderDrift >= 0.f && OrderDrift <= S.OrderStayDrift && OrderAway >= S.OrderWalkDistance * 0.75f;
		});
		Runner.AddFinalCheck(TEXT("IA_PartnerStay again is answered with the notice Following and the partner comes back"),
			FString::Printf(TEXT("notice, <= %.0f cm"), FollowLimit), [this, FollowLimit](FString& Actual)
		{
			Actual = FString::Printf(TEXT("%s, %.0f cm"), StepFlags[2] ? TEXT("notice") : TEXT("no notice"), OrderBack);
			return StepFlags[2] && OrderBack >= 0.f && OrderBack <= FollowLimit;
		});
		Runner.AddFinalCheck(TEXT("one commanded Attack, then the partner keeps hitting the selected target by itself"),
			TEXT("1 command, health lower after the watch"), [this](FString& Actual)
		{
			Actual = FString::Printf(TEXT("%d command(s), health %.0f -> %.0f -> %.0f"), OrderCommands, OrderHealth[0], OrderHealth[1], OrderHealth[2]);
			return OrderCommands == 1 && OrderHealth[1] >= 0.f && OrderHealth[1] < OrderHealth[0] && OrderHealth[2] < OrderHealth[1] - 0.5f;
		});
		Runner.AddFinalCheck(TEXT("the owner's HUD state follows the partner: Stay while staying, Attack while it fights by itself (and the target's ring beats)"), TEXT("both seen"), [this](FString& Actual)
		{
			Actual = OrderSeen == 7 ? FString(TEXT("both seen")) : FString::Printf(TEXT("Stay %s, Attack %s, ring %s"), (OrderSeen & 1) ? TEXT("seen") : TEXT("not seen"),
				(OrderSeen & 2) ? TEXT("seen") : TEXT("not seen"), (OrderSeen & 4) ? TEXT("beating") : TEXT("not beating"));
			return OrderSeen == 7;
		});
		Runner.AddFinalCheck(TEXT("Stay ends the automatic Attack and the target stays selected"), TEXT("still selected, health not lower"), [this](FString& Actual)
		{
			Actual = FString::Printf(TEXT("%s, health %.0f -> %.0f"), StepFlags[3] ? TEXT("still selected") : TEXT("selection lost"), OrderHealth[3], OrderHealth[4]);
			return StepFlags[3] && OrderHealth[3] >= 0.f && OrderHealth[4] >= OrderHealth[3] - 0.5f;
		});
		Runner.AddFinalCheck(TEXT("Come back with the target still selected: the partner returns to its trainer, not to the target"),
			FString::Printf(TEXT("still selected, <= %.0f cm"), FollowLimit), [this, FollowLimit](FString& Actual)
		{
			Actual = FString::Printf(TEXT("%s, %.0f cm"), StepFlags[4] ? TEXT("still selected") : TEXT("selection lost"), OrderCalledBack);
			return StepFlags[4] && OrderCalledBack >= 0.f && OrderCalledBack <= FollowLimit;
		});
		break;
	}

	case EStep::Party:
	{
		// Social (the owner, 18/10 and 19/10): bot 1 invites bot 2, who accepts; the leader switches what the party
		// shares (experience and loot on) and both see it; the member's own switch is refused (only the leader); the
		// leader leaves and the party of two is gone for both.
		if (BotIndex > 2)
		{
			break;
		}
		PartyFlags = 0;
		const uint8 Wanted = PTPartyOption::Xp | PTPartyOption::Loot;
		auto Names = [this]() { const APTPlayerController* Controller = GetController(); return Controller ? Controller->GetPartyNames().Num() : -1; };
		auto Options = [this]() { const APTPlayerController* Controller = GetController(); return Controller ? int32(Controller->GetPartyOptions()) : -1; };
		auto Note = [this](int32 Flag, TFunction<bool()> Seen)
		{
			return [this, Flag, Seen]() { if (Seen()) { PartyFlags |= Flag; return true; } return false; };
		};
		if (BotIndex == 2)
		{
			if (APTPlayerController* Controller = GetController(); Controller && !PartyInviteHandle.IsValid())
			{
				PartyInviteHandle = Controller->OnPartyInvite.AddWeakLambda(this, [this](const FString&, float)
				{
					if (CurrentStep == static_cast<int32>(EStep::Party))
					{
						if (APTPlayerController* Answering = GetController())
						{
							Answering->ServerPartyAnswer(true);
						}
					}
				});
			}
		}
		else
		{
			Runner.AddTask(TaskWaitUntil([this]() { const APTTrainerCharacter* Other = PTTestBots::FindBody(GetWorld(), 2); return Other && Other->GetPlayerState(); }, 15.f));
			Runner.AddTask(TaskDo([this]()
			{
				const APTTrainerCharacter* Other = PTTestBots::FindBody(GetWorld(), 2);
				if (APTPlayerController* Controller = GetController(); Controller && Other && Other->GetPlayerState())
				{
					Controller->ServerPartyInvite(Other->GetPlayerState()->GetPlayerName());
				}
			}));
		}
		Runner.AddTask(TaskWaitUntil(Note(1, [Names]() { return Names() == 2; }), 15.f));
		// Night item 9: the party panel (screen 2.1) shows the other member, with its level, on this machine.
		Runner.AddTask(TaskDo([this]()
		{
			APTPlayerController* Controller = GetController();
			UPTPartyPanelWidget* Panel = Controller ? CreateWidget<UPTPartyPanelWidget>(Controller, UPTPartyPanelWidget::StaticClass()) : nullptr;
			const TArray<FPTPartyPanelLine> Lines = Panel ? Panel->GatherLines() : TArray<FPTPartyPanelLine>();
			PartyPanelLines = Lines.Num();
			PartyPanelOk = Lines.Num() == 1 && !Lines[0].Name.IsEmpty() && Lines[0].Level > 0 && Lines[0].TrainerHealth > 0.f;
		}));
		// Portraits can still be loading at this point; the live panel must retain its materials through GC.
		Runner.AddTask(TaskWait(0.5f));
		Runner.AddTask(TaskDo([]() { CollectGarbage(RF_NoFlags); }));
		Runner.AddTask(TaskWait(0.5f));
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskDo([this, Wanted]() { if (APTPlayerController* Controller = GetController()) { Controller->ServerPartyOptions(Wanted); } }));
		}
		Runner.AddTask(TaskWaitUntil(Note(2, [Options, Wanted]() { return Options() == Wanted; }), 10.f));
		if (BotIndex == 2)
		{
			Runner.AddTask(TaskDo([this]() { if (APTPlayerController* Controller = GetController()) { Controller->ServerPartyOptions(0); } }));
		}
		Runner.AddTask(TaskWait(3.f));
		Runner.AddTask(TaskWaitUntil(Note(4, [Options, Wanted]() { return Options() == Wanted; }), 2.f));
		// A dungeon for the party (the owner, 19/10): the leader's run takes the member in too, both steer their
		// creatures there, and the leader's leaving ends it for both.
		auto Steering = [this]() { const APTPlayerController* Controller = GetController(); return Controller && Controller->GetSteeredCreature() != nullptr; };
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskExec(TEXT("PTDungeon Test 0 1")));
		}
		Runner.AddTask(TaskWaitUntil(Note(16, Steering), 20.f));
		Runner.AddTask(TaskWaitUntil(Note(64, [this]()
		{
			const APTPlayerController* Controller = GetController();
			const APTCreatureCharacter* Creature = Controller ? Controller->GetSteeredCreature() : nullptr;
			const APTTrainerCharacter* Trainer = Controller ? Controller->GetTrainerBody() : nullptr;
			return Creature && Creature->GetLocalRole() == ROLE_AutonomousProxy && Creature->IsLocallyControlled()
				&& Trainer && Trainer->GetRidden() == Creature && Trainer->IsHidden()
				&& Controller->GetViewTarget() == Trainer && Trainer->GetCameraArm()->IsComponentTickEnabled()
				&& Creature->GetPartnerTrainer() == Trainer;
		}), 10.f));
		const TSharedRef<FVector> BeforeSteer = MakeShared<FVector>(FVector::ZeroVector);
		Runner.AddTask(TaskDo([this, BeforeSteer]()
		{
			if (const APTPlayerController* Controller = GetController(); Controller && Controller->GetSteeredCreature())
			{
				*BeforeSteer = Controller->GetSteeredCreature()->GetActorLocation();
			}
		}));
		Runner.AddTask(TaskPushMove(FVector::RightVector, 0.5f));
		Runner.AddTask(TaskDo([this, BeforeSteer]()
		{
			const APTPlayerController* Controller = GetController();
			const APTCreatureCharacter* Creature = Controller ? Controller->GetSteeredCreature() : nullptr;
			if (Creature && FVector::Dist2D(*BeforeSteer, Creature->GetActorLocation()) > 1.f)
			{
				PartyFlags |= 128;
			}
		}));
		Runner.AddTask(TaskWait(3.f));
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskExec(TEXT("PTDungeon Test 1")));
		}
		Runner.AddTask(TaskWaitUntil(Note(32, [Steering]() { return !Steering(); }), 15.f));
		Runner.AddTask(TaskWaitUntil(Note(256, [this]()
		{
			const APTPlayerController* Controller = GetController();
			const APTTrainerCharacter* Trainer = Controller ? Controller->GetTrainerBody() : nullptr;
			return Trainer && Controller->GetPawn() == Trainer && Trainer->IsLocallyControlled()
				&& !Trainer->GetRidden() && !Trainer->IsHidden() && !Trainer->GetAttachParentActor();
		}), 10.f));
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskDo([this]() { if (APTPlayerController* Controller = GetController()) { Controller->ServerPartyLeave(); } }));
		}
		Runner.AddTask(TaskWaitUntil(Note(8, [Names, Options]() { return Names() == 0 && Options() == 0; }), 10.f));
		Runner.AddCheck(TEXT("a party of two"), TEXT("2 names"), [this](FString& Actual) { Actual = (PartyFlags & 1) ? TEXT("2 names") : TEXT("not seen"); return (PartyFlags & 1) != 0; });
		Runner.AddCheck(TEXT("the leader's options reach every member"), TEXT("experience and loot"), [this](FString& Actual) { Actual = (PartyFlags & 2) ? TEXT("experience and loot") : TEXT("not seen"); return (PartyFlags & 2) != 0; });
		Runner.AddCheck(TEXT("only the leader switches them"), TEXT("unchanged after the member asked"), [this](FString& Actual) { Actual = (PartyFlags & 4) ? TEXT("unchanged after the member asked") : TEXT("changed"); return (PartyFlags & 4) != 0; });
		Runner.AddCheck(TEXT("the party goes into the dungeon together"), TEXT("steering its creature"), [this](FString& Actual) { Actual = (PartyFlags & 16) ? TEXT("steering its creature") : TEXT("not in"); return (PartyFlags & 16) != 0; });
		Runner.AddCheck(TEXT("the leader's leaving ends the run for both"), TEXT("back as the trainer"), [this](FString& Actual) { Actual = (PartyFlags & 32) ? TEXT("back as the trainer") : TEXT("still steering"); return (PartyFlags & 32) != 0; });
		Runner.AddCheck(TEXT("dungeon creature is an autonomous pawn with the trainer camera"), TEXT("yes"), [this](FString& Actual) { Actual = (PartyFlags & 64) ? TEXT("yes") : TEXT("no"); return (PartyFlags & 64) != 0; });
		Runner.AddCheck(TEXT("movement input moves the possessed creature"), TEXT("yes"), [this](FString& Actual) { Actual = (PartyFlags & 128) ? TEXT("yes") : TEXT("no"); return (PartyFlags & 128) != 0; });
		Runner.AddCheck(TEXT("dungeon exit restores trainer possession and visibility"), TEXT("yes"), [this](FString& Actual) { Actual = (PartyFlags & 256) ? TEXT("yes") : TEXT("no"); return (PartyFlags & 256) != 0; });
		Runner.AddCheck(TEXT("the leader leaves: no party of one"), TEXT("no party"), [this](FString& Actual) { Actual = (PartyFlags & 8) ? TEXT("no party") : TEXT("still a party"); return (PartyFlags & 8) != 0; });
		Runner.AddFinalCheck(TEXT("the party panel shows the other member with its level and health"), TEXT("yes"), [this](FString& Actual)
		{
			Actual = PartyPanelOk ? TEXT("yes") : FString::Printf(TEXT("no (%d lines)"), PartyPanelLines);
			return PartyPanelOk;
		});
		break;
	}
	case EStep::TradeCreatures:
	{
		// Creatures in a trade (the owner, 18/10): bot 1 gives bot 2 one creature of its team (not the one out); both
		// see it in the trade, both get ready and confirm; the creature changed hands once: bot 1 has one fewer, bot 2
		// one more, and the record is in one place only.
		if (BotIndex > 2)
		{
			break;
		}
		TradeFlags = 0;
		TradeGiven.Invalidate();
		Runner.AddTask(TaskExec(TEXT("PTGiveItem 1 5")));
		auto Count = [this]() -> int32
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			return PS && PS->GetCreatureTeam() && PS->GetCreatureDepot() ? PS->GetCreatureTeam()->Num() + PS->GetCreatureDepot()->Num() : -1;
		};
		auto View = [this]() -> FPTTradeView { const APTPlayerController* Controller = GetController(); return Controller ? Controller->GetTradeView() : FPTTradeView(); };
		if (BotIndex == 1)
		{
			// A selected-step run may arrive here from the mirror rather than from the spawn points.
			Runner.AddTask(TaskWaitUntil([this]() { return PTTestBots::FindBody(GetWorld(), 2) != nullptr; }, 15.f));
			Runner.AddTask(TaskWalkTo([this]()
			{
				const APTTrainerCharacter* Other = PTTestBots::FindBody(GetWorld(), 2);
				return Other ? Other->GetActorLocation() + FVector(200.f, 0.f, 0.f) : Home;
			}));
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveCreature %d"), S.TeamGiveSpecies)));
		}
		Runner.AddTask(TaskWait(2.f));
		Runner.AddTask(TaskDo([this, Count]() { TradeCreaturesBefore = Count(); }));
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskWaitUntil([this]() { const APTTrainerCharacter* Other = PTTestBots::FindBody(GetWorld(), 2); return Other && Other->GetPlayerState(); }, 15.f));
			Runner.AddTask(TaskDo([this]()
			{
				const APTTrainerCharacter* Other = PTTestBots::FindBody(GetWorld(), 2);
				if (APTPlayerController* Controller = GetController(); Controller && Other && Other->GetPlayerState())
				{
					Controller->ServerTradeInvite(Other->GetPlayerState()->GetPlayerName());
				}
			}));
		}
		else
		{
			Runner.AddTask(TaskWaitUntil([this]() { return GetController() && GetController()->GetDialogue(); }, 30.f));
			// Answer through the actual choice box, which also releases its gamepad handler.
			Runner.AddTask(TaskDo([this]() { if (APTPlayerController* Controller = GetController()) { Controller->PickDialogueOption(0); } }));
		}
		Runner.AddTask(TaskWaitUntil([View]() { return View().bOpen; }, 15.f));
		Runner.AddTask(TaskWait(0.6f));
		Runner.AddTask(TaskDo([this]() { TradeFlags |= FullScreenHidesHud(GetWorld(), GetController(), UPTTradeWidget::StaticClass()) ? 2 : 0; }));
		Runner.AddTask(TaskDo([this]() { TradeFlags |= TradeBagHasCanvasTargets(GetWorld()) ? 4 : 0; }));
		Runner.AddFinalCheck(TEXT("the trade bag has clickable 60px cells with 8px gaps"), TEXT("yes"), [this](FString& Actual)
		{
			Actual = (TradeFlags & 4) ? TEXT("yes") : TEXT("no");
			return (TradeFlags & 4) != 0;
		});
		Runner.AddFinalCheck(TEXT("the trade is Full and hides chat and the move bar"), TEXT("yes"), [this](FString& Actual)
		{
			Actual = (TradeFlags & 2) ? TEXT("yes") : TEXT("no");
			return (TradeFlags & 2) != 0;
		});
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskDo([this]()
			{
				APTPlayerController* Controller = GetController();
				const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
				for (const FPTCreatureInstance& Record : PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->GetRecords() : TArray<FPTCreatureInstance>())
				{
					if (Record.InstanceId != PS->GetActiveInstanceId())
					{
						TradeGiven = Record.InstanceId;
						Controller->ServerTradeCreatures({ TradeGiven });
						break;
					}
				}
			}));
		}
		Runner.AddTask(TaskWaitUntil([this, View]()
		{
			const FPTTradeView Seen = View();
			const bool bShown = BotIndex == 1 ? Seen.MyCreatures.Num() == 1 : Seen.TheirCreatures.Num() == 1;
			TradeFlags |= bShown ? 1 : 0;
			return bShown;
		}, 10.f));
		Runner.AddTask(TaskDo([this]() { if (APTPlayerController* Controller = GetController()) { Controller->ServerTradeReady(true); } }));
		Runner.AddTask(TaskWaitUntil([View]() { const FPTTradeView Seen = View(); return Seen.bMineReady && Seen.bTheirsReady; }, 10.f));
		Runner.AddTask(TaskDo([this]() { if (APTPlayerController* Controller = GetController()) { Controller->ServerTradeConfirm(); } }));
		Runner.AddTask(TaskWaitUntil([View]() { return !View().bOpen; }, 10.f));
		Runner.AddTask(TaskDo([this]() { TradeFlags |= HudRestored(GetWorld(), GetController()) ? 8 : 0; }));
		Runner.AddFinalCheck(TEXT("closing the trade restores the HUD and world input"), TEXT("yes"), [this](FString& Actual)
		{
			Actual = (TradeFlags & 8) ? TEXT("yes") : TEXT("no");
			return (TradeFlags & 8) != 0;
		});
		Runner.AddTask(TaskWaitUntil([this, Count]() { return Count() == TradeCreaturesBefore + (BotIndex == 1 ? -1 : 1); }, 8.f));
		Runner.AddCheck(TEXT("both see the creature in the trade"), TEXT("one creature"), [this](FString& Actual) { Actual = (TradeFlags & 1) ? TEXT("one creature") : TEXT("not seen"); return (TradeFlags & 1) != 0; });
		Runner.AddCheck(BotIndex == 1 ? TEXT("the giver has one creature fewer") : TEXT("the receiver has one creature more"),
			FString::Printf(TEXT("%+d"), BotIndex == 1 ? -1 : 1), [this, Count](FString& Actual)
		{
			const int32 Change = Count() - TradeCreaturesBefore;
			Actual = FString::Printf(TEXT("%+d"), Change);
			return TradeCreaturesBefore >= 0 && Change == (BotIndex == 1 ? -1 : 1);
		});
		if (BotIndex == 1)
		{
			Runner.AddCheck(TEXT("the given record left the giver"), TEXT("gone"), [this](FString& Actual)
			{
				const APTPlayerController* Controller = GetController();
				const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
				const bool bStill = PS && ((PS->GetCreatureTeam() && PS->GetCreatureTeam()->FindRecord(TradeGiven)) || (PS->GetCreatureDepot() && PS->GetCreatureDepot()->FindRecord(TradeGiven)));
				Actual = !TradeGiven.IsValid() ? TEXT("nothing offered") : bStill ? TEXT("still here") : TEXT("gone");
				return TradeGiven.IsValid() && !bStill;
			});
		}
		break;
	}
	case EStep::QuickItems:
	{
		// Night item 46 (itens.md 15, ui.md 8): with six moves in play the key after them uses quick item 3 and the next
		// quick item 4 (QuickSlotOfSkill); each is the character's choice (Net.Action.SetQuickItem). IA_CycleBall picks
		// the next kind of ball carried (the client's choice, PTCapture::PickBallKind).
		if (BotIndex != 1)
		{
			break;
		}
		auto OwnPartner = [this]() -> APTCreatureCharacter*
		{
			const APTPlayerController* Controller = GetController();
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Controller && It; ++It)
			{
				if (It->IsPartner() && It->GetOwner() == Controller)
				{
					return *It;
				}
			}
			return nullptr;
		};
		auto HealthOf = [](const AActor* Actor) -> float
		{
			const IAbilitySystemInterface* Body = Cast<IAbilitySystemInterface>(Actor);
			const UAbilitySystemComponent* ASC = Body ? Body->GetAbilitySystemComponent() : nullptr;
			return ASC ? ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) : -1.f;
		};
		auto CountOf = [this](int32 ItemId)
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			return PS && PS->GetInventory() ? PS->GetInventory()->CountOf(ItemId) : -1;
		};
		auto QuickOf = [this](int32 Index)
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			return PS ? PS->GetQuickItem(Index) : -1;
		};
		auto Ball = [this]() { const APTPlayerController* Controller = GetController(); return Controller ? Controller->GetSelectedBallKind() : -1; };
		const int32 FirstKey = UPTMoveUpgradeSettings::NumEquippedSlots();
		QuickFlags = 0;
		UseAnswers.Reset();
		if (APTPlayerController* Controller = GetController(); Controller && !UseResultHandle.IsValid())
		{
			UseResultHandle = Controller->OnItemResult.AddWeakLambda(this, [this](EPTItemResult Result) { UseAnswers.Add(Result); });
		}
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 2"), S.UseHealthItem)));
		Runner.AddTask(TaskWait(S.MovesCommandGap));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 2"), S.UseManaItem)));
		Runner.AddTask(TaskWait(S.MovesCommandGap));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 1"), S.QuickBallA)));
		Runner.AddTask(TaskWait(S.MovesCommandGap));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 1"), S.QuickBallB)));
		Runner.AddTask(TaskWaitUntil([CountOf, A = S.UseManaItem, B = S.QuickBallB]() { return CountOf(A) == 2 && CountOf(B) == 1; }, 6.f));
		// 1. The choices: quick item 3 the Health potion, quick item 4 the Mana potion (saved for the character).
		Runner.AddTask(TaskDo([this, Item = S.UseHealthItem]() { if (APTPlayerController* C = GetController()) { C->RequestSetQuickItem(2, Item); } }));
		Runner.AddTask(TaskWait(S.MovesCommandGap));
		Runner.AddTask(TaskDo([this, Item = S.UseManaItem]() { if (APTPlayerController* C = GetController()) { C->RequestSetQuickItem(3, Item); } }));
		Runner.AddTask(TaskWaitUntil([this, QuickOf, H = S.UseHealthItem, M = S.UseManaItem]()
		{
			const bool bSet = QuickOf(2) == H && QuickOf(3) == M;
			QuickFlags |= bSet ? 1 : 0;
			return bSet;
		}, 6.f));
		// 2. The partner out and hurt: the first key after the moves drinks the Health potion of quick item 3.
		AddRecallIfOutTasks();
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::TogglePartner)));
		Runner.AddTask(TaskWaitUntil([OwnPartner, HealthOf]() { return HealthOf(OwnPartner()) > 0.f; }, 6.f));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTDamagePartner %.0f Normal"), S.UseHurtPower)));
		Runner.AddTask(TaskWait(1.f));
		Runner.AddTask(TaskDo([this, OwnPartner, HealthOf]() { QuickHealthBefore = HealthOf(OwnPartner()); }));
		Runner.AddTask(TaskDo([this, FirstKey]() { if (APTPlayerController* C = GetController()) { C->UseSkillSlot(FirstKey); } }));
		Runner.AddTask(TaskWaitUntil([this, OwnPartner, HealthOf, CountOf, Item = S.UseHealthItem]()
		{
			const bool bHealed = QuickHealthBefore > 0.f && HealthOf(OwnPartner()) > QuickHealthBefore && CountOf(Item) == 1;
			QuickFlags |= bHealed ? 2 : 0;
			return bHealed;
		}, 5.f));
		Runner.AddTask(TaskWait(GetDefault<UPTItemSettings>()->ItemUseCooldown + 0.3f));
		// 3. The next key uses quick item 4, the Mana potion: at full mana the server's honest "no effect", nothing spent.
		Runner.AddTask(TaskDo([this]() { UseAnswers.Reset(); }));
		Runner.AddTask(TaskDo([this, FirstKey]() { if (APTPlayerController* C = GetController()) { C->UseSkillSlot(FirstKey + 1); } }));
		Runner.AddTask(TaskWaitUntil([this]() { return UseAnswers.Contains(EPTItemResult::NoEffect); }, 4.f));
		Runner.AddTask(TaskDo([this, CountOf, Item = S.UseManaItem]() { QuickFlags |= UseAnswers.Contains(EPTItemResult::NoEffect) && CountOf(Item) == 2 ? 4 : 0; }));
		// 4. IA_CycleBall: two kinds carried, the selection moves to the other one and back.
		Runner.AddTask(TaskDo([this, Ball]() { QuickBallFirst = Ball(); }));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::CycleBall)));
		Runner.AddTask(TaskWait(0.5f));
		Runner.AddTask(TaskDo([this, Ball]() { QuickBallSecond = Ball(); }));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::CycleBall)));
		Runner.AddTask(TaskWait(0.5f));
		Runner.AddTask(TaskDo([this, Ball, A = S.QuickBallA, B = S.QuickBallB]()
		{
			const bool bTwoKinds = (QuickBallFirst == A || QuickBallFirst == B) && (QuickBallSecond == A || QuickBallSecond == B);
			QuickFlags |= bTwoKinds && QuickBallFirst != QuickBallSecond && Ball() == QuickBallFirst ? 8 : 0;
		}));
		AddRecallIfOutTasks();
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));

		const TCHAR* Names[] = { TEXT("quick items 3 and 4 keep the character's choice (Net.Action.SetQuickItem)"),
			TEXT("the first key after the moves drinks quick item 3 (a Health potion): healed, one unit spent"),
			TEXT("the next key uses quick item 4 (a Mana potion at full mana): no effect, kept"),
			TEXT("IA_CycleBall picks the other kind of ball carried, then back") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (QuickFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : FString::Printf(TEXT("no (balls %d, %d)"), QuickBallFirst, QuickBallSecond);
				return bOk;
			});
		}
		break;
	}

	case EStep::Surf:
	case EStep::ChoiceChest:
	case EStep::Mirror:
	case EStep::Mount:
	case EStep::MailScreen:
	case EStep::RankingScreen:
	case EStep::GuildFinderScreen:
	case EStep::GuildScreen:
	case EStep::MailExchange:
	case EStep::Market:
	case EStep::GuildChat:
	case EStep::AncientReward:
	case EStep::Fishing:
	case EStep::Headbutt:
	case EStep::Citizenship:
		// Their own function: BuildStep is at the compiler size limit (C4883).
		BuildFieldStep(Step);
		break;

	case EStep::Megaphone:
	{
		// Night item 39 (ui.md 2.8): "/shout" spends the simple megaphone and its line reaches every chat as an
		// announcement; at once "/announce" is too soon (one every 2 minutes) and the region megaphone stays; a line with a
		// link is kept out. Bot 1 (the line reaches its own chat as everyone's). With two bots, bot 2 uses the gold one
		// ("/gold"): its ribbon reaches both, wherever they stand (the whole server).
		if (APTPlayerController* Controller = GetController())
		{
			Controller->OnAnnouncement.Remove(GoldRibbonHandle);
			GoldRibbonHandle = Controller->OnAnnouncement.AddWeakLambda(this, [this](EPTAnnounceKind Kind, const FText& Message)
			{
				MegaphoneFlags |= Kind == EPTAnnounceKind::PlayerGold && Message.ToString().Contains(TEXT("battery gold")) ? 16 : 0;
			});
		}
		if (BotIndex == 2)
		{
			MegaphoneFlags = 0;
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 1"), S.MegaphoneGoldItem)));
			Runner.AddTask(TaskWait(3.f));
			Runner.AddTask(TaskDo([this]()
			{
				if (APTPlayerController* Controller = GetController())
				{
					Controller->RequestChatLine(EPTChatChannel::World, TEXT("/gold battery gold ribbon"));
				}
			}));
			Runner.AddTask(TaskWaitUntil([this]() { return (MegaphoneFlags & 16) != 0; }, 6.f));
			Runner.AddTask(TaskExec(TEXT("PTClearItems")));
			Runner.AddFinalCheck(TEXT("/gold: the gold ribbon reaches the whole server"), TEXT("yes"), [this](FString& Actual)
			{
				const bool bOk = (MegaphoneFlags & 16) != 0;
				Actual = bOk ? TEXT("yes") : TEXT("no");
				return bOk;
			});
			break;
		}
		if (BotIndex != 1)
		{
			break;
		}
		auto CountOf = [this](int32 ItemId)
		{
			const APTPlayerController* Controller = GetController();
			const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
			return PS && PS->GetInventory() ? PS->GetInventory()->CountOf(ItemId) : -1;
		};
		auto Say = [this](const FString& Line)
		{
			if (APTPlayerController* Controller = GetController())
			{
				Controller->RequestChatLine(EPTChatChannel::World, Line);
			}
		};
		MegaphoneFlags = 0;
		if (APTPlayerController* Controller = GetController())
		{
			Controller->OnChat.Remove(MegaphoneChatHandle);
			Controller->OnSocialNotice.Remove(MegaphoneNoticeHandle);
			MegaphoneChatHandle = Controller->OnChat.AddWeakLambda(this, [this](EPTChatChannel Channel, const FString&, const FString&, const FString& Text)
			{
				MegaphoneFlags |= Channel == EPTChatChannel::Announce && Text.Contains(TEXT("battery shout")) ? 1 : 0;
			});
			MegaphoneNoticeHandle = Controller->OnSocialNotice.AddWeakLambda(this, [this](EPTSocialNotice Notice, const FString&)
			{
				MegaphoneFlags |= Notice == EPTSocialNotice::MegaphoneTooSoon ? 2 : Notice == EPTSocialNotice::MegaphoneBlocked ? 4 : 0;
			});
		}
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 1"), S.MegaphoneSimpleItem)));
		Runner.AddTask(TaskWait(S.MovesCommandGap));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 2"), S.MegaphoneRegionItem)));
		Runner.AddTask(TaskWaitUntil([CountOf, A = S.MegaphoneSimpleItem, B = S.MegaphoneRegionItem]() { return CountOf(A) == 1 && CountOf(B) == 2; }, 6.f));
		// A link is kept out first (the rules before the cooldown): nothing spent.
		Runner.AddTask(TaskDo([Say]() { Say(TEXT("/shout cheap claws at www.example.com")); }));
		Runner.AddTask(TaskWaitUntil([this]() { return (MegaphoneFlags & 4) != 0; }, 4.f));
		Runner.AddTask(TaskDo([Say]() { Say(TEXT("/shout battery shout, selling claws")); }));
		Runner.AddTask(TaskWaitUntil([this, CountOf, A = S.MegaphoneSimpleItem]() { return (MegaphoneFlags & 1) != 0 && CountOf(A) == 0; }, 5.f));
		// Net.Action.Announce allows two at once and one more every 5 s: a third request inside the rate limit is dropped.
		Runner.AddTask(TaskWait(5.5f));
		Runner.AddTask(TaskDo([Say]() { Say(TEXT("/announce battery ribbon")); }));
		Runner.AddTask(TaskWaitUntil([this]() { return (MegaphoneFlags & 2) != 0; }, 4.f));
		Runner.AddTask(TaskWait(0.5f));
		Runner.AddTask(TaskDo([this, CountOf, B = S.MegaphoneRegionItem]() { MegaphoneFlags |= CountOf(B) == 2 ? 8 : 0; }));
		if (PTM1::ActiveBots() >= 2)
		{
			Runner.AddTask(TaskWaitUntil([this]() { return (MegaphoneFlags & 16) != 0; }, 6.f));
			Runner.AddFinalCheck(TEXT("bot 2's gold ribbon reaches bot 1 too"), TEXT("yes"), [this](FString& Actual)
			{
				const bool bOk = (MegaphoneFlags & 16) != 0;
				Actual = bOk ? TEXT("yes") : TEXT("no");
				return bOk;
			});
		}
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		const TCHAR* Names[] = { TEXT("/shout: the line reaches the chat as an announcement and the megaphone is spent"),
			TEXT("/announce at once: one every 2 minutes (an honest notice)"),
			TEXT("a line with a link is kept out (an honest notice)"),
			TEXT("a megaphone kept out or too soon is not spent") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (MegaphoneFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : TEXT("no");
				return bOk;
			});
		}
		break;
	}

	case EStep::Obstacles:
	{
		// Night item 30: the server places a tree that needs Cut and one that needs Dive beside bot 1. With a creature
		// that has Cut in the team, Interact on the first clears it for everyone (replicated); the second stays.
		if (BotIndex != 1)
		{
			break;
		}
		auto Find = [this](const FGameplayTag& Capability) -> APTFieldObstacle*
		{
			for (TActorIterator<APTFieldObstacle> It(GetWorld()); It; ++It)
			{
				if (It->GetRequiredCapability() == Capability)
				{
					return *It;
				}
			}
			return nullptr;
		};
		auto Target = [Find](FGameplayTag Capability)
		{
			return [Find, Capability]() -> UPTInteractableComponent*
			{
				APTFieldObstacle* Obstacle = Find(Capability);
				return Obstacle ? Obstacle->FindComponentByClass<UPTInteractableComponent>() : nullptr;
			};
		};
		ObstacleFlags = 0;
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveCreature %d"), S.ObstacleCutSpecies)));
		Runner.AddTask(TaskWaitUntil([Find]() { return Find(PTTags::Capability_Cut) && Find(PTTags::Capability_Dive); }, 8.f));
		Runner.AddTask(TaskWait(1.f));
		Runner.AddTask(TaskFocus(Target(PTTags::Capability_Dive)));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Interact)));
		Runner.AddTask(TaskWait(1.5f));
		Runner.AddTask(TaskDo([this, Find]() { const APTFieldObstacle* Dive = Find(PTTags::Capability_Dive); ObstacleFlags |= Dive && !Dive->IsCleared() ? 1 : 0; }));
		Runner.AddTask(TaskFocus(Target(PTTags::Capability_Cut)));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Interact)));
		Runner.AddTask(TaskWaitUntil([this, Find]()
		{
			const APTFieldObstacle* Cut = Find(PTTags::Capability_Cut);
			const bool bGone = Cut && Cut->IsCleared();
			ObstacleFlags |= bGone ? 2 : 0;
			return bGone;
		}, 5.f));
		const TCHAR* Names[] = { TEXT("a tree that needs Dive stays (nobody in the team has it)"),
			TEXT("the tree that needs Cut goes, and this client sees it gone") };
		for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(Names); ++Bit)
		{
			Runner.AddFinalCheck(Names[Bit], TEXT("yes"), [this, Bit](FString& Actual)
			{
				const bool bOk = (ObstacleFlags & (1 << Bit)) != 0;
				Actual = bOk ? TEXT("yes") : TEXT("no");
				return bOk;
			});
		}
		break;
	}

	case EStep::Contested:
	{
		// M4, two players on one body (captura.md 2 and 3). Bot 1's partner defeats a wild creature: bot 1 owns the body.
		// Inside the owner's time bot 2 gets no Loot prompt and its ball is answered NotYours. Bot 1 takes one marked
		// line (the rest stays listed). After the owner's time both ask for everything at the same moment (the server
		// adds up who got what), then both throw a ball: one capture, the other is answered Busy and keeps its ball.
		// Last, bot 1 defeats a second creature and leaves its loot: it expires with the body.
		// Both bots count from the moment they see the body faint.
		if (BotIndex > 2)
		{
			break;
		}
		auto OwnState = [this]() -> const APTPlayerState*
		{
			const APTPlayerController* Controller = GetController();
			return Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
		};
		auto Balls = [OwnState, Item = S.CaptureBallItem]()
		{
			const APTPlayerState* PS = OwnState();
			return PS && PS->GetInventory() ? PS->GetInventory()->CountOf(Item) : -1;
		};
		auto HealthFraction = [](const AActor* Actor) -> float
		{
			const IAbilitySystemInterface* Body = Cast<IAbilitySystemInterface>(Actor);
			const UAbilitySystemComponent* ASC = Body ? Body->GetAbilitySystemComponent() : nullptr;
			const float Max = ASC ? ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()) : 0.f;
			return Max > 0.f ? ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) / Max : -1.f;
		};
		auto Skill1 = [this]() -> const UInputAction*
		{
			const APTPlayerController* Controller = GetController();
			const UPTInputConfig* Config = Controller ? Controller->GetInputConfig() : nullptr;
			return Config && Config->Skills.IsValidIndex(0) ? Config->Skills[0].Get() : nullptr;
		};
		auto BodyLoot = [this]() -> UPTInteractableComponent* { return ContestBody.IsValid() ? ContestBody->GetLootPoint() : nullptr; };
		auto At = [this](double Offset)
		{
			return [this, Offset]() { return ContestT0 > 0.0 && FPlatformTime::Seconds() >= ContestT0 + Offset; };
		};
		auto Throw = ActionOf(&UPTInputConfig::ThrowBall);
		const double Owner = S.ContestOwnerSeconds;
		auto BallOutcome = [this, Balls]() -> int32
		{
			// 1 = this bot's ball caught the body (one ball spent); 2 = refused and kept (Busy from the server, or NoBody when
			// this client had already seen the other ball on the body); 0 = anything else.
			const bool bCaught = CaptureAnswers.Contains(EPTCaptureResult::Captured) || CaptureAnswers.Contains(EPTCaptureResult::CapturedToDepot);
			const bool bRefused = CaptureAnswers.Contains(EPTCaptureResult::Busy) || CaptureAnswers.Contains(EPTCaptureResult::NoBody);
			return bCaught && Balls() == 1 ? 1 : (!bCaught && bRefused && Balls() == 2 ? 2 : 0);
		};
		if (APTPlayerController* Controller = GetController())
		{
			if (!CaptureHandle.IsValid())
			{
				CaptureHandle = Controller->OnCaptureResult.AddWeakLambda(this, [this](EPTCaptureResult Result, int32) { CaptureAnswers.Add(Result); });
			}
			if (!LootHandle.IsValid())
			{
				LootHandle = Controller->OnLootReceived.AddWeakLambda(this, [this](const TArray<FPTItemGrant>& Items, int64 Money, int32 Mailed)
				{
					++LootNotices;
					LootNoticeMoney = Money;
					LootNoticeItems = Items;
				});
			}
		}
		CaptureAnswers.Reset();
		LootNotices = 0;
		ContestBody.Reset();
		ContestSecond.Reset();
		ContestT0 = 0.0;
		ContestFlags = 0;
		ContestOfferLines = 0;
		ContestBallOutcome = 0;
		ContestNotices = 0;
		Runner.AddTask(TaskExec(TEXT("PTClearItems")));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTGiveItem %d 2"), S.CaptureBallItem)));
		Runner.AddTask(TaskWaitUntil([Balls]() { return Balls() == 2; }, 6.f));

		if (BotIndex == 2)
		{
			auto Bot1Location = [this]() -> FVector
			{
				const APTTrainerCharacter* Body = PTTestBots::FindBody(GetWorld(), 1);
				return Body ? Body->GetActorLocation() : Home;
			};
			auto BodyNearBot1 = [this, Bot1Location]() -> APTCreatureCharacter*
			{
				const FVector Center = Bot1Location();
				for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It; ++It)
				{
					if (It->IsBody() && !It->IsPartner() && FVector::Dist2D(It->GetActorLocation(), Center) < 1800.f)
					{
						return *It;
					}
				}
				return nullptr;
			};
			Runner.AddTask(TaskWalkTo([this, Bot1Location]() { return Bot1Location() + (Home - Bot1Location()).GetSafeNormal2D() * 350.f; }));
			// A clean stage first (bodies of the steps before last BatteryBodyLifetime), then the body of this step.
			Runner.AddTask(TaskWaitUntil([BodyNearBot1]() { return BodyNearBot1() == nullptr; }, S.BatteryBodyLifetime + 5.f));
			Runner.AddTask(TaskWaitUntil([this, BodyNearBot1]()
			{
				ContestBody = BodyNearBot1();
				ContestT0 = ContestBody.IsValid() ? FPlatformTime::Seconds() : 0.0;
				return ContestBody.IsValid();
			}, 90.f));
			Runner.AddTask(TaskWalkTo([this, BodyLoot]() { return PointNear(BodyLoot(), nullptr); }));
			// Inside the owner's time: no prompt for this player, and a ball is refused without being spent.
			Runner.AddTask(TaskDo([this, BodyLoot]()
			{
				const APTPlayerController* Controller = GetController();
				const UPTInteractableComponent* Focused = Controller && Controller->GetFocus() ? Controller->GetFocus()->GetFocus<UPTInteractableComponent>(EPTFocusChannel::Interact) : nullptr;
				ContestFlags |= ContestT0 > 0.0 && FPlatformTime::Seconds() < ContestT0 + Settings().ContestOwnerSeconds && BodyLoot() && Focused != BodyLoot() ? 1 : 0;
			}));
			Runner.AddTask(TaskPress(Throw));
			Runner.AddTask(TaskWaitUntil([this]() { return CaptureAnswers.Contains(EPTCaptureResult::NotYours); }, 3.f));
			Runner.AddTask(TaskWait(0.5f));
			Runner.AddTask(TaskDo([this, Balls]() { ContestFlags |= CaptureAnswers.Contains(EPTCaptureResult::NotYours) && Balls() == 2 ? 2 : 0; }));
			// The owner's time is over: the same body now offers its list to this player too.
			Runner.AddTask(TaskWaitUntil(At(Owner + 1.0), 60.f));
			Runner.AddTask(TaskFocus(BodyLoot));
			Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Interact)));
			Runner.AddTask(TaskWaitUntil([this]() { return GetController() && GetController()->GetLootOffer(); }, 1.8f));
			Runner.AddTask(TaskDo([this]()
			{
				const FPTLootOffer* Offer = GetController() ? GetController()->GetLootOffer() : nullptr;
				ContestFlags |= Offer && Offer->Body == ContestBody && Offer->NumLines() > 0 ? 4 : 0;
			}));
			Runner.AddTask(TaskWaitUntil(At(Owner + 3.0), 60.f));
			Runner.AddTask(TaskDo([this]()
			{
				if (GetController() && GetController()->GetLootOffer())
				{
					GetController()->RequestTakeLoot(/*bAll*/ true);
				}
			}));
			// Both throw at the same moment (a later throw never leaves the client: it no longer sees a free body).
			Runner.AddTask(TaskWaitUntil(At(Owner + 4.5), 60.f));
			Runner.AddTask(TaskExec(TEXT("PTForceCapture 1")));
			Runner.AddTask(TaskDo([this]() { CaptureAnswers.Reset(); }));
			Runner.AddTask(TaskWaitUntil(At(Owner + 6.0), 60.f));
			Runner.AddTask(TaskPress(Throw));
			Runner.AddTask(TaskWaitUntil([this]() { return CaptureAnswers.Num() > 0 && !CaptureAnswers.Contains(EPTCaptureResult::Ok); }, S.CaptureAnswerTimeout));
			Runner.AddTask(TaskWaitUntil([BallOutcome]() { return BallOutcome() != 0; }, S.CaptureAnswerTimeout));
			Runner.AddTask(TaskDo([this, BallOutcome]() { ContestFlags |= BallOutcome() != 0 ? 8 : 0; ContestOfferLines = BallOutcome(); }));
			Runner.AddTask(TaskExec(TEXT("PTForceCapture 0")));
			Runner.AddTask(TaskWalkTo([this]() { return Home; }));

			Runner.AddFinalCheck(TEXT("inside the owner's time: no Loot prompt for bot 2, and its ball is answered NotYours and kept"),
				TEXT("no prompt, NotYours, 2 balls"), [this](FString& Actual)
			{
				Actual = FString::Printf(TEXT("%s, %s"), (ContestFlags & 1) ? TEXT("no prompt") : TEXT("prompt offered, or too late"),
					(ContestFlags & 2) ? TEXT("NotYours, 2 balls") : TEXT("no NotYours, or a ball was spent"));
				return (ContestFlags & 3) == 3;
			});
			Runner.AddFinalCheck(TEXT("after the owner's time the body lists what is left to bot 2"), TEXT("listed"), [this](FString& Actual)
			{
				Actual = (ContestFlags & 4) ? TEXT("listed") : TEXT("no list");
				return (ContestFlags & 4) != 0;
			});
			Runner.AddFinalCheck(TEXT("two balls at one body at the same moment: this bot's either caught it (one ball spent) or was refused and kept"),
				TEXT("caught, 1 ball; or refused, 2 balls"), [this](FString& Actual)
			{
				Actual = ContestOfferLines == 1 ? TEXT("caught, 1 ball") : ContestOfferLines == 2
					? (CaptureAnswers.Contains(EPTCaptureResult::Busy) ? TEXT("refused (Busy), 2 balls") : TEXT("refused (NoBody on this client), 2 balls")) : TEXT("neither");
				return (ContestFlags & 8) != 0;
			});
			break;
		}

		// Bot 1.
		auto AddDefeatTasks = [this, &S, HealthFraction, Skill1](TWeakObjectPtr<APTCreatureCharacter> UPTM1ClientController::* Slot)
		{
			Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d"), S.TargetSpawnSpecies)));
			Runner.AddTask(TaskWaitUntil([this, Slot, Species = S.TargetSpawnSpecies, Radius = S.TargetSearchRadius]()
			{
				this->*Slot = FindNearestWild(Species, Radius);
				return (this->*Slot).IsValid();
			}, 6.f));
			Runner.AddTask(TaskDo([this, Slot]()
			{
				if ((this->*Slot).IsValid() && GetController())
				{
					GetController()->GetTargetSelection()->RequestSelect((this->*Slot).Get());
				}
			}));
			Runner.AddTask(TaskWait(S.TargetCommandGap));
			// Weakened with world damage (it claims no credit), finished by the partner: bot 1 owns the defeat.
			for (int32 Hit = 0; Hit < S.TargetDamageMaxHits * 2; ++Hit)
			{
				Runner.AddTask(TaskDo([this, Slot, HealthFraction, Fraction = S.LootWeakenFraction, Power = S.LootWeakenPower]()
				{
					if ((this->*Slot).IsValid() && HealthFraction((this->*Slot).Get()) > Fraction && GetController())
					{
						GetController()->ConsoleCommand(FString::Printf(TEXT("PTDamageTarget %.0f Normal"), Power), /*bWriteToLog*/ false);
					}
				}));
				Runner.AddTask(TaskWait(S.TargetCommandGap));
			}
			for (int32 Try = 0; Try < S.MovesMaxTries * 2; ++Try)
			{
				Runner.AddTask(TaskDo([this, Slot, Press = Skill1]()
				{
					if ((this->*Slot).IsValid() && !UPTCombatLibrary::IsDead((this->*Slot).Get()))
					{
						InjectAction(Press(), FVector(1.f, 0.f, 0.f));
					}
				}));
				Runner.AddTask(TaskWaitUntil([this, Slot]() { return !(this->*Slot).IsValid() || UPTCombatLibrary::IsDead((this->*Slot).Get()); }, S.MovesTryGap));
			}
		};
		Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
		AddRecallIfOutTasks();
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		Runner.AddTask(TaskWaitUntil([this]()
		{
			const APawn* Pawn = GetController() ? GetController()->GetPawn() : nullptr;
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Pawn && It; ++It)
			{
				if (It->IsBody() && FVector::Dist2D(It->GetActorLocation(), Pawn->GetActorLocation()) < 1800.f)
				{
					return false;
				}
			}
			return Pawn != nullptr;
		}, S.BatteryBodyLifetime + 5.f));
		Runner.AddTask(TaskWait(2.f)); // bot 2 sees the clean stage too before the body of this step exists
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::TogglePartner)));
		Runner.AddTask(TaskWaitUntil([this]() { return FindOwnPartner() != nullptr; }, 6.f));
		AddDefeatTasks(&UPTM1ClientController::ContestBody);
		Runner.AddTask(TaskWaitUntil([this]() { return ContestBody.IsValid() && ContestBody->IsBody() && ContestBody->HasBodyLoot(); }, 4.f));
		Runner.AddTask(TaskDo([this]() { ContestT0 = ContestBody.IsValid() && ContestBody->IsBody() ? FPlatformTime::Seconds() : 0.0; }));
		AddRecallIfOutTasks();
		Runner.AddTask(TaskWalkTo([this, BodyLoot]() { return PointNear(BodyLoot(), nullptr); }));
		Runner.AddTask(TaskFocus(BodyLoot));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::Interact)));
		Runner.AddTask(TaskWaitUntil([this]() { return GetController() && GetController()->GetLootOffer(); }, 4.f));
		// One marked line: only it comes, the rest stays listed.
		Runner.AddTask(TaskDo([this]()
		{
			APTPlayerController* Controller = GetController();
			const FPTLootOffer* Offer = Controller ? Controller->GetLootOffer() : nullptr;
			ContestOfferLines = Offer ? Offer->NumLines() : 0;
			if (Offer && Offer->Body == ContestBody && ContestOfferLines >= 2)
			{
				ContestFlags |= 1;
				Controller->ToggleLootMark(0);
				Controller->RequestTakeLoot(/*bAll*/ false);
			}
		}));
		Runner.AddTask(TaskWaitUntil([this]() { return LootNotices > 0; }, 4.f));
		Runner.AddTask(TaskWait(0.5f));
		Runner.AddTask(TaskDo([this]()
		{
			const FPTLootOffer* Offer = GetController() ? GetController()->GetLootOffer() : nullptr;
			ContestFlags |= LootNotices == 1 && LootNoticeItems.Num() == 1 && LootNoticeMoney == 0 && Offer && Offer->NumLines() == ContestOfferLines - 1 ? 2 : 0;
		}));
		// The owner's time is over: both ask for everything at the same moment.
		Runner.AddTask(TaskWaitUntil(At(Owner + 3.0), 60.f));
		Runner.AddTask(TaskDo([this]()
		{
			if (GetController() && GetController()->GetLootOffer())
			{
				GetController()->RequestTakeLoot(/*bAll*/ true);
			}
		}));
		// One ball each on the same body: this one first.
		Runner.AddTask(TaskWaitUntil(At(Owner + 4.5), 60.f));
		Runner.AddTask(TaskExec(TEXT("PTForceCapture 1")));
		Runner.AddTask(TaskDo([this]() { CaptureAnswers.Reset(); }));
		Runner.AddTask(TaskWaitUntil(At(Owner + 6.0), 60.f));
		Runner.AddTask(TaskPress(Throw));
		Runner.AddTask(TaskWaitUntil([this]() { return CaptureAnswers.Num() > 0 && !CaptureAnswers.Contains(EPTCaptureResult::Ok); }, S.CaptureAnswerTimeout));
		Runner.AddTask(TaskWaitUntil([BallOutcome]() { return BallOutcome() != 0; }, S.CaptureAnswerTimeout));
		Runner.AddTask(TaskDo([this, BallOutcome]() { ContestFlags |= BallOutcome() != 0 ? 4 : 0; ContestBallOutcome = BallOutcome(); ContestNotices = LootNotices; }));
		Runner.AddTask(TaskExec(TEXT("PTForceCapture 0")));
		// A second body, left alone: what waits on it goes away with it.
		Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::TogglePartner)));
		Runner.AddTask(TaskWaitUntil([this]() { return FindOwnPartner() != nullptr; }, 6.f));
		AddDefeatTasks(&UPTM1ClientController::ContestSecond);
		Runner.AddTask(TaskWaitUntil([this]() { return ContestSecond.IsValid() && ContestSecond->IsBody() && ContestSecond->HasBodyLoot(); }, 4.f));
		Runner.AddTask(TaskDo([this]() { ContestFlags |= ContestSecond.IsValid() && ContestSecond->IsBody() && ContestSecond->HasBodyLoot() ? 8 : 0; }));
		AddRecallIfOutTasks();
		Runner.AddTask(TaskWaitUntil([this]() { return !ContestSecond.IsValid(); }, S.BatteryBodyLifetime + 6.f));
		Runner.AddTask(TaskDo([this]() { ContestFlags |= !ContestSecond.IsValid() && LootNotices == ContestNotices ? 16 : 0; }));
		Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));

		Runner.AddFinalCheck(TEXT("the loot window's marked line came alone; the rest stayed listed"), TEXT("listed, one line taken, the rest listed"), [this](FString& Actual)
		{
			Actual = FString::Printf(TEXT("%s (%d lines), %s"), (ContestFlags & 1) ? TEXT("listed") : TEXT("no list of two lines"), ContestOfferLines,
				(ContestFlags & 2) ? TEXT("one line taken, the rest listed") : TEXT("more or less than the marked line came"));
			return (ContestFlags & 3) == 3;
		});
		Runner.AddFinalCheck(TEXT("two balls at one body at the same moment: this bot's either caught it (one ball spent) or was refused and kept"),
			TEXT("caught, 1 ball; or refused, 2 balls"), [this](FString& Actual)
		{
			Actual = ContestBallOutcome == 1 ? TEXT("caught, 1 ball") : ContestBallOutcome == 2
				? (CaptureAnswers.Contains(EPTCaptureResult::Busy) ? TEXT("refused (Busy), 2 balls") : TEXT("refused (NoBody on this client), 2 balls")) : TEXT("neither");
			return (ContestFlags & 4) != 0;
		});
		Runner.AddFinalCheck(TEXT("a second body kept its loot untouched and was removed with it"), TEXT("loot on the body, then gone"), [this](FString& Actual)
		{
			Actual = FString::Printf(TEXT("%s, %s"), (ContestFlags & 8) ? TEXT("loot on the body") : TEXT("no loot on the body"),
				(ContestFlags & 16) ? TEXT("then gone") : TEXT("still there, or its loot was given"));
			return (ContestFlags & 24) == 24;
		});
		break;
	}

	case EStep::PerfLow:
	case EStep::PerfEpic:
	{
		// Every bot walks its square so the measured client (bot 1) sees moving trainers; only bot 1 renders and records.
		const bool bLow = Step == EStep::PerfLow;
		if (BotIndex == 1)
		{
			const FString CsvName = bLow ? TEXT("perf-low.csv") : TEXT("perf-epic.csv");
			Runner.AddTask(TaskExec(FString::Printf(TEXT("scalability %d"), bLow ? S.PerfLowLevel : S.PerfEpicLevel)));
			// M2 S4: measure where the dev spawn zone's creatures are on screen.
			Runner.AddTask(TaskWalkTo([View = S.PerfViewPoint]() { return View; }));
			Runner.AddTask(TaskWait(S.PerfSettleSeconds));
			Runner.AddTask(TaskDo([this, CsvName]() { BeginPerfCapture(CsvName); }));
			Runner.AddTask(TaskWalkSquare(S.PerfSeconds));
			Runner.AddTask(TaskDo([this]() { EndPerfCapture(); }));
			Runner.AddTask(TaskWaitUntil([this]() { return IsPerfCaptureWritten(); }, 15.f));
			Runner.AddCheck(FString::Printf(TEXT("%s written"), *CsvName), TEXT("file"), [this, CsvName](FString& Actual)
			{
				const FString Path = FPaths::Combine(PTTestResults::GetOutputDir(), TEXT("perf"), CsvName);
				const bool bExists = IFileManager::Get().FileExists(*Path);
				Actual = bExists ? Path : FString::Printf(TEXT("missing (%s)"), *Path);
				return bExists;
			});
		}
		else
		{
			Runner.AddTask(TaskWait(S.PerfSettleSeconds));
			Runner.AddTask(TaskWalkSquare(S.PerfSeconds));
		}
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		break;
	}

	case EStep::PerfCombat:
	{
		// The capture during a fight (rule 8; the band per player in combat): every bot releases its partner, spawns two
		// wild creatures and keeps commanding moves at the nearest one, healing its team so the fight lasts the whole
		// window. Bot 1 renders at the Epic preset and records perf-combat.csv; the server measures each bot's band.
		auto NearestWild = [this]() -> APTCreatureCharacter*
		{
			const APawn* Pawn = GetController() ? GetController()->GetPawn() : nullptr;
			APTCreatureCharacter* Best = nullptr;
			float BestDistance = 2500.f;
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Pawn && It; ++It)
			{
				const float Distance = FVector::Dist2D(It->GetActorLocation(), Pawn->GetActorLocation());
				if (!It->IsPartner() && !UPTCombatLibrary::IsDead(*It) && Distance < BestDistance)
				{
					Best = *It;
					BestDistance = Distance;
				}
			}
			return Best;
		};
		auto CombatSkill = [this](int32 Slot) -> const UInputAction*
		{
			const APTPlayerController* Controller = GetController();
			const UPTInputConfig* Config = Controller ? Controller->GetInputConfig() : nullptr;
			return Config && Config->Skills.IsValidIndex(Slot) ? Config->Skills[Slot].Get() : nullptr;
		};
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskExec(FString::Printf(TEXT("scalability %d"), S.PerfEpicLevel)));
		}
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		Runner.AddTask(TaskExec(TEXT("PTHealTeam")));
		AddRecallIfOutTasks();
		Runner.AddTask(TaskPress(ActionOf(&UPTInputConfig::TogglePartner)));
		Runner.AddTask(TaskWait(2.f));
		Runner.AddTask(TaskExec(FString::Printf(TEXT("PTSpawnCreature %d 2"), S.TargetSpawnSpecies)));
		Runner.AddTask(TaskWait(S.PerfSettleSeconds));
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskDo([this]() { BeginPerfCapture(TEXT("perf-combat.csv")); }));
		}
		const int32 Rounds = FMath::Max(1, FMath::RoundToInt32(S.PerfCombatSeconds / 1.25f));
		for (int32 Round = 0; Round < Rounds; ++Round)
		{
			Runner.AddTask(TaskDo([this, NearestWild, CombatSkill, Round, Species = S.TargetSpawnSpecies]()
			{
				APTPlayerController* Controller = GetController();
				if (!Controller)
				{
					return;
				}
				APTCreatureCharacter* Wild = NearestWild();
				if (!Wild)
				{
					// Both fell: two more, so the window is a fight from its first second to its last.
					Controller->ConsoleCommand(FString::Printf(TEXT("PTSpawnCreature %d 2"), Species), /*bWriteToLog*/ false);
					return;
				}
				if (Controller->GetTargetSelection()->GetSelected() != Wild)
				{
					Controller->GetTargetSelection()->RequestSelect(Wild);
				}
				if (Round % 6 == 5)
				{
					Controller->ConsoleCommand(TEXT("PTHealTeam"), /*bWriteToLog*/ false);
				}
				InjectAction(CombatSkill(Round % 2), FVector(1.f, 0.f, 0.f));
			}));
			Runner.AddTask(TaskWait(1.25f));
		}
		if (BotIndex == 1)
		{
			Runner.AddTask(TaskDo([this]() { EndPerfCapture(); }));
			Runner.AddTask(TaskWaitUntil([this]() { return IsPerfCaptureWritten(); }, 15.f));
			Runner.AddCheck(TEXT("perf-combat.csv written"), TEXT("file"), [this](FString& Actual)
			{
				const FString Path = FPaths::Combine(PTTestResults::GetOutputDir(), TEXT("perf"), TEXT("perf-combat.csv"));
				const bool bExists = IFileManager::Get().FileExists(*Path);
				Actual = bExists ? Path : FString::Printf(TEXT("missing (%s)"), *Path);
				return bExists;
			});
		}
		AddRecallIfOutTasks();
		Runner.AddTask(TaskWalkTo([this]() { return Home; }));
		break;
	}

	case EStep::MemReport:
		if (BotIndex == 1)
		{
			// Written to this process's Saved/Profiling/MemReports; the runner copies the newest into <run>/perf.
			Runner.AddTask(TaskExec(TEXT("memreport -full")));
			Runner.AddTask(TaskWait(5.f));
		}
		break;

	case EStep::None:
	case EStep::Done:
		break;
	}
}

void UPTM1ClientController::BeginPerfCapture(const FString& FileName)
{
#if CSV_PROFILER
	const FString Dir = FPaths::Combine(PTTestResults::GetOutputDir(), TEXT("perf"));
	IFileManager::Get().MakeDirectory(*Dir, /*Tree*/ true);
	FCsvProfiler::Get()->BeginCapture(-1, Dir, FileName);
	UE_LOG(LogPTTest, Display, TEXT("Bot %d: CSV capture to %s"), BotIndex, *FPaths::Combine(Dir, FileName));
#else
	UE_LOG(LogPTTest, Error, TEXT("Bot %d: this build has no CSV profiler"), BotIndex);
#endif
}

void UPTM1ClientController::EndPerfCapture()
{
#if CSV_PROFILER
	PendingCsv = FCsvProfiler::Get()->EndCapture();
#endif
}

bool UPTM1ClientController::IsPerfCaptureWritten() const
{
#if CSV_PROFILER
	return !PendingCsv.IsSet() || PendingCsv->IsReady();
#else
	return true;
#endif
}
