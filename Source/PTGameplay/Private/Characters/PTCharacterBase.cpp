// Copyright TamerOnline. All Rights Reserved.

#include "Characters/PTCharacterBase.h"
#include "World/PTSpatialGrid.h"
#include "World/PTFootprints.h"
#include "Combat/PTMoveVfxActor.h"
#include "Creatures/PTMoveData.h"
#include "Attributes/PTVitalSet.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "PTRenderingSettings.h"
#include "Abilities/PTAbilitySystemView.h"
#include "Animation/PTAnimationChecks.h"
#include "Attributes/PTMovementSet.h"
#include "Combat/PTCombatTextActor.h"
#include "Net/PTNetRelevancy.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

APTCharacterBase::APTCharacterBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;
	// Prints on soft ground, drawn locally (ADR-035).
	CreateDefaultSubobject<UPTFootprintComponent>(TEXT("Footprints"));

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Turn toward the movement direction. RotationRate stays editable on the movement component in the Blueprint shells.
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->bUseControllerDesiredRotation = false;
	Movement->RotationRate = FRotator(0.f, 720.f, 0.f);

	// Screen-space bar over the head. The widget class comes from the Blueprint shell; no widget on a dedicated server.
	VitalBar = CreateDefaultSubobject<UWidgetComponent>(TEXT("VitalBar"));
	VitalBar->SetupAttachment(GetCapsuleComponent());
	VitalBar->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
	VitalBar->SetWidgetSpace(EWidgetSpace::Screen);
	VitalBar->SetDrawAtDesiredSize(true);
	VitalBar->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	CombatTextClass = APTCombatTextActor::StaticClass();
}

UAbilitySystemComponent* APTCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystem;
}

bool APTCharacterBase::IsNetRelevantFor(const AActor* RealViewer, const AActor* ViewTarget, const FVector& SrcLocation) const
{
	return Super::IsNetRelevantFor(RealViewer, ViewTarget, PTNetRelevancy::GetViewerLocation(RealViewer, ViewTarget, SrcLocation));
}

FPTHostilityInfo APTCharacterBase::GetHostilityInfo() const
{
	FPTHostilityInfo Info;
	Info.Actor = this;
	Info.Faction = EPTFaction::Wild;
	return Info;
}

void APTCharacterBase::BeginPlay()
{
	Super::BeginPlay();
	// On the bodies' grid: moves ask it for their victims (night item 21).
	if (UPTBodyGridSubsystem* Grid = UPTBodyGridSubsystem::Get(this))
	{
		Grid->Register(this);
	}
	// The widget component created its widget in its own BeginPlay; give it the ASC if we already have one.
	UpdateVitalBarView();
	if (GetNetMode() != NM_DedicatedServer)
	{
		const float Interval = GetDefault<UPTRenderingSettings>()->NameplateCheckInterval;
		// A random first delay spreads the bodies' checks over the interval.
		GetWorldTimerManager().SetTimer(NameplateTimer, this, &ThisClass::UpdateNameVisibility, Interval, /*bLoop*/ true, FMath::FRandRange(0.f, Interval));
	}
}

void APTCharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPTBodyGridSubsystem* Grid = UPTBodyGridSubsystem::Get(this))
	{
		Grid->Unregister(this);
	}
	UninitAbilitySystem();
	Super::EndPlay(EndPlayReason);
}

void APTCharacterBase::InitAbilitySystem(UAbilitySystemComponent* ASC, AActor* OwnerActor)
{
	if (!ASC || !OwnerActor)
	{
		return;
	}
	if (AbilitySystem == ASC && ASC->GetAvatarActor() == this)
	{
		return;
	}
	UninitAbilitySystem();

	AbilitySystem = ASC;
	ASC->InitAbilityActorInfo(OwnerActor, this);

	MoveSpeedChangedHandle = ASC->GetGameplayAttributeValueChangeDelegate(UPTMovementSet::GetMoveSpeedAttribute())
		.AddUObject(this, &ThisClass::OnMoveSpeedChanged);
	ApplyMoveSpeed(ASC->GetNumericAttribute(UPTMovementSet::GetMoveSpeedAttribute()));

	HealthChangedHandle = ASC->GetGameplayAttributeValueChangeDelegate(UPTVitalSet::GetHealthAttribute()).AddUObject(this, &ThisClass::OnHealthChanged);

	DeadTagChangedHandle = ASC->RegisterGameplayTagEvent(PTTags::State_Dead, EGameplayTagEventType::NewOrRemoved)
		.AddUObject(this, &ThisClass::OnDeadTagChanged);
	if (ASC->HasMatchingGameplayTag(PTTags::State_Dead))
	{
		OnDeadTagChanged(PTTags::State_Dead, 1); // joined, or became relevant, while dead
	}

	UpdateVitalBarView();
}

