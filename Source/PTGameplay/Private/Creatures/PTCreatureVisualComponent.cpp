// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureVisualComponent.h"
#include "Creatures/PTCreatureVariants.h"
#include "Characters/PTCreatureCharacter.h"
#include "Attributes/PTVitalSet.h"
#include "Characters/PTCharacterBase.h"
#include "Combat/PTHitShake.h"
#include "Creatures/PTCreatureAnimInstance.h"
#include "Creatures/PTCreatureArchetype.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTLocalCreatureVisuals.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInterface.h"

namespace PTCreatureVisualsPrivate
{
	constexpr int32 IdleBreakIndex = -1;
}

bool PTCreatureVisuals::ShouldLoadVisuals(ENetMode NetMode)
{
	return NetMode != NM_DedicatedServer;
}

PTCreatureVisuals::EPTShinyLook PTCreatureVisuals::ChooseShinyLook(bool bIsShiny, int32 NumShinyMaterials)
{
	return !bIsShiny ? EPTShinyLook::None : NumShinyMaterials > 0 ? EPTShinyLook::Textures : EPTShinyLook::Tint;
}

float PTCreatureVisuals::ComputeVitality(float Health, float MaxHealth, bool bDead, float FaintVitality)
{
	if (bDead)
	{
		return FMath::Clamp(FaintVitality, 0.f, 1.f);
	}
	return MaxHealth > 0.f ? FMath::Clamp(Health / MaxHealth, 0.f, 1.f) : 1.f;
}

UPTCreatureVisualComponent::UPTCreatureVisualComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

void UPTCreatureVisualComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindAbilitySystem();
	for (TSharedPtr<FStreamableHandle>* Handle : { &SpeciesHandle, &ArchetypeHandle, &AssetsHandle })
	{
		if (Handle->IsValid())
		{
			(*Handle)->CancelHandle();
			Handle->Reset();
		}
	}
	Super::EndPlay(EndPlayReason);
}

// --- Species → visual ----------------------------------------------------------------------------------------------

void UPTCreatureVisualComponent::ShowSpecies(int32 SpeciesId)
{
	if (!PTCreatureVisuals::ShouldLoadVisuals(GetNetMode()) || SpeciesId <= 0 || SpeciesId == ShownSpeciesId)
	{
		return;
	}
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	if (!Catalog)
	{
		return;
	}
	ShownSpeciesId = SpeciesId;
	Species = nullptr;

#if !UE_BUILD_SHIPPING
	if (!bLocalVisualsAsked)
	{
		bLocalVisualsAsked = true;
		Catalog->RequestLocalVisuals([WeakThis = TWeakObjectPtr<ThisClass>(this)](const UPTLocalCreatureVisuals* Visuals)
		{
			if (ThisClass* Self = WeakThis.Get())
			{
				Self->LocalVisuals = Visuals;
				Self->bLocalVisualsReady = true;
				Self->Resolve();
			}
		});
	}
#else
	bLocalVisualsReady = true;
#endif

	// Asynchronous (rule 6), like the server's attributes: at once if the species is already in memory.
	SpeciesHandle = Catalog->RequestSpecies({ SpeciesId }, [WeakThis = TWeakObjectPtr<ThisClass>(this)]()
	{
		if (ThisClass* Self = WeakThis.Get())
		{
			Self->OnSpeciesReady();
		}
	});
}

void UPTCreatureVisualComponent::RefreshLook()
{
	if (PTCreatureVisuals::ShouldLoadVisuals(GetNetMode()) && Species && bLocalVisualsReady)
	{
		Resolve();
	}
}

void UPTCreatureVisualComponent::OnSpeciesReady()
{
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	Species = Catalog ? Catalog->FindLoadedSpecies(ShownSpeciesId) : nullptr;
	if (APTCharacterBase* Body = Cast<APTCharacterBase>(GetOwner()))
	{
		Body->RefreshNameplate(); // the name is the species' (String Table)
	}
	Resolve();
}

