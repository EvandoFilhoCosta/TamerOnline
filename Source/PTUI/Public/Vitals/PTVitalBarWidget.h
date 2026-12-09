// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "AttributeSet.h"
#include "Abilities/PTAbilitySystemView.h"
#include "PTVitalBarWidget.generated.h"

class UAbilitySystemComponent;
class UBorder;
class UHorizontalBox;
class UProgressBar;
class UTextBlock;
struct FOnAttributeChangeData;

/**
 * HP/MP bar over a body (ADR-006), with the body's name above it (the user's block 4, 2026-10-02). The body pushes its ability system (IPTAbilitySystemView); the bar follows the
 * Health/MaxHealth (and Mana/MaxMana for bodies with MP) change delegates and never ticks. The MP bar shows only when
 * MP reaches this machine (creatures, owner only, ADR-011); a trainer has none.
 * Layout: a WBP child can provide HealthBar and ManaBar. Without one (the class used directly, as now), a placeholder
 * layout is built in code.
 */
UCLASS()
class PTUI_API UPTVitalBarWidget : public UUserWidget, public IPTAbilitySystemView
{
	GENERATED_BODY()

public:
	virtual void SetAbilitySystem(UAbilitySystemComponent* InAbilitySystem) override;
	virtual void SetDisplayName(const FText& Name) override;
	virtual void SetNameVisible(bool bVisible) override;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Vitals")
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Vitals")
	TObjectPtr<UProgressBar> ManaBar;

	/** The name over the bars (a species, "(Leader)", a player). */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Vitals")
	TObjectPtr<UTextBlock> NameText;

	/** The six status chips under the bars; only owned Status.* tags are visible. */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Vitals")
	TObjectPtr<UHorizontalBox> StatusRow;

	/** Placeholder layout (used only without a WBP layout). */
	UPROPERTY(EditDefaultsOnly, Category = "Vitals|Placeholder")
	FVector2D PlaceholderSize = FVector2D(80.f, 12.f);

	UPROPERTY(EditDefaultsOnly, Category = "Vitals|Placeholder")
	FLinearColor HealthColor = FLinearColor(0.15f, 0.8f, 0.2f);

	UPROPERTY(EditDefaultsOnly, Category = "Vitals|Placeholder")
	FLinearColor ManaColor = FLinearColor(0.2f, 0.4f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "Vitals|Placeholder")
	int32 NameFontSize = 9;

private:
	void BuildPlaceholderLayout();
	void BuildStatusChips();
	void Bind();
	void Unbind();
	void OnVitalChanged(const FOnAttributeChangeData& Data);
	void Refresh();

	TWeakObjectPtr<UAbilitySystemComponent> AbilitySystem;
	bool bHasName = false;
	bool bNameVisible = true;
	TArray<TPair<FGameplayAttribute, FDelegateHandle>> Bindings;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> StatusPills;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> StatusTexts;
	FTimerHandle StatusTimer;
};
