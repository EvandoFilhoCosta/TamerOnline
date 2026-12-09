// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PTTargetPlateWidget.generated.h"

class APTCreatureCharacter;
class UProgressBar;
class UTextBlock;
class UVerticalBox;

/** The owning player's selected creature: canvas name and red health bar, driven by selection and GAS events. */
UCLASS()
class PTUI_API UPTTargetPlateWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	static FText FormatName(const FText& Name);
	static APTCreatureCharacter* PickCreature(AActor* Selected);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void Select(AActor* Selected);
	void ReleaseTarget();
	void Place();
	void RefreshHealth();
	FDelegateHandle SelectionHandle;
	FDelegateHandle HealthHandle;
	FDelegateHandle MaxHealthHandle;
	FTimerHandle PlaceTimer;
	TWeakObjectPtr<APTCreatureCharacter> Target;
	TWeakObjectPtr<class UAbilitySystemComponent> BoundAbilitySystem;
	TWeakObjectPtr<UUserWidget> ReplacedVitalWidget;
	float VitalWidgetOpacity = 1.f;
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Plate;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NameText;
	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> HealthBar;
};