void UPTCreatureVisualComponent::Resolve()
{
	if (!Species || !bLocalVisualsReady)
	{
		return; // waiting for the other half
	}
	const FPTCreatureVisual* Visual = UPTLocalCreatureVisuals::ResolveVisual(Species, LocalVisuals);
	if (!Visual)
	{
		UE_LOG(LogPTGameplay, Verbose, TEXT("%s: species %d has no visual; the body stays as it is"), *GetNameSafe(GetOwner()), ShownSpeciesId);
		return;
	}
	PendingVisual = *Visual;

	// The clips: the local placeholder set for this archetype, else the archetype asset's own.
	const FName ArchetypeName(*Species->Archetype.ToSoftObjectPath().GetAssetName());
	const FPTLocalArchetypeAnimations* LocalClips = LocalVisuals ? LocalVisuals->FindArchetypeAnimations(ArchetypeName) : nullptr;
	if (LocalClips || Species->Archetype.IsNull())
	{
		TArray<FSoftObjectPath> Clips;
		PendingClips.Reset();
		PendingMoveFamilies.Reset();
		if (LocalClips)
		{
			for (const FPTCreatureAnimEntry& Entry : LocalClips->Slots)
			{
				PendingClips.Emplace(static_cast<int32>(Entry.Slot), Entry.Animation.ToSoftObjectPath());
			}
			for (const TSoftObjectPtr<UAnimSequenceBase>& IdleBreak : LocalClips->IdleBreaks)
			{
				PendingClips.Emplace(PTCreatureVisualsPrivate::IdleBreakIndex, IdleBreak.ToSoftObjectPath());
			}
			for (const TPair<FName, TSoftObjectPtr<UAnimSequenceBase>>& Family : LocalClips->MoveFamilies)
			{
				PendingMoveFamilies.Add(Family.Key, Family.Value.ToSoftObjectPath());
			}
			SetEmoteClips(LocalClips->Emotes, Clips);
		}
		for (const TPair<int32, FSoftObjectPath>& Clip : PendingClips)
		{
			Clips.Add(Clip.Value);
		}
		for (const TPair<FName, FSoftObjectPath>& Family : PendingMoveFamilies)
		{
			Clips.Add(Family.Value);
		}
		LoadVisual(PendingVisual, Clips);
		return;
	}
	ArchetypeHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Species->Archetype.ToSoftObjectPath(),
		FStreamableDelegate::CreateWeakLambda(this, [this]()
		{
			const UPTCreatureArchetype* Archetype = Species ? Species->Archetype.Get() : nullptr;
			TArray<FSoftObjectPath> Clips;
			PendingClips.Reset();
			PendingMoveFamilies.Reset();
			if (Archetype)
			{
				for (const FPTCreatureAnimEntry& Entry : Archetype->Slots)
				{
					PendingClips.Emplace(static_cast<int32>(Entry.Slot), Entry.Animation.ToSoftObjectPath());
				}
				for (const TSoftObjectPtr<UAnimSequenceBase>& IdleBreak : Archetype->IdleBreaks)
				{
					PendingClips.Emplace(PTCreatureVisualsPrivate::IdleBreakIndex, IdleBreak.ToSoftObjectPath());
				}
				for (const TPair<FName, TSoftObjectPtr<UAnimSequenceBase>>& Family : Archetype->MoveFamilies)
				{
					PendingMoveFamilies.Add(Family.Key, Family.Value.ToSoftObjectPath());
				}
				SetEmoteClips(Archetype->Emotes, Clips);
			}
			for (const TPair<int32, FSoftObjectPath>& Clip : PendingClips)
			{
				Clips.Add(Clip.Value);
			}
			for (const TPair<FName, FSoftObjectPath>& Family : PendingMoveFamilies)
			{
				Clips.Add(Family.Value);
			}
			LoadVisual(PendingVisual, Clips);
		}));
}

