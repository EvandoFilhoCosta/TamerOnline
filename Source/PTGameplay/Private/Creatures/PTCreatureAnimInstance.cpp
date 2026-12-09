// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureAnimInstance.h"
#include "Creatures/PTCreatureSettings.h"
#include "Combat/PTCombatLibrary.h"
#include "Animation/AnimSequenceBase.h"
#include "AnimationRuntime.h"
#include "Animation/AnimationPoseData.h"
#include "GameFramework/Pawn.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

// --- Pure rules ----------------------------------------------------------------------------------------------------

EPTCreatureAnimSlot PTCreatureAnim::PickSlot(const FPTCreatureAnimInput& Input, float WalkMinSpeed, float RunMinSpeed)
{
	if (Input.bDead)
	{
		return Input.bFaintDone ? EPTCreatureAnimSlot::FaintLoop : EPTCreatureAnimSlot::Faint;
	}
	if (Input.bHitActive)
	{
		return EPTCreatureAnimSlot::Hit;
	}
	if (Input.bMoveActive)
	{
		return Input.MoveSlot;
	}
	if (Input.Speed >= RunMinSpeed)
	{
		return EPTCreatureAnimSlot::Run;
	}
	if (Input.Speed >= WalkMinSpeed)
	{
		return EPTCreatureAnimSlot::Walk;
	}
	return Input.bInCombat ? EPTCreatureAnimSlot::BattleIdle : EPTCreatureAnimSlot::Idle;
}

bool PTCreatureAnim::IsLooping(EPTCreatureAnimSlot Slot)
{
	switch (Slot)
	{
	case EPTCreatureAnimSlot::Idle:
	case EPTCreatureAnimSlot::BattleIdle:
	case EPTCreatureAnimSlot::Walk:
	case EPTCreatureAnimSlot::Run:
	case EPTCreatureAnimSlot::FaintLoop:
		return true;
	default:
		return false;
	}
}

TArray<uint8> PTCreatureAnim::MakeLegsMask(const TArray<FName>& BoneNames, const TArray<int32>& Parents)
{
	TArray<uint8> Mask;
	const int32 Spine = BoneNames.IndexOfByPredicate([](const FName& Name) { return Name.ToString().Contains(TEXT("spine")); });
	if (Spine == INDEX_NONE || Parents.Num() != BoneNames.Num())
	{
		return Mask;
	}
	static const TCHAR* LegWords[] = { TEXT("leg"), TEXT("thigh"), TEXT("calf"), TEXT("knee"), TEXT("foot"), TEXT("toe") };
	Mask.Init(1, BoneNames.Num());
	for (int32 Bone = 0; Bone < BoneNames.Num(); ++Bone)
	{
		// Parents come before their children, so a bone's branch is known from its parent's.
		const int32 Parent = Parents[Bone];
		const bool bInSpine = Bone == Spine || (Parent >= 0 && Parent < Bone && Mask[Parent] == 0);
		if (!bInSpine)
		{
			continue;
		}
		const FString Name = BoneNames[Bone].ToString();
		bool bLeg = false;
		for (const TCHAR* Word : LegWords)
		{
			bLeg |= Name.Contains(Word);
		}
		Mask[Bone] = bLeg ? 1 : 0;
	}
	return Mask;
}

UAnimSequenceBase* PTCreatureAnim::PickMoveMontage(
	const TMap<FName, TObjectPtr<UAnimSequenceBase>>& FamilyMontages, FName Family,
	UAnimSequenceBase* Physical, UAnimSequenceBase* Special, bool bPhysical)
{
	const TObjectPtr<UAnimSequenceBase>* FamilyMontage = Family.IsNone() ? nullptr : FamilyMontages.Find(Family);
	return FamilyMontage && FamilyMontage->Get() ? FamilyMontage->Get() : bPhysical ? Physical : Special;
}

// --- Proxy (evaluation) --------------------------------------------------------------------------------------------

void FPTCreatureAnimInstanceProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	const UPTCreatureAnimInstance* Instance = CastChecked<UPTCreatureAnimInstance>(InAnimInstance);
	Current = Instance->CurrentClip;
	Previous = Instance->PreviousClip;
	CurrentTime = Instance->CurrentTime;
	PreviousTime = Instance->PreviousTime;
	Blend = Instance->Blend;
	Legs = Instance->LegsWeight > 0.f ? Instance->LegsClip.Get() : nullptr;
	LegsTime = Instance->LegsTime;
	LegsWeight = Instance->LegsWeight;
	if (LegsMask.Num() != Instance->LegsMask.Num())
	{
		LegsMask = Instance->LegsMask;
	}
}

bool FPTCreatureAnimInstanceProxy::Evaluate(FPoseContext& Output)
{
	if (!Current)
	{
		return false; // the reference pose
	}
	FAnimationPoseData CurrentData(Output);
	Current->GetAnimationPose(CurrentData, FAnimExtractContext(CurrentTime, /*bExtractRootMotion*/ false));
	if (Previous && Blend < 1.f)
	{
		FPoseContext PreviousPose(this);
		FAnimationPoseData PreviousData(PreviousPose);
		Previous->GetAnimationPose(PreviousData, FAnimExtractContext(PreviousTime, false));
		FAnimationRuntime::BlendTwoPosesTogetherInPlace(CurrentData, PreviousData, Blend);
	}
	if (Legs && LegsWeight > 0.f && !LegsMask.IsEmpty())
	{
		// The legs (and the hips) take the walk; the upper body keeps the move.
		FPoseContext LegsPose(this);
		FAnimationPoseData LegsData(LegsPose);
		Legs->GetAnimationPose(LegsData, FAnimExtractContext(LegsTime, false));
		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
		{
			const int32 MeshBone = Bones.MakeMeshPoseIndex(Bone).GetInt();
			if (LegsMask.IsValidIndex(MeshBone) && LegsMask[MeshBone] != 0)
			{
				Output.Pose[Bone].BlendWith(LegsPose.Pose[Bone], LegsWeight);
			}
		}
	}
	return true;
}

// --- Instance (game thread) ----------------------------------------------------------------------------------------

FAnimInstanceProxy* UPTCreatureAnimInstance::CreateAnimInstanceProxy()
{
	return new FPTCreatureAnimInstanceProxy(this);
}

void UPTCreatureAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FPTCreatureAnimInstanceProxy*>(InProxy);
}

void UPTCreatureAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	ScheduleIdleBreak();
}

void UPTCreatureAnimInstance::SetClips(const TMap<EPTCreatureAnimSlot, TObjectPtr<UAnimSequenceBase>>& InClips,
	const TMap<FName, TObjectPtr<UAnimSequenceBase>>& InMoveFamilies,
	const TArray<TObjectPtr<UAnimSequenceBase>>& InIdleBreaks)
{
	Clips = InClips;
	MoveFamilies = InMoveFamilies;
	IdleBreaks = InIdleBreaks;
	CurrentClip = nullptr;
	PreviousClip = nullptr;
	bPlayingIdleBreak = false;
	Switch(FindClip(CurrentSlot), CurrentSlot);
}

void UPTCreatureAnimInstance::SetDead(bool bInDead)
{
	if (bDead != bInDead)
	{
		bDead = bInDead;
		bFaintDone = false;
		bHitActive = false;
	}
}

void UPTCreatureAnimInstance::PlayHit()
{
	if (!bDead && FindClip(EPTCreatureAnimSlot::Hit))
	{
		bHitActive = true;
		if (CurrentSlot == EPTCreatureAnimSlot::Hit)
		{
			CurrentTime = 0.0; // hit again: restart
		}
	}
}

void UPTCreatureAnimInstance::PlayEmote(UAnimSequenceBase* Clip)
{
	if (!Clip || bDead)
	{
		return;
	}
	// An emote rides the idle break path: a one-shot over the standing state.
	bEmoteActive = true;
	bPlayingIdleBreak = true;
	Switch(Clip, EPTCreatureAnimSlot::Idle);
	CurrentTime = 0.0;
}

