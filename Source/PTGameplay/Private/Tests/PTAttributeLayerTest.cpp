// Copyright TamerOnline. All Rights Reserved.

#include "Abilities/PTGameplayEffect.h"
#include "Abilities/PTGE_Layer_TrainerLevel.h"
#include "Attributes/PTAttributeLayer.h"
#include "Tests/PTTestWorld.h"
#include "AbilitySystemGlobals.h"
#include "GameplayAbilitiesDeveloperSettings.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTAttributeLayerTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext
		| EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;

	/** An infinite effect in Layer with one modifier on Attack. */
	UPTGameplayEffect* MakeEffect(EPTAttributeLayer Layer, EGameplayModOp::Type Op, float Magnitude)
	{
		UPTGameplayEffect* Effect = NewObject<UPTGameplayEffect>(GetTransientPackage());
		Effect->DurationPolicy = EGameplayEffectDurationType::Infinite;
		FGameplayModifierInfo& Modifier = Effect->Modifiers.AddDefaulted_GetRef();
		Modifier.Attribute = UPTOffenseSet::GetAttackAttribute();
		Modifier.ModifierOp = Op;
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(Magnitude));
		Effect->SetLayer(Layer);
		return Effect;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTAttributeLayerMappingTest, "PT.Gameplay.GAS.LayerChannels", PTAttributeLayerTest::Flags)

bool FPTAttributeLayerMappingTest::RunTest(const FString& Parameters)
{
	// F6 order (ADR-005): base value, then Variant, TrainerLevel, Potential, Enhancement, HeldItem, Form, Collection, Temporary.
	const EPTAttributeLayer Order[] = {
		EPTAttributeLayer::Variant, EPTAttributeLayer::TrainerLevel, EPTAttributeLayer::Potential, EPTAttributeLayer::Enhancement,
		EPTAttributeLayer::HeldItem, EPTAttributeLayer::Form, EPTAttributeLayer::CollectionBonus, EPTAttributeLayer::Temporary };
	TestEqual(TEXT("8 layers"), PTAttributeLayers::NumLayers, 8);
	TestTrue(TEXT("Variant comes before TrainerLevel"),
		PTAttributeLayers::ToChannelIndex(EPTAttributeLayer::Variant) < PTAttributeLayers::ToChannelIndex(EPTAttributeLayer::TrainerLevel));

	TestTrue(TEXT("Modifier evaluation channels are enabled ([/Script/GameplayAbilities.AbilitySystemGlobals])"),
		GetDefault<UGameplayAbilitiesDeveloperSettings>()->bAllowGameplayModEvaluationChannels);

	const UAbilitySystemGlobals& Globals = UAbilitySystemGlobals::Get();
	int32 Previous = -1;
	for (const EPTAttributeLayer Layer : Order)
	{
		const int32 Channel = PTAttributeLayers::ToChannelIndex(Layer);
		const FString Name = UEnum::GetValueAsString(Layer);
		TestTrue(FString::Printf(TEXT("%s channel comes after the previous layer"), *Name), Channel > Previous);
		TestTrue(FString::Printf(TEXT("%s channel has an alias (is valid)"), *Name),
			Globals.IsGameplayModEvaluationChannelValid(static_cast<EGameplayModEvaluationChannel>(Channel)));
		Previous = Channel;
	}

	// The trainer level effect puts every modifier in its layer.
	const UPTGE_Layer_TrainerLevel* LevelLayer = GetDefault<UPTGE_Layer_TrainerLevel>();
	TestEqual(TEXT("Trainer level effect has one modifier per scaled attribute"),
		LevelLayer->Modifiers.Num(), UPTGE_Layer_TrainerLevel::GetScaledAttributes().Num());
	for (const FGameplayModifierInfo& Modifier : LevelLayer->Modifiers)
	{
		TestEqual(TEXT("Trainer level modifier is in the TrainerLevel channel"), UPTGameplayEffect::GetModifierChannelIndex(Modifier),
			PTAttributeLayers::ToChannelIndex(EPTAttributeLayer::TrainerLevel));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTAttributeLayerMathTest, "PT.Gameplay.GAS.LayerOrderMath", PTAttributeLayerTest::Flags)

bool FPTAttributeLayerMathTest::RunTest(const FString& Parameters)
{
	using namespace PTAttributeLayerTest;

	// Base 100, Variant +50, TrainerLevel x2, Temporary +10: (100 + 50) x 2 + 10 = 310. Any other order differs
	// (e.g. 100 x 2 + 50 + 10 = 260, (100 + 50 + 10) x 2 = 320). Applied in reverse order on purpose.
	FPTTestWorld TestWorld;
	UAbilitySystemComponent* ASC = TestWorld.SpawnAbilityActor();
	ASC->SetNumericAttributeBase(UPTOffenseSet::GetAttackAttribute(), 100.f);

	const FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
	ASC->ApplyGameplayEffectToSelf(MakeEffect(EPTAttributeLayer::Temporary, EGameplayModOp::AddBase, 10.f), 1.f, Context);
	ASC->ApplyGameplayEffectToSelf(MakeEffect(EPTAttributeLayer::TrainerLevel, EGameplayModOp::MultiplyAdditive, 2.f), 1.f, Context);
	const FActiveGameplayEffectHandle Variant =
		ASC->ApplyGameplayEffectToSelf(MakeEffect(EPTAttributeLayer::Variant, EGameplayModOp::AddBase, 50.f), 1.f, Context);

	TestEqual(TEXT("Layers stack in F6 order"), ASC->GetNumericAttribute(UPTOffenseSet::GetAttackAttribute()), 310.f);
	TestEqual(TEXT("The base value is untouched"), ASC->GetNumericAttributeBase(UPTOffenseSet::GetAttackAttribute()), 100.f);

	ASC->RemoveActiveGameplayEffect(Variant);
	TestEqual(TEXT("Without the variant: 100 x 2 + 10"), ASC->GetNumericAttribute(UPTOffenseSet::GetAttackAttribute()), 210.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTVitalClampTest, "PT.Gameplay.GAS.VitalClamp", PTAttributeLayerTest::Flags)

bool FPTVitalClampTest::RunTest(const FString& Parameters)
{
	FPTTestWorld TestWorld;
	UAbilitySystemComponent* ASC = TestWorld.SpawnAbilityActor();
	ASC->SetNumericAttributeBase(UPTVitalSet::GetMaxHealthAttribute(), 100.f);
	ASC->SetNumericAttributeBase(UPTVitalSet::GetHealthAttribute(), 100.f);

	ASC->SetNumericAttributeBase(UPTVitalSet::GetHealthAttribute(), 250.f);
	TestEqual(TEXT("Health can't exceed MaxHealth"), ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), 100.f);

	ASC->SetNumericAttributeBase(UPTVitalSet::GetHealthAttribute(), -20.f);
	TestEqual(TEXT("Health can't go below 0"), ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), 0.f);

	// Raising the maximum keeps the ratio: half health before, half health after.
	ASC->SetNumericAttributeBase(UPTVitalSet::GetHealthAttribute(), 50.f);
	ASC->SetNumericAttributeBase(UPTVitalSet::GetMaxHealthAttribute(), 200.f);
	TestEqual(TEXT("Health keeps its ratio when MaxHealth doubles"), ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), 100.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
