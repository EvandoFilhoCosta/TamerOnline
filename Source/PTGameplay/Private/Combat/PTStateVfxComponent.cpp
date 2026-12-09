// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTStateVfxComponent.h"
#include "AbilitySystemComponent.h"
#include "Combat/PTMoveVfxActor.h"
#include "Combat/PTMoveVfxSettings.h"
#include "Components/CapsuleComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/Character.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

UPTStateVfxComponent::UPTStateVfxComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

void UPTStateVfxComponent::Bind(UAbilitySystemComponent* Body)
{
	if (!Body || BoundBody.Get() == Body || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	BoundBody = Body;
	for (const FPTStateVfx& Row : GetDefault<UPTMoveVfxSettings>()->StateEffects)
	{
		if (!Row.Tag.IsValid() || TagHandles.Contains(Row.Tag))
		{
			continue;
		}
		TagHandles.Add(Row.Tag, Body->RegisterGameplayTagEvent(Row.Tag, EGameplayTagEventType::NewOrRemoved)
			.AddUObject(this, &ThisClass::HandleTagChanged));
		if (Body->HasMatchingGameplayTag(Row.Tag))
		{
			ShowLook(Row);
		}
	}
}

void UPTStateVfxComponent::HandleTagChanged(const FGameplayTag Tag, int32 Count)
{
	if (Count <= 0)
	{
		HideLook(Tag);
		return;
	}
	if (const FPTStateVfx* Row = GetDefault<UPTMoveVfxSettings>()->StateEffects.FindByPredicate([&Tag](const FPTStateVfx& Each) { return Each.Tag == Tag; }))
	{
		ShowLook(*Row);
	}
}

void UPTStateVfxComponent::ShowLook(const FPTStateVfx& Row)
{
	const FPTMoveVfxKindSystem* KindSystem = GetDefault<UPTMoveVfxSettings>()->FindSystem(Row.Kind);
	if ((!KindSystem && Row.System.IsNull()) || Shown.Contains(Row.Tag))
	{
		return;
	}
	const FGameplayTag Tag = Row.Tag;
	// The state's own look (bubbles, sparks, "Z"s: efeitos-golpes.md §5), else the kind's shared system.
	FPTMoveVfxKindSystem System;
	if (!Row.System.IsNull())
	{
		System.Kind = Row.Kind;
		System.System = Row.System;
		System.ReferenceSize = Row.ReferenceSize;
	}
	else
	{
		System = *KindSystem;
	}
	const FLinearColor Color = Row.Color;
	const float Size = Row.Size;
	const EPTMoveVfxKind Kind = Row.Kind;
	Loads.Add(UAssetManager::GetStreamableManager().RequestAsyncLoad(System.System.ToSoftObjectPath(),
		FStreamableDelegate::CreateWeakLambda(this, [this, Tag, System, Color, Size, Kind]()
		{
			UNiagaraSystem* Asset = System.System.Get();
			const UAbilitySystemComponent* Body = BoundBody.Get();
			AActor* Owner = GetOwner();
			// The tag may have gone while the system loaded, or the world with it.
			const UWorld* World = Owner ? Owner->GetWorld() : nullptr;
			if (!World || World->bIsTearingDown || Owner->IsActorBeingDestroyed())
			{
				return;
			}
			if (!Asset || !Owner || !Body || !Body->HasMatchingGameplayTag(Tag) || Shown.Contains(Tag))
			{
				return;
			}
			UNiagaraComponent* Look = NewObject<UNiagaraComponent>(Owner);
			Look->SetupAttachment(Owner->GetRootComponent());
			Look->SetAutoActivate(false);
			Look->SetAsset(Asset);
			Look->SetVariableLinearColor(TEXT("User.Color"), Color);
			Look->SetVariableFloat(TEXT("User.Size"), Size);
			Look->SetRelativeScale3D(PTMoveVfx::NiagaraScale(Kind, Size * GetBodyScale(), System.ReferenceSize));
			// Motes fall from above the body; the other looks sit on its middle.
			const ACharacter* Character = Cast<ACharacter>(Owner);
			const float HalfHeight = Character ? Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 50.f;
			Look->SetRelativeLocation(FVector(0.f, 0.f, Kind == EPTMoveVfxKind::Motes ? HalfHeight * 0.6f : 0.f));
			Look->RegisterComponent();
			Look->Activate(true);
			Shown.Add(Tag, Look);
		})));
}

void UPTStateVfxComponent::HideLook(const FGameplayTag& Tag)
{
	TObjectPtr<UNiagaraComponent> Look;
	if (Shown.RemoveAndCopyValue(Tag, Look) && Look)
	{
		// The last particles fade out on their own, then the component goes.
		Look->SetAutoDestroy(true);
		Look->Deactivate();
	}
}

float UPTStateVfxComponent::GetBodyScale() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	const float Radius = Character ? Character->GetCapsuleComponent()->GetScaledCapsuleRadius() : 0.f;
	const float Reference = GetDefault<UPTMoveVfxSettings>()->StateReferenceRadius;
	return Radius > 0.f ? FMath::Clamp(Radius / FMath::Max(Reference, 1.f), 0.6f, 3.f) : 1.f;
}

void UPTStateVfxComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAbilitySystemComponent* Body = BoundBody.Get())
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : TagHandles)
		{
			Body->RegisterGameplayTagEvent(Pair.Key, EGameplayTagEventType::NewOrRemoved).Remove(Pair.Value);
		}
	}
	TagHandles.Reset();
	for (TSharedPtr<FStreamableHandle>& Load : Loads)
	{
		if (Load.IsValid())
		{
			Load->CancelHandle();
		}
	}
	Loads.Reset();
	Super::EndPlay(EndPlayReason);
}
