// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTMoveVfxActor.h"
#include "Combat/PTCombatSettings.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Creatures/PTMoveData.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"

namespace
{
	constexpr int32 VfxColorRedCpdIndex = 0;
	constexpr int32 VfxColorGreenCpdIndex = 1;
	constexpr int32 VfxColorBlueCpdIndex = 2;
	constexpr int32 VfxOpacityCpdIndex = 3;
	constexpr int32 VfxProgressCpdIndex = 4;
	constexpr int32 VfxPartCount = 6;
	/** How long a Niagara effect's last particles may fade after the effect ends. */
	constexpr float NiagaraTailSeconds = 0.6f;
	const FName UserColor(TEXT("User.Color"));
	const FName UserSize(TEXT("User.Size"));
	const FSoftObjectPath SpherePath(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	const FSoftObjectPath ConePath(TEXT("/Engine/BasicShapes/Cone.Cone"));
	const FSoftObjectPath CylinderPath(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	const FSoftObjectPath PlanePath(TEXT("/Engine/BasicShapes/Plane.Plane"));
}

int32 APTMoveVfxActor::AliveCount = 0;

FVector PTMoveVfx::ProjectilePosition(const FVector& From, const FVector& To, float Progress)
{
	return FMath::Lerp(From, To, FMath::Clamp(Progress, 0.f, 1.f));
}

float PTMoveVfx::SlashAngle(float Progress, int32 Stroke)
{
	const float P = FMath::Clamp(Progress, 0.f, 1.f);
	return Stroke % 2 == 0 ? FMath::Lerp(-65.f, 65.f, P) : FMath::Lerp(65.f, -65.f, P);
}

float PTMoveVfx::ExpandScale(float Progress)
{
	const float P = FMath::Clamp(Progress, 0.f, 1.f);
	return FMath::InterpEaseOut(0.15f, 1.f, P, 2.f);
}

float PTMoveVfx::FadeOpacity(float Progress)
{
	const float P = FMath::Clamp(Progress, 0.f, 1.f);
	return P < 0.7f ? 1.f : 1.f - (P - 0.7f) / 0.3f;
}

bool PTMoveVfx::CanSpawn(int32 Alive, int32 Maximum)
{
	return Maximum > 0 && Alive >= 0 && Alive < Maximum;
}

FVector PTMoveVfx::NiagaraScale(EPTMoveVfxKind Kind, float Size, float ReferenceSize)
{
	const float Unit = FMath::Max(Size, 1.f) / FMath::Max(ReferenceSize, 1.f);
	switch (Kind)
	{
	case EPTMoveVfxKind::Stream:
		return FVector(1.f, Unit, Unit);
	case EPTMoveVfxKind::Ring:
		return FVector(Unit, Unit, 0.05f);
	case EPTMoveVfxKind::Projectile:
	case EPTMoveVfxKind::Slash:
		return FVector::OneVector;
	default:
		return FVector(Unit);
	}
}

APTMoveVfxActor::APTMoveVfxActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	SetCanBeDamaged(false);
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	for (int32 Index = 0; Index < VfxPartCount; ++Index)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Part%d"), Index));
		Part->SetupAttachment(Root);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		Part->SetCastShadow(false);
		Part->SetCanEverAffectNavigation(false);
		Part->SetVisibility(false);
		Parts.Add(Part);
	}
}

APTMoveVfxActor* APTMoveVfxActor::SpawnCapped(UWorld& World, const FVector& Location)
{
	if (!PTMoveVfx::CanSpawn(AliveCount, GetDefault<UPTMoveVfxSettings>()->MaxAlive))
	{
		return nullptr;
	}
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	APTMoveVfxActor* Effect = World.SpawnActor<APTMoveVfxActor>(StaticClass(), Location, FRotator::ZeroRotator, SpawnParameters);
	if (Effect)
	{
		++AliveCount;
		Effect->bCounted = true;
	}
	return Effect;
}

