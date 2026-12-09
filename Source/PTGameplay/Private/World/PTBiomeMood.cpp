// Copyright TamerOnline. All Rights Reserved.

#include "World/PTBiomeMood.h"
#include "PTGameplay.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/GameInstance.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

namespace PTMoodPrivate
{
	constexpr float RegionInterval = 0.25f;
	constexpr float BlendInterval = 1.f / 30.f;
}

// --- Pure -----------------------------------------------------------------------------------------------------------

FPTMoodValues PTMood::Lerp(const FPTMoodValues& A, const FPTMoodValues& B, float Alpha)
{
	const float T = FMath::Clamp(Alpha, 0.f, 1.f);
	FPTMoodValues Out;
	Out.SunColor = FMath::Lerp(A.SunColor, B.SunColor, T);
	Out.SunIntensity = FMath::Lerp(A.SunIntensity, B.SunIntensity, T);
	Out.SunPitch = FMath::Lerp(A.SunPitch, B.SunPitch, T);
	Out.SunYaw = A.SunYaw + FMath::FindDeltaAngleDegrees(A.SunYaw, B.SunYaw) * T; // the short way round
	Out.SkyColor = FMath::Lerp(A.SkyColor, B.SkyColor, T);
	Out.SkyIntensity = FMath::Lerp(A.SkyIntensity, B.SkyIntensity, T);
	Out.FogColor = FMath::Lerp(A.FogColor, B.FogColor, T);
	Out.FogDensity = FMath::Lerp(A.FogDensity, B.FogDensity, T);
	Out.ExposureCompensation = FMath::Lerp(A.ExposureCompensation, B.ExposureCompensation, T);
	Out.Saturation = FMath::Lerp(A.Saturation, B.Saturation, T);
	Out.Contrast = FMath::Lerp(A.Contrast, B.Contrast, T);
	Out.Tint = FMath::Lerp(A.Tint, B.Tint, T);
	return Out;
}

int32 PTMood::Pick(TConstArrayView<FRegion> Regions)
{
	int32 Best = INDEX_NONE;
	for (int32 Index = 0; Index < Regions.Num(); ++Index)
	{
		if (Regions[Index].bInside && (Best == INDEX_NONE || Regions[Index].Priority > Regions[Best].Priority))
		{
			Best = Index;
		}
	}
	return Best;
}

// --- The volume -----------------------------------------------------------------------------------------------------

APTMoodVolume::APTMoodVolume()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	SetCanBeDamaged(false);
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetGenerateOverlapEvents(false);
	Box->SetCanEverAffectNavigation(false);
	Box->SetBoxExtent(FVector(500.f));
	RootComponent = Box;
}

bool APTMoodVolume::Contains(const FVector& Point) const
{
	if (bWholeMap)
	{
		return true;
	}
	const FVector Local = Box->GetComponentTransform().InverseTransformPosition(Point);
	const FVector Extent = Box->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z;
}

// --- The subsystem --------------------------------------------------------------------------------------------------

bool UPTMoodSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer);
}

bool UPTMoodSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPTMoodSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	FindSceneActors();
	MapDefault = ReadScene();
	Current = MapDefault;
	if (Volumes.Num() > 0)
	{
		InWorld.GetTimerManager().SetTimer(RegionTimer, this, &ThisClass::CheckRegion, PTMoodPrivate::RegionInterval, true, 0.f);
	}
	UE_LOG(LogPTGameplay, Log, TEXT("Mood: %d volumes; sun %s, sky %s, fog %s, grade %s"), Volumes.Num(), *GetNameSafe(Sun.Get()),
		*GetNameSafe(Sky.Get()), *GetNameSafe(Fog.Get()), *GetNameSafe(Grade.Get()));
}

void UPTMoodSubsystem::Deinitialize()
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RegionTimer);
		World->GetTimerManager().ClearTimer(BlendTimer);
	}
	MoodHandle.Reset();
	Super::Deinitialize();
}