void UPTCreatureAnimInstance::StopEmote()
{
	if (bEmoteActive)
	{
		bEmoteActive = false;
		bPlayingIdleBreak = false;
		ScheduleIdleBreak();
	}
}

UAnimSequenceBase* UPTCreatureAnimInstance::FindClip(EPTCreatureAnimSlot Slot) const
{
	const TObjectPtr<UAnimSequenceBase>* Found = Clips.Find(Slot);
	return Found ? Found->Get() : nullptr;
}

void UPTCreatureAnimInstance::ScheduleIdleBreak()
{
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	IdleBreakIn = FMath::FRandRange(Settings->IdleBreakMinSeconds, FMath::Max(Settings->IdleBreakMinSeconds, Settings->IdleBreakMaxSeconds));
}

void UPTCreatureAnimInstance::Switch(UAnimSequenceBase* Clip, EPTCreatureAnimSlot Slot)
{
	CurrentSlot = Slot;
	if (Clip == CurrentClip)
	{
		return;
	}
	PreviousClip = CurrentClip;
	PreviousTime = CurrentTime;
	CurrentClip = Clip;
	CurrentTime = 0.0;
	Blend = PreviousClip ? 0.f : 1.f;
}

void UPTCreatureAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (Clips.IsEmpty())
	{
		return;
	}
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	const APawn* Pawn = TryGetPawnOwner();

	// One-shot clips end: the hit returns to the state, the faint holds its loop, the idle break returns to idle.
	const bool bClipEnded = CurrentClip && !PTCreatureAnim::IsLooping(CurrentSlot) && CurrentTime >= CurrentClip->GetPlayLength();
	if (bClipEnded && CurrentSlot == EPTCreatureAnimSlot::Hit)
	{
		bHitActive = false;
	}
	if (bClipEnded && bMoveActive && CurrentSlot == MoveSlot)
	{
		bMoveActive = false;
	}
	if (bClipEnded && CurrentSlot == EPTCreatureAnimSlot::Faint)
	{
		bFaintDone = true;
	}
	if (bPlayingIdleBreak && CurrentClip && CurrentTime >= CurrentClip->GetPlayLength())
	{
		bPlayingIdleBreak = false;
		bEmoteActive = false;
		ScheduleIdleBreak();
	}

	FPTCreatureAnimInput Input;
	Input.Speed = Pawn ? Pawn->GetVelocity().Size2D() : 0.f;
	Input.bDead = bDead;
	Input.bFaintDone = bFaintDone;
	Input.bInCombat = UPTCombatLibrary::IsInCombat(Pawn);
	Input.bHitActive = bHitActive;
	Input.bMoveActive = bMoveActive;
	Input.MoveSlot = MoveSlot;
	const EPTCreatureAnimSlot Slot = PTCreatureAnim::PickSlot(Input, Settings->WalkMinSpeed, Settings->RunMinSpeed);

	if (Slot == EPTCreatureAnimSlot::Idle && !bPlayingIdleBreak && !IdleBreaks.IsEmpty())
	{
		IdleBreakIn -= DeltaSeconds;
		if (IdleBreakIn <= 0.f)
		{
			// Cosmetic, picked locally on each client (never replicated).
			bPlayingIdleBreak = true;
			Switch(IdleBreaks[FMath::RandHelper(IdleBreaks.Num())], EPTCreatureAnimSlot::Idle);
		}
	}
	// An idle break needs the idle; a commanded emote also plays over the battle idle.
	if (Slot != EPTCreatureAnimSlot::Idle && !(bEmoteActive && Slot == EPTCreatureAnimSlot::BattleIdle))
	{
		bPlayingIdleBreak = false;
		bEmoteActive = false;
	}
	if (!bPlayingIdleBreak)
	{
		UAnimSequenceBase* Clip = bMoveActive && Slot == MoveSlot ? MoveClip.Get() : FindClip(Slot);
		if (Clip)
		{
			Switch(Clip, Slot);
		}
	}

	// Advance: looping clips wrap, one-shot clips hold their last frame until the state moves on.
	if (CurrentClip)
	{
		const double Length = FMath::Max<double>(CurrentClip->GetPlayLength(), UE_KINDA_SMALL_NUMBER);
		const bool bLoops = PTCreatureAnim::IsLooping(CurrentSlot) && !bPlayingIdleBreak;
		CurrentTime += DeltaSeconds;
		CurrentTime = bLoops ? FMath::Fmod(CurrentTime, Length) : FMath::Min(CurrentTime, Length);
	}
	if (PreviousClip)
	{
		PreviousTime = FMath::Min<double>(PreviousTime + DeltaSeconds, PreviousClip->GetPlayLength());
	}
	Blend = FMath::Min(1.f, Blend + DeltaSeconds / FMath::Max(Settings->AnimCrossfadeSeconds, UE_KINDA_SMALL_NUMBER));
	if (Blend >= 1.f)
	{
		PreviousClip = nullptr;
	}
	UpdateLegs(DeltaSeconds, Input.Speed, bMoveActive && CurrentSlot == MoveSlot);
}