void APTCharacterBase::UninitAbilitySystem()
{
	if (!AbilitySystem)
	{
		return;
	}
	AbilitySystem->GetGameplayAttributeValueChangeDelegate(UPTMovementSet::GetMoveSpeedAttribute()).Remove(MoveSpeedChangedHandle);
	AbilitySystem->UnregisterGameplayTagEvent(DeadTagChangedHandle, PTTags::State_Dead, EGameplayTagEventType::NewOrRemoved);
	AbilitySystem->GetGameplayAttributeValueChangeDelegate(UPTVitalSet::GetHealthAttribute()).Remove(HealthChangedHandle);
	HealthChangedHandle.Reset();
	MoveSpeedChangedHandle.Reset();
	DeadTagChangedHandle.Reset();

	// A new body may already have taken over (respawn); only clear the avatar if it is still this one.
	if (AbilitySystem->GetAvatarActor_Direct() == this)
	{
		AbilitySystem->SetAvatarActor(nullptr);
	}
	AbilitySystem = nullptr;
	UpdateVitalBarView();
}

void APTCharacterBase::UpdateVitalBarView()
{
	if (IPTAbilitySystemView* View = Cast<IPTAbilitySystemView>(VitalBar ? VitalBar->GetUserWidgetObject() : nullptr))
	{
		View->SetAbilitySystem(AbilitySystem);
	}
	RefreshNameplate();
}

void APTCharacterBase::RefreshNameplate()
{
	if (IPTAbilitySystemView* View = Cast<IPTAbilitySystemView>(VitalBar ? VitalBar->GetUserWidgetObject() : nullptr))
	{
		View->SetDisplayName(GetNameplateText());
		View->SetNameVisible(bNameVisible);
	}
}

void APTCharacterBase::UpdateNameVisibility()
{
	const APlayerController* Local = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	const APawn* Viewer = Local ? Local->GetPawn() : nullptr;
	// From the local body, like relevancy (ADR-010); no body yet (pick screen): show nothing far, keep the rest.
	const bool bVisible = Viewer && FVector::DistSquared(Viewer->GetActorLocation(), GetActorLocation())
		<= FMath::Square(GetDefault<UPTRenderingSettings>()->NameplateMaxDistance);
	if (bVisible == bNameVisible)
	{
		return;
	}
	bNameVisible = bVisible;
	if (IPTAbilitySystemView* View = Cast<IPTAbilitySystemView>(VitalBar ? VitalBar->GetUserWidgetObject() : nullptr))
	{
		View->SetNameVisible(bNameVisible);
	}
}

void APTCharacterBase::OnMoveSpeedChanged(const FOnAttributeChangeData& Data)
{
	ApplyMoveSpeed(Data.NewValue);
}

void APTCharacterBase::ApplyMoveSpeed(float MoveSpeed)
{
	// 0 means the attributes are not initialized yet (they can replicate after the body): keep the movement default.
	// Rooting a body (freeze, sleep) is a state tag, not MoveSpeed 0.
	if (MoveSpeed <= 0.f)
	{
		return;
	}
	GetCharacterMovement()->MaxWalkSpeed = bHeldStill ? 0.f : MoveSpeed * MoveSpeedScale;
}

void APTCharacterBase::HoldStill(float Seconds)
{
	if (Seconds <= 0.f || !HasAuthority() || !GetWorld())
	{
		return;
	}
	bHeldStill = true;
	GetCharacterMovement()->StopMovementImmediately();
	if (AbilitySystem)
	{
		ApplyMoveSpeed(AbilitySystem->GetNumericAttribute(UPTMovementSet::GetMoveSpeedAttribute()));
	}
	GetWorldTimerManager().SetTimer(HoldTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		bHeldStill = false;
		if (AbilitySystem)
		{
			ApplyMoveSpeed(AbilitySystem->GetNumericAttribute(UPTMovementSet::GetMoveSpeedAttribute()));
		}
	}), Seconds, false);
}

void APTCharacterBase::SetMoveSpeedScale(float Scale)
{
	MoveSpeedScale = FMath::Max(Scale, 0.05f);
	if (AbilitySystem)
	{
		ApplyMoveSpeed(AbilitySystem->GetNumericAttribute(UPTMovementSet::GetMoveSpeedAttribute()));
	}
}

void APTCharacterBase::OnDeadTagChanged(const FGameplayTag /*Tag*/, int32 NewCount)
{
	const bool bNowDead = NewCount > 0;
	if (bNowDead != bDead)
	{
		bDead = bNowDead;
		OnDeathStateChanged(bDead);
	}
}

