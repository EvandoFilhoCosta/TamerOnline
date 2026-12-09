// Copyright TamerOnline. All Rights Reserved.

#include "PTOptionsSubsystem.h"
#include "Localization/PTLocalization.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "GameFramework/GameUserSettings.h"
#include "Scalability.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/UserInterfaceSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PTOptionsSubsystem)

void UPTOptionsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Apply(Load());
}

FPTOptions UPTOptionsSubsystem::Load()
{
	ReloadConfig();
	// Keep the language choice made by the existing login selector when upgrading to this subsystem.
	SavedOptions.Culture = PTLocalization::GetWantedCulture();
	CurrentOptions = ClampOptions(SavedOptions);
	return CurrentOptions;
}

void UPTOptionsSubsystem::Save(const FPTOptions& Options)
{
	SavedOptions = ClampOptions(Options);
	CurrentOptions = SavedOptions;
	SaveConfig();
}

void UPTOptionsSubsystem::Apply(const FPTOptions& Options)
{
	CurrentOptions = ClampOptions(Options);
	if (GEngine)
	{
		if (UGameUserSettings* Settings = GEngine->GetGameUserSettings())
		{
			// This is the project's existing Scalability path; PTCore observes it and chooses AA for the preset.
			Settings->SetOverallScalabilityLevel(CurrentOptions.QualityPreset);
			Scalability::FQualityLevels Levels;
			Levels.SetFromSingleQualityLevel(CurrentOptions.QualityPreset);
			Scalability::SetQualityLevels(Levels);
		}
	}
	PTLocalization::SetCulture(CurrentOptions.Culture);
	// The interface size: the game layer reads the application scale every frame (SGameLayerManager's DPI scale).
	if (UUserInterfaceSettings* Interface = GetMutableDefault<UUserInterfaceSettings>())
	{
		Interface->ApplicationScale = CurrentOptions.UiScale;
	}
	ApplyAudio();
}

void UPTOptionsSubsystem::ApplyAudio()
{
	const UPTAudioSettings* Audio = GetDefault<UPTAudioSettings>();
	if (Audio->OptionsMix.IsNull())
	{
		return;
	}
	const TArray<FSoftObjectPath> Assets = { Audio->OptionsMix.ToSoftObjectPath(), Audio->MasterClass.ToSoftObjectPath(),
		Audio->MusicClass.ToSoftObjectPath(), Audio->EffectsClass.ToSoftObjectPath() };
	AudioLoad = UAssetManager::GetStreamableManager().RequestAsyncLoad(Assets, FStreamableDelegate::CreateWeakLambda(this, [this]()
	{
		const UPTAudioSettings* Loaded = GetDefault<UPTAudioSettings>();
		UGameInstance* Game = GetGameInstance();
		UWorld* World = Game ? Game->GetWorld() : nullptr;
		USoundMix* Mix = Loaded->OptionsMix.Get();
		if (!World || !Mix)
		{
			return;
		}
		const TPair<USoundClass*, float> Volumes[] = { { Loaded->MasterClass.Get(), CurrentOptions.MasterVolume },
			{ Loaded->MusicClass.Get(), CurrentOptions.MusicVolume }, { Loaded->EffectsClass.Get(), CurrentOptions.EffectsVolume } };
		for (const TPair<USoundClass*, float>& Each : Volumes)
		{
			if (Each.Key)
			{
				UGameplayStatics::SetSoundMixClassOverride(World, Mix, Each.Key, Each.Value, 1.f, 0.f, true);
			}
		}
		UGameplayStatics::PushSoundMixModifier(World, Mix);
	}));
}

FPTOptions UPTOptionsSubsystem::ClampOptions(const FPTOptions& Options)
{
	FPTOptions Result = Options;
	Result.QualityPreset = FMath::Clamp(Result.QualityPreset, 0, 3);
	Result.MasterVolume = FMath::Clamp(Result.MasterVolume, 0.f, 1.f);
	Result.MusicVolume = FMath::Clamp(Result.MusicVolume, 0.f, 1.f);
	Result.EffectsVolume = FMath::Clamp(Result.EffectsVolume, 0.f, 1.f);
	Result.UiScale = FMath::Clamp(Result.UiScale, 0.8f, 1.3f);
	const UPTLanguageSettings* Languages = GetDefault<UPTLanguageSettings>();
	if (!Languages->Cultures.Contains(Result.Culture))
	{
		Result.Culture = Languages->DefaultCulture;
	}
	return Result;
}

float UPTOptionsSubsystem::StepValue(float Value, int32 Direction)
{
	return FMath::Clamp(Value + 0.1f * FMath::Sign(Direction), 0.f, 1.f);
}

FString UPTOptionsSubsystem::NextCulture(const FString& Culture, int32 Direction)
{
	const TArray<FString>& Cultures = GetDefault<UPTLanguageSettings>()->Cultures;
	if (Cultures.IsEmpty())
	{
		return GetDefault<UPTLanguageSettings>()->DefaultCulture;
	}
	const int32 Found = Cultures.IndexOfByKey(Culture);
	const int32 Index = Found == INDEX_NONE ? 0 : (Found + FMath::Sign(Direction) + Cultures.Num()) % Cultures.Num();
	return Cultures[Index];
}

int32 UPTOptionsSubsystem::NextPreset(int32 Preset, int32 Direction)
{
	return FMath::Clamp(Preset + FMath::Sign(Direction), 0, 3);
}

UPTOptionsSubsystem* UPTOptionsSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	return Instance ? Instance->GetSubsystem<UPTOptionsSubsystem>() : nullptr;
}
