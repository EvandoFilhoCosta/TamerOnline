// Copyright TamerOnline. All Rights Reserved.

#include "Appearance/PTAppearanceComponent.h"
#include "TimerManager.h"
#include "Emote/PTEmoteSet.h"
#include "Emote/PTEmoteComponent.h"
#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTAppearanceRules.h"
#include "Appearance/PTAppearanceSettings.h"
#include "Appearance/PTBodyParts.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Animation/AnimSequenceBase.h"
#include "Appearance/PTLocalTrainerVisuals.h"
#include "Appearance/PTLookDefinition.h"
#include "Appearance/PTOutfitDefinition.h"
#include "PTGameplay.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"

UPTAppearanceComponent::UPTAppearanceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UPTAppearanceComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Everyone the trainer is relevant to: the look is public, and relevancy keeps it to players nearby.
	DOREPLIFETIME(UPTAppearanceComponent, Appearance);
	DOREPLIFETIME(UPTAppearanceComponent, Overrides);
}

void UPTAppearanceComponent::BeginPlay()
{
	Super::BeginPlay();
	if (USkeletalMeshComponent* Body = GetBodyMesh())
	{
		BaseAnimClass = Body->GetAnimClass();
		BaseMeshScale = Body->GetRelativeScale3D();
	}
	// A body that arrives with its look already replicated (joined late, became relevant) builds it now.
	RefreshVisuals();
}

void UPTAppearanceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (LoadHandle.IsValid())
	{
		LoadHandle->CancelHandle();
		LoadHandle.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

void UPTAppearanceComponent::SetLocalAppearance(const FPTAppearance& NewAppearance)
{
	if (!ensureMsgf(GetOwner() && !GetOwner()->GetIsReplicated(), TEXT("SetLocalAppearance is for an actor that does not replicate (every machine works its look out)")) || Appearance == NewAppearance)
	{
		return;
	}
	Appearance = NewAppearance;
	RefreshVisuals();
}

void UPTAppearanceComponent::ServerSetAppearance(const FPTAppearance& NewAppearance)
{
	if (!ensureMsgf(GetOwner() && GetOwner()->HasAuthority(), TEXT("ServerSetAppearance is server only")) || Appearance == NewAppearance)
	{
		return;
	}
	Appearance = NewAppearance;
	RefreshVisuals(); // the server gets no OnRep; a listen server or standalone game draws it here
}

void UPTAppearanceComponent::ServerSetLayerLook(EPTAppearanceLayer Layer, uint16 LookId)
{
	if (!ensureMsgf(GetOwner() && GetOwner()->HasAuthority(), TEXT("ServerSetLayerLook is server only")))
	{
		return;
	}
	const FPTAppearanceOverrides Old = Overrides;
	switch (Layer)
	{
	case EPTAppearanceLayer::Transform:
		Overrides.TransformLookId = LookId;
		break;
	case EPTAppearanceLayer::Zone:
		Overrides.ZoneLookId = LookId;
		break;
	default:
		ensureMsgf(false, TEXT("Only Transform and Zone take a look"));
		return;
	}
	if (!(Old == Overrides))
	{
		RefreshVisuals();
	}
}

void UPTAppearanceComponent::OnRep_Appearance()
{
	RefreshVisuals();
}

bool UPTAppearanceComponent::ShowsPresentation() const
{
	return GetOwner() && !GetOwner()->IsNetMode(NM_DedicatedServer);
}

USkeletalMeshComponent* UPTAppearanceComponent::GetBodyMesh() const
{
	// A character's own mesh; on any other actor (an NPC's figure) its skeletal mesh component.
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	return Character ? Character->GetMesh() : GetOwner() ? GetOwner()->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
}

void UPTAppearanceComponent::UpdateEmoteSet()
{
	UPTEmoteComponent* Emote = GetOwner() ? GetOwner()->FindComponentByClass<UPTEmoteComponent>() : nullptr;
	const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog();
	if (!Emote || !Catalog || Appearance.BodyId == 0 || Appearance.BodyId == EmoteSetBody)
	{
		return;
	}
	EmoteSetBody = Appearance.BodyId;
	const FPTBodyEntry* Body = Catalog->FindBody(Appearance.BodyId);
	const TSoftObjectPtr<UPTEmoteSet> Set = Body ? Body->EmoteSet : TSoftObjectPtr<UPTEmoteSet>();
	if (Set.IsNull())
	{
		Emote->SetBodyEmoteSet(nullptr);
		return;
	}
	TWeakObjectPtr<UPTEmoteComponent> WeakEmote(Emote);
	EmoteSetHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Set.ToSoftObjectPath(), [WeakEmote, Set]()
	{
		if (UPTEmoteComponent* Ready = WeakEmote.Get())
		{
			Ready->SetBodyEmoteSet(Set.Get());
		}
	});
}