void UPTMoodSubsystem::FindSceneActors()
{
	UWorld* World = GetWorld();
	for (TActorIterator<ADirectionalLight> It(World); It && !Sun.IsValid(); ++It)
	{
		Sun = *It;
	}
	for (TActorIterator<ASkyLight> It(World); It && !Sky.IsValid(); ++It)
	{
		Sky = *It;
	}
	for (TActorIterator<AExponentialHeightFog> It(World); It && !Fog.IsValid(); ++It)
	{
		Fog = *It;
	}
	// The grade that wins on screen: the unbound volume of the highest priority (a streamed pack map brings its own).
	for (TActorIterator<APostProcessVolume> It(World); It; ++It)
	{
		if (It->bUnbound && (!Grade.IsValid() || It->Priority > Grade->Priority))
		{
			Grade = *It;
		}
	}
	for (TActorIterator<APTMoodVolume> It(World); It; ++It)
	{
		Volumes.Add(*It);
	}
}

FPTMoodValues UPTMoodSubsystem::ReadScene() const
{
	FPTMoodValues Values;
	if (const ADirectionalLight* Light = Sun.Get())
	{
		if (const ULightComponent* Component = Light->GetLightComponent())
		{
			Values.SunColor = Component->GetLightColor();
			Values.SunIntensity = Component->Intensity;
		}
		Values.SunPitch = Light->GetActorRotation().Pitch;
		Values.SunYaw = Light->GetActorRotation().Yaw;
	}
	if (const ASkyLight* Light = Sky.Get())
	{
		if (const USkyLightComponent* Component = Light->GetLightComponent())
		{
			Values.SkyColor = Component->GetLightColor();
			Values.SkyIntensity = Component->Intensity;
		}
	}
	if (const AExponentialHeightFog* Actor = Fog.Get())
	{
		if (const UExponentialHeightFogComponent* Component = Actor->GetComponent())
		{
			Values.FogColor = Component->FogInscatteringLuminance;
			Values.FogDensity = Component->FogDensity;
		}
	}
	else
	{
		Values.FogDensity = 0.f;
	}
	if (const APostProcessVolume* Volume = Grade.Get())
	{
		const FPostProcessSettings& Settings = Volume->Settings;
		Values.ExposureCompensation = Settings.bOverride_AutoExposureBias ? Settings.AutoExposureBias : 0.f;
		Values.Saturation = Settings.bOverride_ColorSaturation ? Settings.ColorSaturation.W : 1.f;
		Values.Contrast = Settings.bOverride_ColorContrast ? Settings.ColorContrast.W : 1.f;
		Values.Tint = Settings.bOverride_ColorGain ? FLinearColor(Settings.ColorGain.X, Settings.ColorGain.Y, Settings.ColorGain.Z) : FLinearColor::White;
	}
	return Values;
}

