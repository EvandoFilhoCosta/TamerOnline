// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Character.h"
#include "Appearance/PTAppearanceTypes.h"
#include "PTAppearanceStudioWidget.generated.h"

/** Presentation only. Never possesses a player or sends account requests. */
UCLASS()
class PTUI_API APTAppearancePreviewActor : public ACharacter
{
	GENERATED_BODY()

public:
	APTAppearancePreviewActor();

	UPROPERTY()
	TObjectPtr<class UPTAppearanceComponent> Appearance;
};

/** Opt-in editor development studio; the same editor can supply a draft to the real creation flow. */
UCLASS()
class PTUI_API UPTAppearanceStudioWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void ConfigureCreation(TFunction<void(const FPTAppearance&, const FString&)> InConfirm);
	void SetRequestError(const FText& Error)
	{
		bSubmitting = false;
		RequestError = Error;
	}

	const FPTAppearance& GetDraft() const
	{
		return Draft;
	}

	static bool IsDevelopmentEnabled();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	void Build();
	void Act(int32 Action);
	void Apply();
	void Camera();
	void CaptureStep();
	void Animate();

	UPROPERTY()
	TObjectPtr<APTAppearancePreviewActor> Model;

	UPROPERTY()
	TObjectPtr<APTAppearancePreviewActor> Npc;

	UPROPERTY()
	TObjectPtr<class ASceneCapture2D> Capture;

	UPROPERTY()
	TObjectPtr<class UTextureRenderTarget2D> Target;

	UPROPERTY()
	TObjectPtr<class UTextBlock> Status;

	UPROPERTY()
	TObjectPtr<class UEditableTextBox> Name;

	UPROPERTY()
	TArray<TObjectPtr<class UPTIndexedButton>> Buttons;

	TFunction<void(const FPTAppearance&, const FString&)> Confirm;
	FPTAppearance Draft;
	FTimerHandle AnimationTimer, ShotTimer;
	float Yaw = 0, Distance = 420;
	int32 Selection = 0, Motion = 0, Shot = 0;
	FText RequestError;
	bool bSubmitting = false;
	bool bCreation = false, bBuilt = false;
};