void UPTAppearanceComponent::ScheduleGesture()
{
	UWorld* World = GetWorld();
	if (!World || Gestures.IsEmpty())
	{
		return;
	}
	const UPTAppearanceSettings* Settings = GetDefault<UPTAppearanceSettings>();
	const float Wait = FMath::FRandRange(Settings->NpcGestureMinSeconds, FMath::Max(Settings->NpcGestureMaxSeconds, Settings->NpcGestureMinSeconds));
	World->GetTimerManager().SetTimer(GestureTimer, this, &ThisClass::PlayGesture, Wait, false);
}

void UPTAppearanceComponent::PlayGesture()
{
	USkeletalMeshComponent* Body = GetBodyMesh();
	UWorld* World = GetWorld();
	const int32 Pick = Gestures.Num() > 0 ? FMath::RandHelper(Gestures.Num()) : INDEX_NONE;
	UAnimSequenceBase* Gesture = Gestures.IsValidIndex(Pick) ? Gestures[Pick].Get() : nullptr;
	if (!Body || !World || !Gesture)
	{
		return;
	}
	// The gesture once, then the idle loop again, then another gesture later.
	Body->PlayAnimation(Gesture, /*bLooping*/ false);
	World->GetTimerManager().SetTimer(GestureTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (USkeletalMeshComponent* Mesh = GetBodyMesh(); Mesh && GestureIdle.IsValid())
		{
			Mesh->PlayAnimation(GestureIdle.Get(), /*bLooping*/ true);
		}
		ScheduleGesture();
	}), FMath::Max(Gesture->GetPlayLength(), 0.5f), false);
}

