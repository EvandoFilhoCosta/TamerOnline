// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "InputCoreTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PTOptionsSubsystem.generated.h"

USTRUCT()
struct PTCORE_API FPTOptions
{
	GENERATED_BODY()

	UPROPERTY(Config)
	int32 QualityPreset = 2;

	UPROPERTY(Config)
	float MasterVolume = 1.f;

	UPROPERTY(Config)
	float MusicVolume = 1.f;

	UPROPERTY(Config)
	float EffectsVolume = 1.f;

	UPROPERTY(Config)
	FString Culture = TEXT("pt-BR");

	UPROPERTY(Config)
	float UiScale = 1.f;

	UPROPERTY(Config)
	bool bCameraShake = true;
};

/** Where the options' volumes go (Tools/unreal/audio_classes.py). [/Script/PTCore.PTAudioSettings] of DefaultGame.ini. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "PT Audio"))
class PTCORE_API UPTAudioSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category = "Audio")
	TSoftObjectPtr<class USoundClass> MasterClass;

	UPROPERTY(Config, EditAnywhere, Category = "Audio")
	TSoftObjectPtr<class USoundClass> MusicClass;

	UPROPERTY(Config, EditAnywhere, Category = "Audio")
	TSoftObjectPtr<class USoundClass> EffectsClass;

	/** The mix pushed with the three volumes as overrides of the three classes. */
	UPROPERTY(Config, EditAnywhere, Category = "Audio")
	TSoftObjectPtr<class USoundMix> OptionsMix;
};

/** Per-machine options and the one path that loads, saves and applies them. */
UCLASS(Config = GameUserSettings)
class PTCORE_API UPTOptionsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	FPTOptions Load();
	void Save(const FPTOptions& Options);
	void Apply(const FPTOptions& Options);
	const FPTOptions& GetOptions() const { return CurrentOptions; }

	static FPTOptions ClampOptions(const FPTOptions& Options);
	static float StepValue(float Value, int32 Direction);
	static FString NextCulture(const FString& Culture, int32 Direction = 1);
	static int32 NextPreset(int32 Preset, int32 Direction = 1);
	static UPTOptionsSubsystem* Get(const UObject* WorldContext);

	UPROPERTY(Config)
	TMap<FName, FKey> KeyboardKeys;

	void SaveKeyboardKeys() { SaveConfig(); }

private:
	/** The volumes into the sound classes (once their assets are loaded) and the interface size into the UI scale. */
	void ApplyAudio();

	UPROPERTY(Config)
	FPTOptions SavedOptions;

	FPTOptions CurrentOptions;
	TSharedPtr<struct FStreamableHandle> AudioLoad;
};