void UPTCreatureVisualComponent::LoadVisual(const FPTCreatureVisual& Visual, const TArray<FSoftObjectPath>& ClipPaths)
{
	TArray<FSoftObjectPath> Paths = ClipPaths;
	Paths.Add(Visual.Mesh.ToSoftObjectPath());
	for (const TSoftObjectPtr<UMaterialInterface>& Material : Visual.Materials)
	{
		Paths.Add(Material.ToSoftObjectPath());
	}
	const APTCreatureCharacter* Creature = Cast<APTCreatureCharacter>(GetOwner());
	if (PTCreatureVisuals::ChooseShinyLook(Creature && Creature->IsShiny(), Visual.ShinyMaterials.Num()) == PTCreatureVisuals::EPTShinyLook::Textures)
	{
		for (const TSoftObjectPtr<UMaterialInterface>& Material : Visual.ShinyMaterials)
		{
			Paths.Add(Material.ToSoftObjectPath());
		}
	}
	Paths.RemoveAll([](const FSoftObjectPath& Path) { return Path.IsNull(); });
	AssetsHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths,
		FStreamableDelegate::CreateWeakLambda(this, [this]() { ApplyLoaded(); }));
}

void UPTCreatureVisualComponent::ApplyLoaded()
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	USkeletalMesh* SkeletalMesh = PendingVisual.Mesh.Get();
	if (!Mesh || !SkeletalMesh)
	{
		UE_LOG(LogPTGameplay, Warning, TEXT("%s: the visual of species %d did not load (%s)"), *GetNameSafe(GetOwner()), ShownSpeciesId, *PendingVisual.Mesh.ToString());
		return;
	}

	Mesh->SetSkeletalMeshAsset(SkeletalMesh);
	for (int32 Index = 0; Index < PendingVisual.Materials.Num(); ++Index)
	{
		if (UMaterialInterface* Material = PendingVisual.Materials[Index].Get())
		{
			Mesh->SetMaterial(Index, Material); // shared instances; per-body values go through CPD (ADR-007)
		}
	}
	const APTCreatureCharacter* Creature = Cast<APTCreatureCharacter>(Character);
	const PTCreatureVisuals::EPTShinyLook ShinyLook = PTCreatureVisuals::ChooseShinyLook(
		Creature && Creature->IsShiny(), PendingVisual.ShinyMaterials.Num());
	if (ShinyLook == PTCreatureVisuals::EPTShinyLook::Textures)
	{
		for (int32 Index = 0; Index < PendingVisual.ShinyMaterials.Num(); ++Index)
		{
			if (UMaterialInterface* Material = PendingVisual.ShinyMaterials[Index].Get())
			{
				Mesh->SetMaterial(Index, Material);
			}
		}
	}
	// The mesh's origin is at its feet: put the feet on the capsule's bottom, scale around them, face +X.
	const float HalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	Mesh->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -HalfHeight), FRotator(0.f, PendingVisual.YawOffset, 0.f));
	// ACharacter caches the mesh offset at spawn and network smoothing puts the mesh back there on every simulated proxy:
	// cache the new one, or clients pull the feet back to the capsule's centre (the S4 "floating, sinking" bug).
	Character->CacheInitialMeshOffset(FVector(0.f, 0.f, -HalfHeight), FRotator(0.f, PendingVisual.YawOffset, 0.f));
	// A Leader is drawn a little bigger (ADR-019), every body a little bigger than its model (BodyVisualScale); the capsule
	// stays the species'.
	const EPTCreatureVariant DrawnVariant = !Creature ? EPTCreatureVariant::Normal
		: Creature->IsPossessed() ? EPTCreatureVariant::CaptainShadow : Creature->GetVariant();
	const float Scale = PendingVisual.Scale * PTCreatureVariants::GetVisualScale(DrawnVariant) * GetDefault<UPTCreatureSettings>()->BodyVisualScale;
	Mesh->SetRelativeScale3D(FVector(Scale));
	Mesh->SetVisibility(true, true);
	// The gold tint is the fallback only; a species with authored shiny textures uses those instead.
	Mesh->SetCustomPrimitiveDataFloat(PTCreatureVisuals::ShinyCpdIndex, ShinyLook == PTCreatureVisuals::EPTShinyLook::Tint ? 1.f : 0.f);
	Mesh->SetCustomPrimitiveDataFloat(PTCreatureVisuals::ShadowCpdIndex, Creature && Creature->LooksShadow() ? 1.f : 0.f);

	Mesh->SetAnimInstanceClass(UPTCreatureAnimInstance::StaticClass());
	if (UPTCreatureAnimInstance* Anim = GetAnimInstance())
	{
		TMap<EPTCreatureAnimSlot, TObjectPtr<UAnimSequenceBase>> Slots;
		TMap<FName, TObjectPtr<UAnimSequenceBase>> MoveFamilies;
		TArray<TObjectPtr<UAnimSequenceBase>> IdleBreaks;
		for (const TPair<int32, FSoftObjectPath>& Clip : PendingClips)
		{
			UAnimSequenceBase* Sequence = Cast<UAnimSequenceBase>(Clip.Value.ResolveObject());
			if (!Sequence)
			{
				continue;
			}
			if (Clip.Key == PTCreatureVisualsPrivate::IdleBreakIndex)
			{
				IdleBreaks.Add(Sequence);
			}
			else
			{
				Slots.Add(static_cast<EPTCreatureAnimSlot>(Clip.Key), Sequence);
			}
		}
		for (const TPair<FName, FSoftObjectPath>& Family : PendingMoveFamilies)
		{
			if (UAnimSequenceBase* Sequence = Cast<UAnimSequenceBase>(Family.Value.ResolveObject()))
			{
				MoveFamilies.Add(Family.Key, Sequence);
			}
		}
		Anim->SetClips(Slots, MoveFamilies, IdleBreaks);
		Anim->SetDead(bDead);
	}

	// The vitals bar sits just above the body.
	if (const APTCharacterBase* Body = Cast<APTCharacterBase>(Character))
	{
		if (UWidgetComponent* Bar = Body->GetVitalBar())
		{
			const float Top = SkeletalMesh->GetImportedBounds().GetBox().Max.Z * Scale;
			FVector Location = Bar->GetRelativeLocation();
			Location.Z = Top - HalfHeight + GetDefault<UPTCreatureSettings>()->VitalBarMargin;
			Bar->SetRelativeLocation(Location);
		}
	}
	bVisualApplied = true;
	UpdateVitality();
	UE_LOG(LogPTGameplay, Verbose, TEXT("%s: visual of species %d applied (%s, %d clips)"), *GetNameSafe(GetOwner()), ShownSpeciesId, *SkeletalMesh->GetName(), PendingClips.Num());
}