APTMoveVfxActor* APTMoveVfxActor::SpawnMove(AActor& Caster, const UPTMoveData& Move, const FVector& TargetPoint)
{
	const UPTMoveVfxSettings* Settings = GetDefault<UPTMoveVfxSettings>();
	const FPTMoveVfxFamily* Row = Settings->ResolveMove(Move.VfxLook, Move.AnimFamily);
	UWorld* World = Caster.GetWorld();
	if (!World || !Row || Row->Kind == EPTMoveVfxKind::None)
	{
		return nullptr;
	}
	// A look's cast part (a glow in the mouth, sparks in the hands) plays where the move starts, beside the move itself.
	if (const FPTMoveVfxFamily* CastLook = Settings->FindLook(Row->Cast))
	{
		const FVector CastAt = ResolveStart(Caster, CastLook->StartSocket);
		if (APTMoveVfxActor* CastEffect = SpawnCapped(*World, CastAt))
		{
			CastEffect->Play(*CastLook, Move.Type, CastAt, CastAt, Caster.GetActorForwardVector());
		}
	}
	const FVector EffectStart = ResolveStart(Caster, Row->StartSocket);
	APTMoveVfxActor* Effect = SpawnCapped(*World, EffectStart);
	if (Effect)
	{
		Effect->Play(*Row, Move.Type, EffectStart, TargetPoint, Caster.GetActorForwardVector());
	}
	return Effect;
}

APTMoveVfxActor* APTMoveVfxActor::SpawnHit(AActor& Victim, const FGameplayTag& Type, const UPTMoveData* Move)
{
	UWorld* World = Victim.GetWorld();
	if (!World)
	{
		return nullptr;
	}
	// The move's own impact (a splash), else the shared burst in the type's colour. A look with no impact part is drawn
	// on the target already (claw marks, fangs): the hit adds nothing over it.
	const UPTMoveVfxSettings* Settings = GetDefault<UPTMoveVfxSettings>();
	const FPTMoveVfxFamily* Own = Move ? Settings->ResolveMove(Move->VfxLook, NAME_None) : nullptr;
	const FPTMoveVfxFamily* ImpactLook = Own ? Settings->FindLook(Own->Impact) : nullptr;
	if (Own && !ImpactLook)
	{
		return nullptr;
	}
	APTMoveVfxActor* Effect = SpawnCapped(*World, Victim.GetActorLocation() + FVector(0.f, 0.f, 55.f));
	if (Effect && ImpactLook)
	{
		Effect->Play(*ImpactLook, Type, Effect->GetActorLocation(), Effect->GetActorLocation(), Victim.GetActorForwardVector());
	}
	else if (Effect)
	{
		FPTMoveVfxFamily Hit;
		Hit.Family = TEXT("Hit");
		Hit.Kind = EPTMoveVfxKind::Burst;
		Hit.Duration = 0.28f;
		Hit.Size = 85.f;
		Effect->Play(Hit, Type, Effect->GetActorLocation(), Effect->GetActorLocation(), Victim.GetActorForwardVector());
	}
	return Effect;
}

void APTMoveVfxActor::SpawnGallery(AActor& Viewer, const FGameplayTag& Type, bool bLooks)
{
	UWorld* World = Viewer.GetWorld();
	if (!World)
	{
		return;
	}
	const UPTMoveVfxSettings* Settings = GetDefault<UPTMoveVfxSettings>();
	TArray<const FPTMoveVfxFamily*> OnePerKind;
	for (const FPTMoveVfxFamily& Row : bLooks ? Settings->Looks : Settings->Families)
	{
		if (Row.Kind != EPTMoveVfxKind::None && (bLooks || !OnePerKind.ContainsByPredicate([&Row](const FPTMoveVfxFamily* Seen) { return Seen->Kind == Row.Kind; })))
		{
			OnePerKind.Add(&Row);
		}
	}
	// The camera looks along +X: rows across the screen (Y), each effect aimed up the screen.
	const FVector Origin = Viewer.GetActorLocation();
	const int32 PerRow = bLooks ? 6 : OnePerKind.Num();
	for (int32 Index = 0; Index < OnePerKind.Num(); ++Index)
	{
		const FPTMoveVfxFamily& Row = *OnePerKind[Index];
		const int32 Column = Index % FMath::Max(PerRow, 1);
		const int32 Line = Index / FMath::Max(PerRow, 1);
		const FVector EffectStart = Origin + FVector(-120.f - Line * 520.f, (Column - (FMath::Min(PerRow, OnePerKind.Num()) - 1) * 0.5f) * 230.f, 40.f);
		if (APTMoveVfxActor* Effect = SpawnCapped(*World, EffectStart))
		{
			Effect->Play(Row, Type, EffectStart, EffectStart + FVector(380.f, 0.f, 0.f), FVector::ForwardVector);
		}
	}
}

