// Copyright TamerOnline. All Rights Reserved.

#include "Abilities/PTGameplayEffect.h"
#include "UObject/ObjectSaveContext.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "PTGameplayEffect"

namespace PTGameplayEffectPrivate
{
	/**
	 * FGameplayModEvaluationChannelSettings::Channel is protected, and its setter asks the ability system globals whether
	 * the channel is valid, which would initialize them from a class default object constructor. Reflection writes and
	 * reads the stored value directly; whether the channel is enabled is checked by the tests (ADR-005).
	 */
	FEnumProperty* GetChannelProperty()
	{
		static FEnumProperty* Property = CastField<FEnumProperty>(
			FGameplayModEvaluationChannelSettings::StaticStruct()->FindPropertyByName(TEXT("Channel")));
		check(Property);
		return Property;
	}
}

void UPTGameplayEffect::SetModifierLayer(FGameplayModifierInfo& Modifier, EPTAttributeLayer InLayer)
{
	FEnumProperty* Property = PTGameplayEffectPrivate::GetChannelProperty();
	void* Value = Property->ContainerPtrToValuePtr<void>(&Modifier.EvaluationChannelSettings);
	Property->GetUnderlyingProperty()->SetIntPropertyValue(Value, static_cast<int64>(PTAttributeLayers::ToChannelIndex(InLayer)));
}

int32 UPTGameplayEffect::GetModifierChannelIndex(const FGameplayModifierInfo& Modifier)
{
	const FEnumProperty* Property = PTGameplayEffectPrivate::GetChannelProperty();
	const void* Value = Property->ContainerPtrToValuePtr<void>(&Modifier.EvaluationChannelSettings);
	return static_cast<int32>(Property->GetUnderlyingProperty()->GetSignedIntPropertyValue(Value));
}

void UPTGameplayEffect::StampLayerChannel()
{
	for (FGameplayModifierInfo& Modifier : Modifiers)
	{
		SetModifierLayer(Modifier, Layer);
	}
}

void UPTGameplayEffect::PostLoad()
{
	Super::PostLoad();
	StampLayerChannel();
}

#if WITH_EDITOR
void UPTGameplayEffect::PostCDOCompiled(const FPostCDOCompiledContext& Context)
{
	Super::PostCDOCompiled(Context);
	StampLayerChannel();
}

void UPTGameplayEffect::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	StampLayerChannel();
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void UPTGameplayEffect::PreSave(FObjectPreSaveContext SaveContext)
{
	StampLayerChannel();
	Super::PreSave(SaveContext);
}

EDataValidationResult UPTGameplayEffect::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = EDataValidationResult::Valid;
	const int32 Expected = PTAttributeLayers::ToChannelIndex(Layer);
	for (int32 Index = 0; Index < Modifiers.Num(); ++Index)
	{
		if (GetModifierChannelIndex(Modifiers[Index]) != Expected)
		{
			Context.AddError(FText::Format(LOCTEXT("WrongChannel", "Modifier {0} is not in the channel of layer {1}. Resave the effect (ADR-005)."),
				FText::AsNumber(Index), UEnum::GetDisplayValueAsText(Layer)));
			Result = EDataValidationResult::Invalid;
		}
	}

	// The engine version updates the editor status text, so it runs last.
	return CombineDataValidationResults(Result, Super::IsDataValid(Context));
}
#endif

#undef LOCTEXT_NAMESPACE