void UPTCreatureAnimInstance::RefreshLegsMask()
{
	const USkeletalMeshComponent* MeshComponent = GetSkelMeshComponent();
	const USkeletalMesh* Mesh = MeshComponent ? MeshComponent->GetSkeletalMeshAsset() : nullptr;
	if (!Mesh || LegsMaskMesh.Get() == Mesh)
	{
		return;
	}
	LegsMaskMesh = Mesh;
	const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
	TArray<FName> Names;
	TArray<int32> Parents;
	for (int32 Bone = 0; Bone < Skeleton.GetNum(); ++Bone)
	{
		Names.Add(Skeleton.GetBoneName(Bone));
		Parents.Add(Skeleton.GetParentIndex(Bone));
	}
	LegsMask = PTCreatureAnim::MakeLegsMask(Names, Parents);
}

void UPTCreatureAnimInstance::UpdateLegs(float DeltaSeconds, float Speed, bool bMovePlaying)
{
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	RefreshLegsMask();
	UAnimSequenceBase* Wanted = !bMovePlaying || LegsMask.IsEmpty() ? nullptr
		: Speed >= Settings->RunMinSpeed ? FindClip(EPTCreatureAnimSlot::Run)
		: Speed >= Settings->WalkMinSpeed ? FindClip(EPTCreatureAnimSlot::Walk) : nullptr;
	if (Wanted && Wanted != LegsClip)
	{
		// Keep the step where the walk left it when the clip is the same; a new clip starts from its beginning.
		LegsClip = Wanted;
		LegsTime = 0.0;
	}
	const float Rate = DeltaSeconds / FMath::Max(Settings->AnimCrossfadeSeconds, UE_KINDA_SMALL_NUMBER);
	LegsWeight = Wanted ? FMath::Min(1.f, LegsWeight + Rate) : FMath::Max(0.f, LegsWeight - Rate);
	if (LegsClip)
	{
		LegsTime = FMath::Fmod(LegsTime + DeltaSeconds, FMath::Max<double>(LegsClip->GetPlayLength(), UE_KINDA_SMALL_NUMBER));
	}
	if (LegsWeight <= 0.f)
	{
		LegsClip = nullptr;
	}
}

void UPTCreatureAnimInstance::PlayMove(FName Family, bool bPhysical)
{
	const EPTCreatureAnimSlot Slot = bPhysical ? EPTCreatureAnimSlot::PhysicalMove : EPTCreatureAnimSlot::SpecialMove;
	UAnimSequenceBase* Clip = PTCreatureAnim::PickMoveMontage(MoveFamilies, Family,
		FindClip(EPTCreatureAnimSlot::PhysicalMove), FindClip(EPTCreatureAnimSlot::SpecialMove), bPhysical);
	if (bDead || !Clip)
	{
		return;
	}
	MoveSlot = Slot;
	MoveClip = Clip;
	bMoveActive = true;
	if (CurrentClip == Clip)
	{
		CurrentTime = 0.0; // the same move again: restart it
	}
}