void APTMoveVfxActor::SpawnEvolution(UWorld& World, const FVector& Location, float HalfHeight, float Seconds)
{
	const FLinearColor White(1.f, 1.f, 1.f);
	const float Size = FMath::Max(HalfHeight, 30.f) * 2.2f;
	for (const EPTMoveVfxKind Kind : { EPTMoveVfxKind::Shield, EPTMoveVfxKind::Aura })
	{
		FPTMoveVfxFamily Look;
		Look.Family = TEXT("Evolve");
		Look.Kind = Kind;
		Look.Duration = Seconds;
		Look.Size = Size;
		if (APTMoveVfxActor* Effect = SpawnCapped(World, Location))
		{
			Effect->PlayColored(Look, White, Location, Location, FVector::ForwardVector);
		}
	}
	// The change itself: a burst of light when the new body appears.
	FTimerHandle BurstTimer;
	World.GetTimerManager().SetTimer(BurstTimer, FTimerDelegate::CreateWeakLambda(&World, [WeakWorld = TWeakObjectPtr<UWorld>(&World), Location, Size, White]()
	{
		UWorld* Now = WeakWorld.Get();
		if (!Now)
		{
			return;
		}
		FPTMoveVfxFamily Burst;
		Burst.Family = TEXT("Hit");
		Burst.Kind = EPTMoveVfxKind::Burst;
		Burst.Duration = 0.5f;
		Burst.Size = Size;
		if (APTMoveVfxActor* Effect = SpawnCapped(*Now, Location))
		{
			Effect->PlayColored(Burst, White, Location, Location, FVector::ForwardVector);
		}
	}), FMath::Max(Seconds, 0.05f), false);
}

void APTMoveVfxActor::SpawnCharge(AActor& Caster, const FGameplayTag& Type, float Seconds)
{
	UWorld* World = Caster.GetWorld();
	if (!World || Seconds <= 0.f)
	{
		return;
	}
	FPTMoveVfxFamily Charge;
	Charge.Family = TEXT("Charge");
	Charge.Kind = EPTMoveVfxKind::Aura;
	Charge.Duration = Seconds;
	Charge.Size = 140.f;
	const FVector Where = ResolveStart(Caster, TEXT("Chest"));
	if (APTMoveVfxActor* Effect = SpawnCapped(*World, Where))
	{
		Effect->Play(Charge, Type, Where, Where, Caster.GetActorForwardVector());
	}
}

void APTMoveVfxActor::Play(const FPTMoveVfxFamily& InFamily, const FGameplayTag& InType, const FVector& InStart,
	const FVector& InTarget, const FVector& InForward)
{
	const bool bOwnColor = InFamily.Color.A > 0.f;
	PlayColored(InFamily, bOwnColor ? InFamily.Color : ResolveColor(InType, InFamily.Family == TEXT("Rest")), InStart, InTarget, InForward);
}

void APTMoveVfxActor::PlayColored(const FPTMoveVfxFamily& InFamily, const FLinearColor& InColor, const FVector& InStart,
	const FVector& InTarget, const FVector& InForward)
{
	Family = InFamily;
	Start = InStart;
	Target = InTarget;
	Forward = InForward.GetSafeNormal2D(UE_KINDA_SMALL_NUMBER, FVector::ForwardVector);
	if (FVector::DistSquared(Start, Target) < 1.f)
	{
		Target = Start + Forward * FMath::Max(Family.Size * 3.f, 100.f);
	}
	Color = InColor;
	StartTime = GetWorld()->GetTimeSeconds();
	SetLifeSpan(FMath::Max(Family.Duration, 0.05f) + 2.f);

	const UPTMoveVfxSettings* Settings = GetDefault<UPTMoveVfxSettings>();
	TArray<FSoftObjectPath> Assets;
	if (!Family.System.IsNull())
	{
		SystemToUse = Family.System;
		ReferenceSize = Family.ReferenceSize;
		Assets.Add(SystemToUse.ToSoftObjectPath());
	}
	else if (const FPTMoveVfxKindSystem* KindSystem = Settings->FindSystem(Family.Kind))
	{
		SystemToUse = KindSystem->System;
		ReferenceSize = KindSystem->ReferenceSize;
		Assets.Add(SystemToUse.ToSoftObjectPath());
	}
	else
	{
		Assets = { SpherePath, ConePath, CylinderPath, PlanePath };
		if (!Settings->Material.IsNull())
		{
			Assets.Add(Settings->Material.ToSoftObjectPath());
		}
	}
	LoadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Assets,
		FStreamableDelegate::CreateWeakLambda(this, [this]() { FinishLoading(); }));
	GetWorldTimerManager().SetTimer(Timer, this, &ThisClass::Step, 1.f / 30.f, true);
}