void UPTAppearanceComponent::RefreshVisuals()
{
	UpdateEmoteSet();
	// Nothing to draw on a dedicated server; a body with no appearance yet keeps its Blueprint defaults.
	if (!ShowsPresentation() || !HasBegunPlay() || Appearance.BodyId == 0)
	{
		return;
	}
	const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog();
	if (!Catalog)
	{
		UE_LOG(LogPTGameplay, Warning, TEXT("%s: no appearance catalog ([/Script/PTGameplay.PTAppearanceSettings], run Tools/unreal/m1_appearance_assets.py)"), *GetNameSafe(GetOwner()));
		return;
	}

	// The character pack that lives only on this machine, when it is there: loaded once, then this runs again.
	if (!bLocalVisualsAsked && UPTLocalTrainerVisuals::IsAvailable())
	{
		bLocalVisualsAsked = true;
		{
			TWeakObjectPtr<ThisClass> WeakSelf(this);
			LocalVisualsHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(UPTLocalTrainerVisuals::AssetPath, [WeakSelf]()
			{
				if (ThisClass* Self = WeakSelf.Get())
				{
					Self->LocalVisuals = Cast<UPTLocalTrainerVisuals>(UPTLocalTrainerVisuals::AssetPath.ResolveObject());
					Self->RefreshVisuals();
				}
			});
			return;
		}
	}

	FPendingVisuals Pending;
	Pending.Resolved = PTAppearance::Resolve(Appearance, Overrides);
	Pending.Colors = Catalog->ResolveColors(Appearance);
	if (const FPTBodyEntry* Body = Catalog->FindBody(Appearance.BodyId))
	{
		Pending.BodyMesh = Body->Mesh;
		Pending.LocalAnimClass = Body->AnimClass;
		Pending.IdleAnimation = IdleOverride.IsNull() ? Body->IdleAnimation : IdleOverride;
		Pending.IdleGestures = Body->IdleGestures;
		Pending.SkinMaterial = Body->SkinMaterial;
	}

	TArray<FSoftObjectPath> ToLoad;
	auto Queue = [&ToLoad](const FSoftObjectPath& Path)
	{
		if (!Path.IsNull())
		{
			ToLoad.AddUnique(Path);
		}
	};
	const FPTLocalTrainerBody* Local = LocalVisuals ? LocalVisuals->FindBody(Appearance.BodyId) : nullptr;
	if (!UPTLocalTrainerVisuals::ShouldUse(UPTLocalTrainerVisuals::IsAvailable(), Local != nullptr, Pending.Resolved.LookId))
	{
		Local = nullptr;
	}
	if (Local)
	{
		Pending.bLocalBody = true;
		Pending.BodyMesh = Local->Body;
		Pending.SkinMaterial.Reset();
		Pending.LocalAnimClass = Local->AnimClass;
		Queue(Pending.LocalAnimClass.ToSoftObjectPath());
		for (const TSoftObjectPtr<USkeletalMesh>& Part : Local->Parts)
		{
			Pending.Parts.Emplace(Part, TSoftObjectPtr<UMaterialInterface>());
			Queue(Part.ToSoftObjectPath());
		}
	}
	Queue(Pending.LocalAnimClass.ToSoftObjectPath());
	// The idle of a figure that never walks (an NPC): asked for with every body, not only the older pack's. Without it
	// the figure stood in its reference pose wherever the clip was not in memory already (the editor's Play).
	Queue(Pending.IdleAnimation.ToSoftObjectPath());
	if (!Cast<ACharacter>(GetOwner()))
	{
		for (const TSoftObjectPtr<UAnimSequenceBase>& Gesture : Pending.IdleGestures)
		{
			Queue(Gesture.ToSoftObjectPath());
		}
	}
	Queue(Pending.BodyMesh.ToSoftObjectPath());
	Queue(Pending.SkinMaterial.ToSoftObjectPath());

	// A hat changes which hair is drawn (a short one under it), never the character's own hair.
	bool bWearsHat = false;
	if (Local)
	{
		// The pack's model is whole: the catalog's outfits are made for the gray body and are not put on it.
	}
	else if (Pending.Resolved.LookId != 0)
	{
		if (const UPTLookDefinition* Look = Catalog->FindLook(Pending.Resolved.LookId))
		{
			Pending.LookMesh = PTAppearance::FindBodyMesh(Look->Meshes, Appearance.BodyId, true);
			Pending.LookMaterial = Look->Material;
			Pending.LookAnimClass = Look->AnimClass;
			Pending.LookScale = Look->VisualScale;
			if (!Look->bKeepsDye)
			{
				Pending.Colors = FPTAppearanceColors();
			}
			Queue(Pending.LookMesh.ToSoftObjectPath());
			Queue(Pending.LookMaterial.ToSoftObjectPath());
			Queue(Pending.LookAnimClass.ToSoftObjectPath());
		}
	}
	else
	{
		for (const uint16 Id : Appearance.Worn)
		{
			const UPTOutfitDefinition* Outfit = Catalog->FindOutfit(Id);
			if (!Outfit)
			{
				continue;
			}
			bWearsHat |= Outfit->OccupiesSlot(EPTOutfitSlot::Hat);
			const TSoftObjectPtr<USkeletalMesh> Mesh = PTAppearance::FindBodyMesh(Outfit->Meshes, Appearance.BodyId, false);
			Pending.Parts.Emplace(Mesh, Outfit->Material);
			Pending.HiddenRegions |= Outfit->HidesBodyRegions;
			Pending.HiddenSlots.Append(Outfit->HidesMaterialSlots);
			Queue(Mesh.ToSoftObjectPath());
			Queue(Outfit->Material.ToSoftObjectPath());
		}
		// The parts of the body chosen from the part catalog: a skinned part follows the pose like an outfit, a rigid
		// one rides its bone; each gets its tint (hair, eyes) as Custom Primitive Data.
		const UPTBodyPartCatalog* PartCatalog = GetDefault<UPTAppearanceSettings>()->GetBodyParts();
		for (int32 Type = 0; PartCatalog && Type < static_cast<int32>(EPTBodyPart::Count); ++Type)
		{
			const FPTBodyPartEntry* Part = PartCatalog->FindPart(static_cast<EPTBodyPart>(Type), Appearance.Parts[Type]);
			if (Part && bWearsHat && Part->Type == EPTBodyPart::Hair && Part->UnderHatPart != 0)
			{
				if (const FPTBodyPartEntry* Under = PartCatalog->FindPart(EPTBodyPart::Hair, Part->UnderHatPart))
				{
					Part = Under;
				}
			}
			if (!Part || !Part->HasVisual())
			{
				continue;
			}
			const FLinearColor Tint = PTBodyParts::TintOf(Part->Type, Appearance, PartCatalog);
			Queue(Part->Material.ToSoftObjectPath());
			if (!Part->Mesh.IsNull())
			{
				if (Part->Type != EPTBodyPart::Head && Part->Type != EPTBodyPart::Underwear)
					Pending.PartTints.Emplace(Pending.Parts.Num(), Tint);
				Pending.Parts.Emplace(Part->Mesh, Part->Material);
				Queue(Part->Mesh.ToSoftObjectPath());
			}
			else
			{
				FPendingVisuals::FRigidPart Rigid;
				Rigid.Mesh = Part->RigidMesh;
				Rigid.Material = Part->Material;
				Rigid.Bone = Part->Bone;
				Rigid.Offset = Part->Offset;
				Rigid.Tint = Tint;
				Pending.RigidParts.Add(Rigid);
				Queue(Part->RigidMesh.ToSoftObjectPath());
			}
		}
		Pending.HeightScale = PTBodyParts::HeightScale(Appearance.Sliders[0]);
	}

	const int32 Sequence = ++RefreshSequence;
	if (LoadHandle.IsValid())
	{
		LoadHandle->CancelHandle();
		LoadHandle.Reset();
	}
	if (ToLoad.IsEmpty())
	{
		ApplyVisuals(Pending);
		return;
	}
	// Until its first look is there the body would show the Blueprint's own mesh, which is somebody else (seconds, in
	// an uncooked game that still has to prepare the assets): it stays unseen instead.
	if (!bLookApplied)
	{
		if (USkeletalMeshComponent* Body = GetBodyMesh())
		{
			Body->SetVisibility(false, /*bPropagateToChildren*/ true);
			bHiddenForLoad = true;
		}
	}
	TWeakObjectPtr<ThisClass> WeakThis(this);
	LoadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(ToLoad, [WeakThis, Sequence, Pending]()
	{
		ThisClass* Self = WeakThis.Get();
		if (Self && Self->RefreshSequence == Sequence) // a newer change supersedes this load
		{
			Self->ApplyVisuals(Pending);
		}
	});
}