void APTCharacterBase::OnDeathStateChanged(bool bIsDead)
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (bIsDead)
	{
		// Every machine stops the body, so the owner's prediction agrees with the server.
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
		PlayDeathMontage();
	}
	else
	{
		Movement->SetMovementMode(MOVE_Walking);
		StopAnimMontage();
	}
}

bool APTCharacterBase::ShowsPresentation() const
{
	return !IsNetMode(NM_DedicatedServer);
}

void APTCharacterBase::PlayDeathMontage()
{
	if (!ShowsPresentation() || DeathMontage.IsNull())
	{
		return;
	}
	TWeakObjectPtr<ThisClass> WeakThis(this);
	UAssetManager::GetStreamableManager().RequestAsyncLoad(DeathMontage.ToSoftObjectPath(), [WeakThis]()
	{
		ThisClass* Self = WeakThis.Get();
		UAnimMontage* Montage = Self ? Self->DeathMontage.Get() : nullptr;
		if (!Montage || !Self->bDead)
		{
			return; // respawned (or destroyed) while it loaded
		}
		PTAnimation::WarnIfRootMotion(Montage, Self, TEXT("death"));
		Self->PlayAnimMontage(Montage);
	});
}

void APTCharacterBase::HandleGameplayCue(AActor* MyTarget, FGameplayTag EventTag, EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters)
{
	IGameplayCueInterface::HandleGameplayCue(MyTarget, EventTag, EventType, Parameters);

	if (EventType != EGameplayCueEvent::Executed || !ShowsPresentation())
	{
		return;
	}
	if (EventTag == PTTags::GameplayCue_Combat_Hit || EventTag == PTTags::GameplayCue_Combat_Miss)
	{
		SpawnCombatText(FMath::RoundToInt(Parameters.RawMagnitude), PTCombat::GetHitKind(Parameters.NormalizedMagnitude, EventTag == PTTags::GameplayCue_Combat_Miss));
		if (EventTag == PTTags::GameplayCue_Combat_Hit)
		{
			FGameplayTag MoveType;
			for (const FGameplayTag& Tag : Parameters.AggregatedSourceTags)
			{
				if (Tag.MatchesTag(PTTags::Type) && Tag != PTTags::Type)
				{
					MoveType = Tag;
					break;
				}
			}
			APTMoveVfxActor::SpawnHit(*this, MoveType, Cast<UPTMoveData>(Parameters.GetSourceObject()));
		}
	}
}

int32 APTCharacterBase::HealShown(float OldHealth, float NewHealth, float MinShown)
{
	const float Gain = NewHealth - OldHealth;
	return OldHealth > 0.f && Gain >= FMath::Max(MinShown, UE_KINDA_SMALL_NUMBER) ? FMath::RoundToInt32(Gain) : 0;
}

void APTCharacterBase::OnHealthChanged(const FOnAttributeChangeData& Data)
{
	// Local and cosmetic: every machine that draws this body sees its health (it replicates to everyone).
	const int32 Amount = ShowsPresentation() && GetGameTimeSinceCreation() > HealTextQuietSeconds ? HealShown(Data.OldValue, Data.NewValue, MinHealShown) : 0;
	UClass* TextClass = Amount > 0 ? CombatTextClass.LoadSynchronous() : nullptr; // tiny class; the default is native
	if (!TextClass)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (APTCombatTextActor* HealText = GetWorld()->SpawnActor<APTCombatTextActor>(TextClass, GetActorLocation() + CombatTextOffset, FRotator::ZeroRotator, Params))
	{
		HealText->ShowHeal(Amount);
	}
}

void APTCharacterBase::SpawnCombatText(int32 Damage, PTCombat::EHitKind Kind)
{
	UClass* TextClass = CombatTextClass.LoadSynchronous(); // tiny class; the default is native
	if (!TextClass)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (APTCombatTextActor* CombatText = GetWorld()->SpawnActor<APTCombatTextActor>(TextClass, GetActorLocation() + CombatTextOffset, FRotator::ZeroRotator, Params))
	{
		CombatText->Show(Damage, Kind);
	}
}

void APTCharacterBase::SpawnFloatingText(const FText& Line, PTCombat::EHitKind Kind, float VerticalOffset)
{
	if (!ShowsPresentation() || Line.IsEmpty() || (Kind != PTCombat::EHitKind::Experience && Kind != PTCombat::EHitKind::Item))
	{
		return;
	}
	UClass* TextClass = CombatTextClass.LoadSynchronous(); // tiny class; the default is native
	if (!TextClass)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Location = GetActorLocation() + CombatTextOffset + FVector(0.f, 0.f, VerticalOffset);
	if (APTCombatTextActor* FloatingText = GetWorld()->SpawnActor<APTCombatTextActor>(TextClass, Location, FRotator::ZeroRotator, Params))
	{
		FloatingText->ShowText(Line, Kind);
	}
}