void APTMoveVfxActor::FinishLoading()
{
	const UWorld* World = GetWorld();
	if (IsActorBeingDestroyed() || !World || World->bIsTearingDown)
	{
		return;
	}
	if (!SystemToUse.IsNull())
	{
		UNiagaraSystem* System = SystemToUse.Get();
		if (System == nullptr)
		{
			return;
		}
		Fx = NewObject<UNiagaraComponent>(this, TEXT("Fx"));
		Fx->SetupAttachment(Root);
		Fx->SetAutoActivate(false);
		Fx->SetAsset(System);
		Fx->SetVariableLinearColor(UserColor, Color);
		Fx->SetVariableFloat(UserSize, Family.Size);
		Fx->RegisterComponent();
		bLoaded = true;
		Step();
		if (Fx)
		{
			Fx->Activate(true);
		}
		return;
	}

	UStaticMesh* Sphere = Cast<UStaticMesh>(SpherePath.ResolveObject());
	UStaticMesh* Cone = Cast<UStaticMesh>(ConePath.ResolveObject());
	UStaticMesh* Cylinder = Cast<UStaticMesh>(CylinderPath.ResolveObject());
	UStaticMesh* Plane = Cast<UStaticMesh>(PlanePath.ResolveObject());
	UMaterialInterface* Material = GetDefault<UPTMoveVfxSettings>()->Material.Get();
	UStaticMesh* PrimaryMesh = Family.Kind == EPTMoveVfxKind::Stream ? Cone
		: Family.Kind == EPTMoveVfxKind::Slash ? Plane
		: (Family.Kind == EPTMoveVfxKind::Ring || Family.Kind == EPTMoveVfxKind::Aura) ? Cylinder : Sphere;
	for (int32 Index = 0; Index < Parts.Num(); ++Index)
	{
		UStaticMeshComponent* Part = Parts[Index];
		Part->SetStaticMesh(Index == 0 ? PrimaryMesh : Sphere);
		for (int32 MaterialIndex = 0; Material && MaterialIndex < Part->GetNumMaterials(); ++MaterialIndex)
		{
			Part->SetMaterial(MaterialIndex, Material);
		}
		Part->SetVisibility(Index == 0 || Family.Kind == EPTMoveVfxKind::Motes);
		Part->SetCustomPrimitiveDataFloat(VfxColorRedCpdIndex, Color.R);
		Part->SetCustomPrimitiveDataFloat(VfxColorGreenCpdIndex, Color.G);
		Part->SetCustomPrimitiveDataFloat(VfxColorBlueCpdIndex, Color.B);
	}
	bLoaded = PrimaryMesh != nullptr;
	Step();
}

void APTMoveVfxActor::ApplyPart(UStaticMeshComponent& Part, const FTransform& Transform, float Opacity, float Progress)
{
	Part.SetWorldTransform(Transform);
	Part.SetCustomPrimitiveDataFloat(VfxOpacityCpdIndex, FMath::Clamp(Opacity, 0.f, 1.f));
	Part.SetCustomPrimitiveDataFloat(VfxProgressCpdIndex, FMath::Clamp(Progress, 0.f, 1.f));
}

