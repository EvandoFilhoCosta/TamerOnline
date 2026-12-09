// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "PTStateVfxComponent.generated.h"

class UAbilitySystemComponent;
class UNiagaraComponent;
struct FPTStateVfx;
struct FStreamableHandle;

/**
 * The looks a body wears while it has a status, a buff or a shield (UPTMoveVfxSettings::StateEffects): a looping
 * Niagara effect per tag, on every machine but a dedicated server. Purely cosmetic; it reads the replicated tags and
 * changes nothing. Tick off.
 */
UCLASS(ClassGroup = (TamerOnline), meta = (BlueprintSpawnableComponent))
class PTGAMEPLAY_API UPTStateVfxComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTStateVfxComponent();

	/** Starts listening to Body's tags (called by the owner once its ability system exists). */
	void Bind(UAbilitySystemComponent* Body);

	/** How many looks are showing (for tests and pictures). */
	int32 GetShownCount() const { return Shown.Num(); }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleTagChanged(const FGameplayTag Tag, int32 Count);
	void ShowLook(const FPTStateVfx& Row);
	void HideLook(const FGameplayTag& Tag);
	float GetBodyScale() const;

	TWeakObjectPtr<UAbilitySystemComponent> BoundBody;
	TMap<FGameplayTag, FDelegateHandle> TagHandles;

	UPROPERTY(Transient)
	TMap<FGameplayTag, TObjectPtr<UNiagaraComponent>> Shown;

	TArray<TSharedPtr<FStreamableHandle>> Loads;
};
