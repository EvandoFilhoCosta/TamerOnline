// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "Attributes/PTAttributeLayer.h"
#include "PTGameplayEffect.generated.h"

/**
 * Base of every gameplay effect in the project (ADR-005). The effect belongs to one attribute layer (F6), and every
 * modifier it has is evaluated in that layer's GAS channel. Designers pick the layer; the channel on each modifier is
 * overwritten on load, on edit, on compile and on save, and data validation reports a mismatch. That way no effect can
 * land in the wrong layer by accident.
 */
UCLASS()
class PTGAMEPLAY_API UPTGameplayEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	EPTAttributeLayer GetLayer() const { return Layer; }

	/** For effects built in code (native classes, tests): sets the layer and stamps its channel on every modifier. */
	void SetLayer(EPTAttributeLayer NewLayer) { Layer = NewLayer; StampLayerChannel(); }

	/** Writes Layer's channel into every modifier. */
	void StampLayerChannel();

	/**
	 * Sets a modifier's evaluation channel. Works while the ability system is not initialized yet (in a native
	 * constructor), unlike FGameplayModEvaluationChannelSettings::SetEvaluationChannel.
	 */
	static void SetModifierLayer(FGameplayModifierInfo& Modifier, EPTAttributeLayer InLayer);

	/** The channel index stored on a modifier (no validity check against the ability system settings). */
	static int32 GetModifierChannelIndex(const FGameplayModifierInfo& Modifier);

	virtual void PostLoad() override;
#if WITH_EDITOR
	virtual void PostCDOCompiled(const FPostCDOCompiledContext& Context) override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void PreSave(FObjectPreSaveContext SaveContext) override;
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	/** The attribute layer of this effect. Buffs, debuffs and status conditions are Temporary (the last layer). */
	UPROPERTY(EditDefaultsOnly, Category = "Layer")
	EPTAttributeLayer Layer = EPTAttributeLayer::Temporary;
};