void APTMoveVfxActor::Step()
{
	const float Duration = FMath::Max(Family.Duration, 0.05f);
	const float Progress = FMath::Clamp(static_cast<float>((GetWorld()->GetTimeSeconds() - StartTime) / Duration), 0.f, 1.f);
	if (!bLoaded)
	{
		if (Progress >= 1.f)
		{
			Destroy();
		}
		return;
	}
	if (Fx)
	{
		StepNiagara(Progress);
		if (Progress >= 1.f)
		{
			Finish();
		}
		return;
	}
	const float Opacity = PTMoveVfx::FadeOpacity(Progress);
	const float Unit = Family.Size / 100.f;
	UStaticMeshComponent& Primary = *Parts[0];
	switch (Family.Kind)
	{
	case EPTMoveVfxKind::Projectile:
	{
		const FVector Position = PTMoveVfx::ProjectilePosition(Start, Target, Progress);
		ApplyPart(Primary, FTransform(FRotator::ZeroRotator, Position, FVector(Unit)), Opacity, Progress);
		if (Progress > 0.78f)
		{
			const float BurstProgress = (Progress - 0.78f) / 0.22f;
			for (int32 Index = 1; Index < 4; ++Index)
			{
				Parts[Index]->SetVisibility(true);
				const FVector Offset = FVector(FMath::Cos(Index * 2.094f), FMath::Sin(Index * 2.094f), 0.4f) * Family.Size * BurstProgress;
				ApplyPart(*Parts[Index], FTransform(FRotator::ZeroRotator, Target + Offset, FVector(Unit * 0.35f)), 1.f - BurstProgress, Progress);
			}
		}
		break;
	}
	case EPTMoveVfxKind::Stream:
	{
		const FVector Direction = (Target - Start).GetSafeNormal(UE_KINDA_SMALL_NUMBER, Forward);
		const float Length = FMath::Max(FVector::Distance(Start, Target), Family.Size * 2.f) * FMath::Min(Progress * 3.f, 1.f);
		const FVector Across = FVector::CrossProduct(FVector::UpVector, Direction).GetSafeNormal(UE_KINDA_SMALL_NUMBER, FVector::RightVector);
		const FRotator Rotation = FRotationMatrix::MakeFromZX(-Direction, Across).Rotator();
		ApplyPart(Primary, FTransform(Rotation, Start + Direction * Length * 0.5f, FVector(Unit, Unit, Length / 100.f)), Opacity, Progress);
		break;
	}
	case EPTMoveVfxKind::Slash:
	{
		const bool bSecondStroke = Family.Family == TEXT("DualJab") && Progress >= 0.5f;
		const float StrokeProgress = Family.Family == TEXT("DualJab") ? FMath::Fmod(Progress * 2.f, 1.f) : Progress;
		const float Angle = PTMoveVfx::SlashAngle(StrokeProgress, bSecondStroke ? 1 : 0);
		const FVector Direction = Forward.RotateAngleAxis(Angle, FVector::UpVector);
		const FVector Position = Start + Direction * Family.Size * 0.7f;
		ApplyPart(Primary, FTransform(Direction.Rotation(), Position, FVector(Unit * 1.3f, Unit * 0.12f, Unit * 0.12f)), Opacity, StrokeProgress);
		break;
	}
	case EPTMoveVfxKind::Burst:
	{
		const float Scale = Unit * PTMoveVfx::ExpandScale(Progress);
		const FVector BurstLocation = Family.Family == TEXT("Hit") ? Start : Target;
		ApplyPart(Primary, FTransform(FRotator::ZeroRotator, BurstLocation, FVector(Scale)), Opacity, Progress);
		break;
	}
	case EPTMoveVfxKind::Ring:
	{
		const float Scale = Unit * 2.f * PTMoveVfx::ExpandScale(Progress);
		ApplyPart(Primary, FTransform(FRotator::ZeroRotator, FVector(Target.X, Target.Y, Start.Z + 3.f), FVector(Scale, Scale, 0.025f)), Opacity * 0.75f, Progress);
		break;
	}
	case EPTMoveVfxKind::Aura:
	{
		const float Rise = Family.Size * 0.35f * Progress;
		ApplyPart(Primary, FTransform(FRotator::ZeroRotator, Start + FVector(0.f, 0.f, Rise), FVector(Unit * 1.6f, Unit * 1.6f, Unit * 1.8f)), Opacity * 0.55f, Progress);
		break;
	}
	case EPTMoveVfxKind::Shield:
		ApplyPart(Primary, FTransform(FRotator::ZeroRotator, Start, FVector(Unit * 2.f)), Opacity * 0.45f, Progress);
		break;
	case EPTMoveVfxKind::Motes:
	{
		for (int32 Index = 0; Index < Parts.Num(); ++Index)
		{
			const float Phase = FMath::Fmod(Progress + Index / static_cast<float>(Parts.Num()), 1.f);
			const float Angle = Index * 2.39996f;
			const bool bSideways = Family.Family == TEXT("WindCast");
			const FVector Spread(FMath::Cos(Angle) * Family.Size * 0.55f, FMath::Sin(Angle) * Family.Size * 0.55f, Family.Size * (0.8f - Phase));
			const FVector Drift = bSideways ? Forward * Family.Size * Phase : FVector::ZeroVector;
			ApplyPart(*Parts[Index], FTransform(FRotator::ZeroRotator, Target + Spread + Drift, FVector(Unit * 0.16f)), FMath::Sin(Phase * PI), Phase);
		}
		break;
	}
	default:
		break;
	}
	if (Progress >= 1.f)
	{
		Destroy();
	}
}