UPTCreatureAnimInstance* UPTCreatureVisualComponent::GetAnimInstance() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	return Character && Character->GetMesh() ? Cast<UPTCreatureAnimInstance>(Character->GetMesh()->GetAnimInstance()) : nullptr;
}

// --- Ability system → Vitality, hit, faint ---------------------------------------------------------------------------

void UPTCreatureVisualComponent::BindAbilitySystem(UAbilitySystemComponent* ASC)
{
	if (!ASC || !PTCreatureVisuals::ShouldLoadVisuals(GetNetMode()) || AbilitySystem.Get() == ASC)
	{
		return;
	}
	UnbindAbilitySystem();
	AbilitySystem = ASC;
	HealthHandle = ASC->GetGameplayAttributeValueChangeDelegate(UPTVitalSet::GetHealthAttribute()).AddUObject(this, &ThisClass::OnHealthChanged);
	MaxHealthHandle = ASC->GetGameplayAttributeValueChangeDelegate(UPTVitalSet::GetMaxHealthAttribute()).AddUObject(this, &ThisClass::OnHealthChanged);
	DeadHandle = ASC->RegisterGameplayTagEvent(PTTags::State_Dead, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ThisClass::OnDeadTagChanged);
	bDead = ASC->HasMatchingGameplayTag(PTTags::State_Dead);
	UpdateVitality();
}