void UPTAppearanceComponent::ApplyVisuals(const FPendingVisuals& Pending)
{
	USkeletalMeshComponent* Body = GetBodyMesh();
	if (!Body)
	{
		return;
	}
	bLookApplied = true;
	if (bHiddenForLoad)
	{
		bHiddenForLoad = false;
		Body->SetVisibility(true, /*bPropagateToChildren*/ false);
	}
	if (Pending.Resolved.LookId != 0)
	{
		ApplyLook(*Body, Pending);
	}
	else
	{
		ApplyBody(*Body, Pending);
	}

	// Colors last, on the body and every visible part: Custom Primitive Data only, the materials stay shared.
	PTAppearance::WriteColors(*Body, Pending.Colors);
	const UPTBodyPartCatalog* Palettes = GetDefault<UPTAppearanceSettings>()->GetBodyParts();
	auto WritePalette = [this, Palettes](UPrimitiveComponent& Component)
	{
		const FLinearColor Hair = PTBodyParts::TintOf(EPTBodyPart::Hair, Appearance, Palettes);
		const FLinearColor Eyes = PTBodyParts::TintOf(EPTBodyPart::Eyes, Appearance, Palettes);
		Component.SetCustomPrimitiveDataVector3(PTBodyParts::TintIndex, FVector(Hair.R, Hair.G, Hair.B));
		Component.SetCustomPrimitiveDataVector3(PTBodyParts::EyeTintIndex, FVector(Eyes.R, Eyes.G, Eyes.B));
	};
	WritePalette(*Body);
	for (USkeletalMeshComponent* Part : Parts)
	{
		if (Part && Part->IsVisible())
		{
			PTAppearance::WriteColors(*Part, Pending.Colors);
			WritePalette(*Part);
		}
	}
	const auto WriteTint = [](UPrimitiveComponent& Component, const FLinearColor& Tint)
	{
		Component.SetCustomPrimitiveDataVector3(PTBodyParts::TintIndex, FVector(Tint.R, Tint.G, Tint.B));
	};
	const bool bBodyShown = Pending.Resolved.LookId == 0;
	for (const TPair<int32, FLinearColor>& Tinted : Pending.PartTints)
	{
		if (bBodyShown && Parts.IsValidIndex(Tinted.Key) && Parts[Tinted.Key])
		{
			WriteTint(*Parts[Tinted.Key], Tinted.Value);
		}
	}
	// The rigid parts of the body: one component each, riding its bone; a full look hides them all.
	const int32 NumRigid = bBodyShown ? Pending.RigidParts.Num() : 0;
	for (int32 Index = 0; Index < NumRigid; ++Index)
	{
		const FPendingVisuals::FRigidPart& Rigid = Pending.RigidParts[Index];
		if (!RigidParts.IsValidIndex(Index))
		{
			RigidParts.SetNum(Index + 1);
		}
		if (!RigidParts[Index])
		{
			RigidParts[Index] = NewObject<UStaticMeshComponent>(GetOwner());
			RigidParts[Index]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			RigidParts[Index]->SetCanEverAffectNavigation(false);
			RigidParts[Index]->SetupAttachment(Body);
			RigidParts[Index]->RegisterComponent();
		}
		UStaticMeshComponent* Component = RigidParts[Index];
		Component->SetStaticMesh(Rigid.Mesh.Get());
		Component->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Rigid.Bone);
		Component->SetRelativeTransform(Rigid.Offset);
		Component->EmptyOverrideMaterials();
		if (UMaterialInterface* Material = Rigid.Material.Get())
		{
			for (int32 MaterialSlot = 0; MaterialSlot < Component->GetNumMaterials(); ++MaterialSlot)
			{
				Component->SetMaterial(MaterialSlot, Material);
			}
		}
		WriteTint(*Component, Rigid.Tint);
		Component->SetVisibility(true);
	}
	for (int32 Index = NumRigid; Index < RigidParts.Num(); ++Index)
	{
		if (RigidParts[Index])
		{
			RigidParts[Index]->SetVisibility(false);
		}
	}

	UE_LOG(LogPTGameplay, Verbose, TEXT("%s appearance: layer %s look %d body %s, %d parts, %s, dye R%.2f G%.2f B%.2f (body region)"),
		*GetNameSafe(GetOwner()), *UEnum::GetValueAsString(Pending.Resolved.Layer), Pending.Resolved.LookId,
		*GetNameSafe(Body->GetSkeletalMeshAsset()), Pending.Parts.Num(), *Appearance.ToString(),
		Pending.Colors.Dye[1].R, Pending.Colors.Dye[1].G, Pending.Colors.Dye[1].B);
}