void APTMoveVfxActor::StepNiagara(float Progress)
{
	FVector Location = Start;
	FRotator Rotation = Forward.Rotation();
	switch (Family.Kind)
	{
	case EPTMoveVfxKind::Projectile:
		Location = PTMoveVfx::ProjectilePosition(Start, Target, Progress);
		break;
	case EPTMoveVfxKind::Stream:
		Rotation = (Target - Start).GetSafeNormal(UE_KINDA_SMALL_NUMBER, Forward).Rotation();
		break;
	case EPTMoveVfxKind::Slash:
	{
		const bool bTwoStrokes = Family.Family == TEXT("DualJab");
		const float StrokeProgress = bTwoStrokes ? FMath::Fmod(Progress * 2.f, 1.f) : Progress;
		const float Angle = PTMoveVfx::SlashAngle(StrokeProgress, bTwoStrokes && Progress >= 0.5f ? 1 : 0);
		Location = Start + Forward.RotateAngleAxis(Angle, FVector::UpVector) * Family.Size * 0.7f;
		break;
	}
	case EPTMoveVfxKind::Burst:
		Location = Family.Family == TEXT("Hit") ? Start : Target;
		break;
	case EPTMoveVfxKind::Ring:
		Location = FVector(Target.X, Target.Y, Start.Z + 3.f);
		break;
	case EPTMoveVfxKind::Motes:
		Location = Target + FVector(0.f, 0.f, Family.Size * 0.4f)
			+ (Family.Family == TEXT("WindCast") ? Forward * Family.Size * Progress : FVector::ZeroVector);
		break;
	default:
		break;
	}
	Fx->SetWorldTransform(FTransform(Rotation, Location, PTMoveVfx::NiagaraScale(Family.Kind, Family.Size, ReferenceSize)));
}

void APTMoveVfxActor::Finish()
{
	GetWorldTimerManager().ClearTimer(Timer);
	if (Fx)
	{
		Fx->Deactivate();
	}
	SetLifeSpan(NiagaraTailSeconds);
}

FVector APTMoveVfxActor::ResolveStart(const AActor& Caster, FName Socket)
{
	const ACharacter* Character = Cast<ACharacter>(&Caster);
	const UCapsuleComponent* Capsule = Character ? Character->GetCapsuleComponent() : nullptr;
	if (Socket == TEXT("Ground"))
	{
		return Caster.GetActorLocation() - FVector(0.f, 0.f, Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 0.f);
	}
	const USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : Caster.FindComponentByClass<USkeletalMeshComponent>();
	if (Mesh && Mesh->DoesSocketExist(Socket))
	{
		return Mesh->GetSocketLocation(Socket);
	}
	return Caster.GetActorLocation() + FVector(0.f, 0.f, Capsule ? Capsule->GetScaledCapsuleHalfHeight() * 0.55f : 50.f);
}

FLinearColor APTMoveVfxActor::ResolveColor(const FGameplayTag& Type, bool bCool)
{
	const FColor* Found = GetDefault<UPTCombatSettings>()->TypeColors.Find(Type);
	FLinearColor Result = Found ? FLinearColor(*Found) : FLinearColor::White;
	return bCool ? FMath::Lerp(Result, FLinearColor(0.35f, 0.65f, 1.f), 0.45f) : Result;
}

void APTMoveVfxActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(Timer);
	if (LoadHandle.IsValid())
	{
		LoadHandle->CancelHandle();
		LoadHandle.Reset();
	}
	if (bCounted)
	{
		AliveCount = FMath::Max(AliveCount - 1, 0);
		bCounted = false;
	}
	Super::EndPlay(EndPlayReason);
}