void UPTCreatureVisualComponent::UnbindAbilitySystem()
{
	if (UAbilitySystemComponent* ASC = AbilitySystem.Get())
	{
		ASC->GetGameplayAttributeValueChangeDelegate(UPTVitalSet::GetHealthAttribute()).Remove(HealthHandle);
		ASC->GetGameplayAttributeValueChangeDelegate(UPTVitalSet::GetMaxHealthAttribute()).Remove(MaxHealthHandle);
		ASC->UnregisterGameplayTagEvent(DeadHandle, PTTags::State_Dead, EGameplayTagEventType::NewOrRemoved);
	}
	AbilitySystem.Reset();
	HealthHandle.Reset();
	MaxHealthHandle.Reset();
	DeadHandle.Reset();
}

void UPTCreatureVisualComponent::OnHealthChanged(const FOnAttributeChangeData& Data)
{
	if (Data.Attribute == UPTVitalSet::GetHealthAttribute() && Data.NewValue < Data.OldValue)
	{
		PlayHitFlash(); // the last hit flashes too
		if (const AActor* Body = GetOwner())
		{
			PTHitShake::NotifyHit(*Body); // and the camera of the player it concerns shakes
		}
		if (UPTCreatureAnimInstance* Anim = bDead ? nullptr : GetAnimInstance())
		{
			Anim->PlayHit();
		}
	}
	UpdateVitality();
}

float PTCreatureVisuals::ComputeFade(float From, float To, float Elapsed, float Duration)
{
	return Duration <= 0.f ? To : FMath::Lerp(From, To, FMath::Clamp(Elapsed / Duration, 0.f, 1.f));
}

void UPTCreatureVisualComponent::WriteCpd(int32 Index, float Value)
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr)
	{
		Mesh->SetCustomPrimitiveDataFloat(Index, Value);
	}
}

void UPTCreatureVisualComponent::PlayHitFlash()
{
	UWorld* World = GetWorld();
	if (!World || !PTCreatureVisuals::ShouldLoadVisuals(GetNetMode()))
	{
		return;
	}
	++HitFlashCount;
	WriteCpd(PTCreatureVisuals::HitFlashCpdIndex, 1.f);
	World->GetTimerManager().SetTimer(FlashTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { WriteCpd(PTCreatureVisuals::HitFlashCpdIndex, 0.f); }),
		FMath::Max(GetDefault<UPTCreatureSettings>()->HitFlashSeconds, UE_KINDA_SMALL_NUMBER), false);
}

void UPTCreatureVisualComponent::PlayEvolveGlow(float Seconds)
{
	UWorld* World = GetWorld();
	if (!World || !PTCreatureVisuals::ShouldLoadVisuals(GetNetMode()) || Seconds <= 0.f)
	{
		return;
	}
	GlowStart = World->GetTimeSeconds();
	GlowSeconds = Seconds;
	// A short timer instead of a tick: a pulse that quickens and brightens until the body is all light.
	World->GetTimerManager().SetTimer(GlowTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		const UWorld* Now = GetWorld();
		const float Progress = Now ? FMath::Clamp(static_cast<float>((Now->GetTimeSeconds() - GlowStart) / FMath::Max(GlowSeconds, 0.01f)), 0.f, 1.f) : 1.f;
		const float Pulse = 0.5f + 0.5f * FMath::Sin(Progress * Progress * 40.f);
		WriteCpd(PTCreatureVisuals::HitFlashCpdIndex, Progress >= 1.f ? 0.f : FMath::Lerp(Pulse * 0.6f, 1.f, Progress));
		if (Progress >= 1.f && Now)
		{
			Now->GetTimerManager().ClearTimer(GlowTimer);
		}
	}), 1.f / 30.f, true);
}

void UPTCreatureVisualComponent::FadeTo(bool bOut, float Seconds)
{
	UWorld* World = GetWorld();
	if (!World || !PTCreatureVisuals::ShouldLoadVisuals(GetNetMode()))
	{
		return;
	}
	FadeFrom = Fade;
	FadeTarget = bOut ? 1.f : 0.f;
	FadeDuration = Seconds;
	FadeStart = World->GetTimeSeconds();
	StepFade();
	if (Fade != FadeTarget)
	{
		// A short timer instead of a tick (CLAUDE.md): only while a fade runs.
		World->GetTimerManager().SetTimer(FadeTimer, this, &ThisClass::StepFade, 1.f / 30.f, true);
	}
}