void UPTAppearanceComponent::ApplyBody(USkeletalMeshComponent& Body, const FPendingVisuals& Pending)
{
	USkeletalMesh* BodyMesh = Pending.BodyMesh.Get();
	if (BodyMesh && Body.GetSkeletalMeshAsset() != BodyMesh)
	{
		Body.SetSkeletalMeshAsset(BodyMesh);
	}
	UClass* LocalAnim = Pending.LocalAnimClass.Get();
	const TSubclassOf<UAnimInstance> WantedAnim = LocalAnim ? TSubclassOf<UAnimInstance>(LocalAnim) : BaseAnimClass;
	if (!Cast<ACharacter>(GetOwner()))
	{
		// A figure that never walks (an NPC) has no movement for an animation blueprint to read: it loops its idle.
		if (UAnimSequenceBase* Idle = Pending.IdleAnimation.Get())
		{
			Body.PlayAnimation(Idle, /*bLooping*/ true);
			// Each figure starts somewhere else in the loop, at its own pace: a row of NPCs never breathes in step.
			const float Phase = FMath::Frac(GetTypeHash(GetOwner()->GetFName()) * 0.6180339f);
			Body.SetPosition(Phase * Idle->GetPlayLength(), /*bFireNotifies*/ false);
			Body.SetPlayRate(0.85f + 0.3f * Phase);
			// Now and then a gesture of the body (a stretch, a look at the phone) between the loops.
			GestureIdle = Idle;
			Gestures.Reset();
			for (const TSoftObjectPtr<UAnimSequenceBase>& Gesture : Pending.IdleGestures)
			{
				if (UAnimSequenceBase* Loaded = Gesture.Get(); Loaded && Loaded != Idle)
				{
					Gestures.Add(Loaded);
				}
			}
			ScheduleGesture();
		}
	}
	else if (WantedAnim && Body.GetAnimClass() != WantedAnim)
	{
		Body.SetAnimInstanceClass(WantedAnim);
	}
	Body.EmptyOverrideMaterials();
	if (UMaterialInterface* Skin = Pending.SkinMaterial.Get())
	{
		for (int32 Index = 0; Index < Body.GetNumMaterials(); ++Index)
		{
			Body.SetMaterial(Index, Skin);
		}
	}
	ApplyLookScale(Pending.HeightScale); // the first body slider (the capsule is never scaled)

	// Hide the body sections the worn outfits cover (by material slot name), on every LOD.
	const UPTAppearanceSettings* Settings = GetDefault<UPTAppearanceSettings>();
	const int32 NumLODs = Body.GetNumLODs();
	for (int32 LOD = 0; LOD < NumLODs; ++LOD)
	{
		Body.ShowAllMaterialSections(LOD);
	}
	int32 RegionMaterials[FPTAppearance::NumRegions];
	bool bSplitBody = false;
	for (int32 Region = 0; Region < FPTAppearance::NumRegions; ++Region)
	{
		RegionMaterials[Region] = Body.GetMaterialIndex(Settings->GetRegionMaterialSlot(static_cast<EPTAppearanceRegion>(Region)));
		bSplitBody |= RegionMaterials[Region] != INDEX_NONE;
	}
	if (Pending.bLocalBody)
	{
		bSplitBody = false; // its sections are not the catalog's regions: nothing of it is hidden
	}
	constexpr int32 AllRegions = (1 << FPTAppearance::NumRegions) - 1;
	auto HideMaterial = [&Body, NumLODs](int32 MaterialIndex)
	{
		for (int32 LOD = 0; LOD < NumLODs; ++LOD)
		{
			Body.ShowMaterialSection(MaterialIndex, INDEX_NONE, false, LOD);
		}
	};
	for (const FName Slot : Pending.HiddenSlots)
	{
		const int32 Index = Body.GetMaterialIndex(Slot);
		if (Index != INDEX_NONE) HideMaterial(Index);
	}
	if (bSplitBody)
	{
		for (int32 Region = 0; Region < FPTAppearance::NumRegions; ++Region)
		{
			if ((Pending.HiddenRegions & (1 << Region)) != 0 && RegionMaterials[Region] != INDEX_NONE)
			{
				HideMaterial(RegionMaterials[Region]);
			}
		}
	}
	else if (!Pending.bLocalBody && (Pending.HiddenRegions & AllRegions) == AllRegions)
	{
		// (Never a local body: its sections are hidden by name above, and hiding all of it took the followers' bounds
		// with it: a hat and glasses with full clothes made the whole character vanish, 2026-10-14.)
		// An unsplit body (no region slots, the whole-body graybox) can only be hidden whole: when the outfits cover
		// everything. Sections are hidden, not the component, so the body keeps animating as the leader pose.
		for (int32 MaterialIndex = 0; MaterialIndex < Body.GetNumMaterials(); ++MaterialIndex)
		{
			HideMaterial(MaterialIndex);
		}
	}

	// One leader-pose follower per worn outfit; unused followers are hidden, not destroyed.
	for (int32 Index = 0; Index < Pending.Parts.Num(); ++Index)
	{
		USkeletalMesh* Mesh = Pending.Parts[Index].Key.Get();
		USkeletalMeshComponent* Part = Mesh ? GetOrCreatePart(Body, Index) : nullptr;
		if (!Part)
		{
			// A reused follower must not keep drawing its old mesh when the new one did not load.
			if (Parts.IsValidIndex(Index) && Parts[Index])
			{
				Parts[Index]->SetVisibility(false);
			}
			continue;
		}
		if (Part->GetSkeletalMeshAsset() != Mesh)
		{
			Part->SetSkeletalMeshAsset(Mesh);
		}
		Part->EmptyOverrideMaterials();
		if (UMaterialInterface* Material = Pending.Parts[Index].Value.Get())
		{
			for (int32 Slot = 0; Slot < Part->GetNumMaterials(); ++Slot)
			{
				Part->SetMaterial(Slot, Material);
			}
		}
		// A part with a skeleton of its own (the hair of the local character pack) cannot follow the pose bone by bone: it
		// rides the body's bone it was made for (one of its own bones by name, else the body's head).
		if (Pending.bLocalBody && Body.GetSkeletalMeshAsset() && Mesh->GetSkeleton() != Body.GetSkeletalMeshAsset()->GetSkeleton())
		{
			FName Bone = NAME_None;
			const FReferenceSkeleton& Own = Mesh->GetRefSkeleton();
			for (int32 BoneIndex = Own.GetNum() - 1; BoneIndex >= 0 && Bone.IsNone(); --BoneIndex)
			{
				if (Body.GetBoneIndex(Own.GetBoneName(BoneIndex)) != INDEX_NONE)
				{
					Bone = Own.GetBoneName(BoneIndex);
				}
			}
			for (int32 BoneIndex = 0; BoneIndex < Body.GetNumBones() && Bone.IsNone(); ++BoneIndex)
			{
				if (Body.GetBoneName(BoneIndex).ToString().Equals(TEXT("head"), ESearchCase::IgnoreCase))
				{
					Bone = Body.GetBoneName(BoneIndex);
				}
			}
			Part->SetLeaderPoseComponent(nullptr);
			Part->AttachToComponent(&Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Bone);
			UE_LOG(LogPTGameplay, Log, TEXT("%s: %s rides the bone %s of %s"), *GetNameSafe(GetOwner()), *Mesh->GetName(), *Bone.ToString(), *GetNameSafe(Body.GetSkeletalMeshAsset()));
		}
		else
		{
			if (!Part->GetAttachSocketName().IsNone())
			{
				Part->AttachToComponent(&Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
			}
			Part->SetLeaderPoseComponent(&Body, /*bForceUpdate*/ true);
		}
		Part->SetVisibility(true);
	}
	for (int32 Index = Pending.Parts.Num(); Index < Parts.Num(); ++Index)
	{
		if (Parts[Index])
		{
			Parts[Index]->SetVisibility(false);
		}
	}
}

void UPTAppearanceComponent::ApplyLook(USkeletalMeshComponent& Body, const FPendingVisuals& Pending)
{
	// A full look: its own mesh (or the body's), its own material and animation if set; the worn outfits are hidden.
	USkeletalMesh* Mesh = Pending.LookMesh.Get();
	if (!Mesh)
	{
		Mesh = Pending.BodyMesh.Get();
	}
	if (Mesh && Body.GetSkeletalMeshAsset() != Mesh)
	{
		Body.SetSkeletalMeshAsset(Mesh);
	}
	UClass* LookAnim = Pending.LookAnimClass.Get();
	TSubclassOf<UAnimInstance> WantedAnim = LookAnim ? TSubclassOf<UAnimInstance>(LookAnim) : BaseAnimClass;
	if (WantedAnim && Body.GetAnimClass() != WantedAnim)
	{
		Body.SetAnimInstanceClass(WantedAnim);
	}
	Body.EmptyOverrideMaterials();
	UMaterialInterface* Material = Pending.LookMaterial.Get();
	if (!Material && !Pending.LookMesh.Get())
	{
		Material = Pending.SkinMaterial.Get(); // the body mesh keeps its skin
	}
	if (Material)
	{
		for (int32 Index = 0; Index < Body.GetNumMaterials(); ++Index)
		{
			Body.SetMaterial(Index, Material);
		}
	}
	for (int32 LOD = 0; LOD < Body.GetNumLODs(); ++LOD)
	{
		Body.ShowAllMaterialSections(LOD);
	}
	for (USkeletalMeshComponent* Part : Parts)
	{
		if (Part)
		{
			Part->SetVisibility(false);
		}
	}
	ApplyLookScale(Pending.LookScale);
}

void UPTAppearanceComponent::ApplyLookScale(float Scale)
{
	if (USkeletalMeshComponent* Body = GetBodyMesh())
	{
		// The mesh origin is at the feet, so they stay on the ground. The capsule is the root and is never scaled.
		Body->SetRelativeScale3D(BaseMeshScale * FMath::Max(Scale, UE_KINDA_SMALL_NUMBER));
	}
}

USkeletalMeshComponent* UPTAppearanceComponent::GetOrCreatePart(USkeletalMeshComponent& Body, int32 Index)
{
	if (Parts.IsValidIndex(Index) && Parts[Index])
	{
		return Parts[Index];
	}
	AActor* Owner = GetOwner();
	USkeletalMeshComponent* Part = NewObject<USkeletalMeshComponent>(Owner, *FString::Printf(TEXT("OutfitPart%d"), Index), RF_Transient);
	Part->SetupAttachment(&Body);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCanEverAffectNavigation(false);
	Part->bUseBoundsFromLeaderPoseComponent = true;
	Part->RegisterComponent();
	Part->SetLeaderPoseComponent(&Body);
	if (Parts.Num() <= Index)
	{
		Parts.SetNum(Index + 1);
	}
	Parts[Index] = Part;
	return Part;
}