void UPTMoodSubsystem::CheckRegion()
{
	const UWorld* World = GetWorld();
	const APlayerController* Local = World && World->GetGameInstance() ? World->GetGameInstance()->GetFirstLocalPlayerController(World) : nullptr;
	const APawn* Body = Local ? Local->GetPawn() : nullptr;
	if (!Body)
	{
		return; // no body yet (the pick screen): the map stays as it is
	}
	// From the body, not the camera, like everything that asks "where is the player" (ADR-010).
	TArray<PTMood::FRegion> Regions;
	for (const TWeakObjectPtr<APTMoodVolume>& Volume : Volumes)
	{
		PTMood::FRegion& Region = Regions.AddDefaulted_GetRef();
		Region.bInside = Volume.IsValid() && Volume->Contains(Body->GetActorLocation());
		Region.Priority = Volume.IsValid() ? Volume->Priority : 0;
	}
	const int32 Picked = PTMood::Pick(Regions);
	const APTMoodVolume* Wanted = Picked != INDEX_NONE ? Volumes[Picked].Get() : nullptr;
	if (bHasTarget && Wanted == TargetVolume.Get())
	{
		return;
	}
	bHasTarget = true;
	TargetVolume = Wanted;
	if (!Wanted || Wanted->Mood.IsNull())
	{
		// Outside every volume: back to how the map itself is lit.
		TargetMood.Reset();
		BlendFrom = Current;
		BlendTo = MapDefault;
		BlendSeconds = 2.f;
		BlendStart = World->GetTimeSeconds();
		GetWorld()->GetTimerManager().SetTimer(BlendTimer, this, &ThisClass::StepBlend, PTMoodPrivate::BlendInterval, true);
		return;
	}
	// Soft reference, loaded on demand (rule 6); the blend starts when it is here.
	const TSoftObjectPtr<UPTBiomeMood> Asset = Wanted->Mood;
	MoodHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Asset.ToSoftObjectPath(),
		FStreamableDelegate::CreateWeakLambda(this, [this, Asset, WeakWanted = TWeakObjectPtr<const APTMoodVolume>(Wanted)]()
		{
			const UPTBiomeMood* Loaded = Asset.Get();
			UWorld* MyWorld = GetWorld();
			if (!Loaded || !MyWorld || TargetVolume != WeakWanted)
			{
				return; // the player walked on meanwhile
			}
			TargetMood = Loaded;
			BlendFrom = Current;
			BlendTo = Loaded->Values;
			BlendSeconds = Loaded->BlendSeconds;
			BlendStart = MyWorld->GetTimeSeconds();
			MyWorld->GetTimerManager().SetTimer(BlendTimer, this, &ThisClass::StepBlend, PTMoodPrivate::BlendInterval, true);
			UE_LOG(LogPTGameplay, Log, TEXT("Mood: turning into %s over %.1f s"), *Loaded->GetName(), BlendSeconds);
		}));
}

void UPTMoodSubsystem::StepBlend()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const float Alpha = BlendSeconds <= 0.f ? 1.f : static_cast<float>((World->GetTimeSeconds() - BlendStart) / BlendSeconds);
	Current = PTMood::Lerp(BlendFrom, BlendTo, Alpha);
	Apply(Current);
	if (Alpha >= 1.f)
	{
		World->GetTimerManager().ClearTimer(BlendTimer);
	}
}

void UPTMoodSubsystem::Apply(const FPTMoodValues& Values)
{
	if (ADirectionalLight* Light = Sun.Get())
	{
		if (ULightComponent* Component = Light->GetLightComponent())
		{
			Component->SetLightColor(Values.SunColor);
			Component->SetIntensity(Values.SunIntensity);
		}
		// A light, not a body: turning it is not movement (rule 2 is about characters).
		Light->SetActorRotation(FRotator(Values.SunPitch, Values.SunYaw, 0.f));
	}
	if (ASkyLight* Light = Sky.Get())
	{
		if (USkyLightComponent* Component = Light->GetLightComponent())
		{
			Component->SetLightColor(Values.SkyColor);
			Component->SetIntensity(Values.SkyIntensity);
		}
	}
	if (AExponentialHeightFog* Actor = Fog.Get())
	{
		if (UExponentialHeightFogComponent* Component = Actor->GetComponent())
		{
			Component->SetFogInscatteringColor(Values.FogColor);
			Component->SetFogDensity(Values.FogDensity);
		}
	}
	if (APostProcessVolume* Volume = Grade.Get())
	{
		FPostProcessSettings& Settings = Volume->Settings;
		Settings.bOverride_AutoExposureBias = true;
		Settings.AutoExposureBias = Values.ExposureCompensation;
		Settings.bOverride_ColorSaturation = true;
		Settings.ColorSaturation = FVector4(1.f, 1.f, 1.f, Values.Saturation);
		Settings.bOverride_ColorContrast = true;
		Settings.ColorContrast = FVector4(1.f, 1.f, 1.f, Values.Contrast);
		Settings.bOverride_ColorGain = true;
		Settings.ColorGain = FVector4(Values.Tint.R, Values.Tint.G, Values.Tint.B, 1.f);
	}
}