void UPTCreatureVisualComponent::StepFade()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	Fade = PTCreatureVisuals::ComputeFade(FadeFrom, FadeTarget, static_cast<float>(World->GetTimeSeconds() - FadeStart), FadeDuration);
	WriteCpd(PTCreatureVisuals::FadeCpdIndex, Fade);
	if (Fade == FadeTarget)
	{
		World->GetTimerManager().ClearTimer(FadeTimer);
	}
}

void UPTCreatureVisualComponent::OnDeadTagChanged(const FGameplayTag /*Tag*/, int32 NewCount)
{
	bDead = NewCount > 0;
	if (UPTCreatureAnimInstance* Anim = GetAnimInstance())
	{
		Anim->SetDead(bDead);
	}
	// A fainted wild body dissolves over its last seconds (DitherFade); a body that gets up again is solid at once.
	if (UWorld* World = GetWorld())
	{
		const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
		const APTCreatureCharacter* Creature = Cast<APTCreatureCharacter>(GetOwner());
		World->GetTimerManager().ClearTimer(BodyFadeTimer);
		if (!bDead)
		{
			FadeTo(/*bOut*/ false, 0.f);
		}
		else if (Creature && !Creature->IsPartner() && Settings->BodyFadeSeconds > 0.f)
		{
			World->GetTimerManager().SetTimer(BodyFadeTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				FadeTo(/*bOut*/ true, GetDefault<UPTCreatureSettings>()->BodyFadeSeconds);
			}), FMath::Max(Settings->FaintDespawnDelay - Settings->BodyFadeSeconds, UE_KINDA_SMALL_NUMBER), false);
		}
	}
	UpdateVitality();
}

void UPTCreatureVisualComponent::UpdateVitality()
{
	const UAbilitySystemComponent* ASC = AbilitySystem.Get();
	const float Health = ASC ? ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) : 1.f;
	const float MaxHealth = ASC ? ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()) : 1.f;
	Vitality = PTCreatureVisuals::ComputeVitality(Health, MaxHealth, bDead, GetDefault<UPTCreatureSettings>()->FaintVitality);
	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (USkeletalMeshComponent* Mesh = Character->GetMesh())
		{
			Mesh->SetCustomPrimitiveDataFloat(PTCreatureVisuals::VitalityCpdIndex, Vitality);
		}
	}
}

void UPTCreatureVisualComponent::SetEmoteClips(const TMap<FName, TSoftObjectPtr<UAnimSequenceBase>>& Emotes, TArray<FSoftObjectPath>& OutPaths)
{
	EmoteClips.Reset();
	for (const TPair<FName, TSoftObjectPtr<UAnimSequenceBase>>& Emote : Emotes)
	{
		if (!Emote.Value.IsNull())
		{
			EmoteClips.Add(Emote.Key, Emote.Value.ToSoftObjectPath());
			OutPaths.Add(Emote.Value.ToSoftObjectPath());
		}
	}
}

void UPTCreatureVisualComponent::HandleClipEmote(FName Id, bool bPlaying)
{
	UPTCreatureAnimInstance* Anim = GetAnimInstance();
	if (!Anim)
	{
		return;
	}
	if (!bPlaying)
	{
		Anim->StopEmote();
		return;
	}
	// Loaded with the body's other clips; a body without the clip (no placeholders on this machine) just stands.
	const FSoftObjectPath* Path = EmoteClips.Find(Id);
	if (UAnimSequenceBase* Clip = Path ? Cast<UAnimSequenceBase>(Path->ResolveObject()) : nullptr)
	{
		Anim->PlayEmote(Clip);
	}
}

void UPTCreatureVisualComponent::PlayMoveClip(FName Family, bool bPhysical)
{
	if (UPTCreatureAnimInstance* Anim = GetAnimInstance())
	{
		Anim->PlayMove(Family, bPhysical);
	}
}
