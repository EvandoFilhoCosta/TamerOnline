// Copyright TamerOnline. All Rights Reserved.

#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTAppearanceComponent.h"
#include "Appearance/PTLocalTrainerVisuals.h"
#include "Appearance/PTAppearanceRules.h"
#include "Appearance/PTAppearanceSettings.h"
#include "Appearance/PTLookDefinition.h"
#include "Appearance/PTOutfitDefinition.h"
#include "Characters/PTTrainerCharacter.h"
#include "Framework/PTPlayerState.h"
#include "Tests/PTTestWorld.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Misc/AutomationTest.h"
#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#if WITH_DEV_AUTOMATION_TESTS

namespace PTAppearanceTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext
		| EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;

	constexpr uint16 Top = 1, Bottom = 2, Shoes = 3, Suit = 4, Hat = 5;
	constexpr uint16 GiantLook = 1, DivingLook = 2;

	UPTOutfitDefinition* MakeOutfit(uint16 Id, std::initializer_list<EPTOutfitSlot> Slots, bool bStarter, std::initializer_list<uint8> Bodies)
	{
		UPTOutfitDefinition* Outfit = NewObject<UPTOutfitDefinition>(GetTransientPackage());
		Outfit->OutfitId = Id;
		Outfit->bStarter = bStarter;
		for (const EPTOutfitSlot Slot : Slots)
		{
			Outfit->Slots |= 1 << static_cast<int32>(Slot);
		}
		for (const uint8 Body : Bodies)
		{
			FPTBodyMesh Entry;
			Entry.BodyId = Body;
			// Validation only checks that a mesh is named for the body; it never loads it.
			Entry.Mesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/PTTest/SKM_Fake.SKM_Fake")));
			Outfit->Meshes.Add(Entry);
		}
		return Outfit;
	}

	UPTLookDefinition* MakeLook(uint16 Id, EPTAppearanceLayer Layer)
	{
		UPTLookDefinition* Look = NewObject<UPTLookDefinition>(GetTransientPackage());
		Look->LookId = Id;
		Look->AllowedLayer = Layer;
		return Look;
	}

	/**
	 * Bodies 1 and 2. Starter Top, Bottom (both bodies) and Shoes (body 1 only); Suit (Top+Bottom+Shoes) and Hat are not
	 * starters. 3 dye colors, 2 skin tones.
	 */
	UPTAppearanceCatalog* MakeCatalog()
	{
		UPTAppearanceCatalog* Catalog = NewObject<UPTAppearanceCatalog>(GetTransientPackage());
		UPTOutfitDefinition* TopOutfit = MakeOutfit(Top, { EPTOutfitSlot::Top }, true, { 1, 2 });
		UPTOutfitDefinition* BottomOutfit = MakeOutfit(Bottom, { EPTOutfitSlot::Bottom }, true, { 1, 2 });
		UPTOutfitDefinition* ShoesOutfit = MakeOutfit(Shoes, { EPTOutfitSlot::Shoes }, true, { 1 });
		Catalog->Outfits = { TopOutfit, BottomOutfit, ShoesOutfit,
			MakeOutfit(Suit, { EPTOutfitSlot::Top, EPTOutfitSlot::Bottom, EPTOutfitSlot::Shoes }, false, { 1, 2 }),
			MakeOutfit(Hat, { EPTOutfitSlot::Hat }, false, { 1, 2 }) };
		Catalog->Looks = { MakeLook(GiantLook, EPTAppearanceLayer::Transform), MakeLook(DivingLook, EPTAppearanceLayer::Zone) };

		FPTBodyEntry Male;
		Male.BodyId = 1;
		Male.StarterOutfits = { TopOutfit, BottomOutfit, ShoesOutfit };
		FPTBodyEntry Female;
		Female.BodyId = 2;
		Female.StarterOutfits = { TopOutfit, BottomOutfit };
		Catalog->Bodies = { Male, Female };
		Catalog->DefaultBodyId = 1;

		Catalog->DyePalette = { FLinearColor::Red, FLinearColor::Green, FLinearColor::Blue };
		Catalog->SkinPalette = { FLinearColor(0.9f, 0.7f, 0.6f), FLinearColor(0.4f, 0.25f, 0.15f) };
		return Catalog;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTAppearanceResolveTest, "PT.Gameplay.Appearance.Resolve", PTAppearanceTest::Flags)

bool FPTAppearanceResolveTest::RunTest(const FString& Parameters)
{
	using namespace PTAppearanceTest;
	FPTAppearance Appearance;
	Appearance.BodyId = 1;
	FPTAppearanceOverrides Overrides;

	TestTrue(TEXT("Nothing worn: the base body"), PTAppearance::Resolve(Appearance, Overrides).Layer == EPTAppearanceLayer::Base);
	Appearance.Worn[3] = Top;
	TestTrue(TEXT("An outfit worn: the outfits layer"), PTAppearance::Resolve(Appearance, Overrides).Layer == EPTAppearanceLayer::Outfits);

	Overrides.TransformLookId = GiantLook;
	FPTResolvedAppearance Resolved = PTAppearance::Resolve(Appearance, Overrides);
	TestTrue(TEXT("A transformation covers the outfits"), Resolved.Layer == EPTAppearanceLayer::Transform);
	TestEqual(TEXT("...with its look"), static_cast<int32>(Resolved.LookId), static_cast<int32>(GiantLook));

	Overrides.ZoneLookId = DivingLook;
	Resolved = PTAppearance::Resolve(Appearance, Overrides);
	TestTrue(TEXT("A zone outfit is above a transformation"), Resolved.Layer == EPTAppearanceLayer::Zone);
	TestEqual(TEXT("...with its look"), static_cast<int32>(Resolved.LookId), static_cast<int32>(DivingLook));

	Overrides.ZoneLookId = 0;
	Resolved = PTAppearance::Resolve(Appearance, Overrides);
	TestTrue(TEXT("Leaving the zone brings the transformation back"), Resolved.Layer == EPTAppearanceLayer::Transform);
	TestEqual(TEXT("...with its look"), static_cast<int32>(Resolved.LookId), static_cast<int32>(GiantLook));

	Overrides.TransformLookId = 0;
	Resolved = PTAppearance::Resolve(Appearance, Overrides);
	TestTrue(TEXT("Ending the transformation brings the outfits back"), Resolved.Layer == EPTAppearanceLayer::Outfits);
	TestEqual(TEXT("...with no look"), static_cast<int32>(Resolved.LookId), static_cast<int32>(static_cast<uint16>(0)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTAppearanceValidateTest, "PT.Gameplay.Appearance.Validate", PTAppearanceTest::Flags)

bool FPTAppearanceValidateTest::RunTest(const FString& Parameters)
{
	using namespace PTAppearanceTest;
	const UPTAppearanceCatalog* Catalog = MakeCatalog();
	const FPTAppearance Starter = Catalog->MakeStarterAppearance(1);
	FString Reason;
	TestTrue(TEXT("The starter look is valid"), PTAppearance::Validate(Starter, *Catalog, Reason));
	TestEqual(TEXT("The starter look wears 3 outfits"), Starter.NumWorn(), 3);

	auto ExpectInvalid = [this, Catalog](const TCHAR* What, const FPTAppearance& Appearance)
	{
		FString Why;
		TestFalse(What, PTAppearance::Validate(Appearance, *Catalog, Why));
		TestFalse(FString::Printf(TEXT("%s has a reason"), What), Why.IsEmpty());
	};

	FPTAppearance Bad = Starter;
	Bad.BodyId = 9;
	ExpectInvalid(TEXT("Unknown body"), Bad);

	Bad = Starter;
	Bad.Worn[5] = 99;
	ExpectInvalid(TEXT("Unknown outfit"), Bad);

	Bad = Starter;
	Bad.Worn[5] = Starter.Worn[0];
	ExpectInvalid(TEXT("The same outfit twice"), Bad);

	Bad = Starter;
	Bad.Worn[5] = Suit;
	ExpectInvalid(TEXT("Suit shares slots with Top/Bottom/Shoes"), Bad);

	Bad = Catalog->MakeStarterAppearance(2);
	Bad.Worn[5] = Shoes;
	ExpectInvalid(TEXT("Shoes have no mesh for body 2"), Bad);

	Bad = Starter;
	Bad.Dye[2] = 3;
	ExpectInvalid(TEXT("Dye index outside the 3-color palette"), Bad);

	Bad = Starter;
	Bad.SkinTone = 2;
	ExpectInvalid(TEXT("Skin tone outside the 2-tone palette"), Bad);

	// Wear takes off what shares a slot; the result stays valid.
	FPTAppearance Changed = Starter;
	TestTrue(TEXT("Wear Suit"), PTAppearance::Wear(Changed, *Catalog->FindOutfit(Suit), *Catalog));
	TestEqual(TEXT("Suit replaces Top, Bottom and Shoes"), Changed.NumWorn(), 1);
	TestTrue(TEXT("Suit is worn"), Changed.IsWearing(Suit));
	TestTrue(TEXT("The result is valid"), PTAppearance::Validate(Changed, *Catalog, Reason));
	TestTrue(TEXT("Wear Hat next to Suit"), PTAppearance::Wear(Changed, *Catalog->FindOutfit(Hat), *Catalog));
	TestEqual(TEXT("Hat shares no slot with Suit"), Changed.NumWorn(), 2);
	TestTrue(TEXT("Unwear Suit"), PTAppearance::Unwear(Changed, Suit));
	TestFalse(TEXT("Unwear something not worn"), PTAppearance::Unwear(Changed, Suit));

	// A body change keeps the colors and drops what doesn't fit the new body.
	FPTAppearance Dyed = Starter;
	Dyed.Dye[1] = 2;
	const FPTAppearance Female = PTAppearance::WithBody(Dyed, 2, *Catalog);
	TestEqual(TEXT("Body 2"), static_cast<int32>(Female.BodyId), 2);
	TestEqual(TEXT("The dye is kept"), static_cast<int32>(Female.Dye[1]), 2);
	TestFalse(TEXT("Shoes (no body 2 mesh) are dropped"), Female.IsWearing(Shoes));
	TestTrue(TEXT("The body change is valid"), PTAppearance::Validate(Female, *Catalog, Reason));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTAppearanceOwnershipTest, "PT.Gameplay.Appearance.Ownership", PTAppearanceTest::Flags)

bool FPTAppearanceOwnershipTest::RunTest(const FString& Parameters)
{
	using namespace PTAppearanceTest;
	const UPTAppearanceCatalog* Catalog = MakeCatalog();
	FString Reason;

	const FPTAppearance Starter = Catalog->MakeStarterAppearance(1);
	TestTrue(TEXT("A player may wear starter outfits"),
		PTAppearance::CheckRequest(Starter, *Catalog, EPTAppearanceChangeSource::Player, nullptr, Reason) == EPTAppearanceResult::Applied);

	FPTAppearance WithSuit = Starter;
	PTAppearance::Wear(WithSuit, *Catalog->FindOutfit(Suit), *Catalog);
	TestTrue(TEXT("A player may not wear an outfit they don't own (F16 stub: starters only)"),
		PTAppearance::CheckRequest(WithSuit, *Catalog, EPTAppearanceChangeSource::Player, nullptr, Reason) == EPTAppearanceResult::NotOwned);
	TestTrue(TEXT("Staff skip the ownership check"),
		PTAppearance::CheckRequest(WithSuit, *Catalog, EPTAppearanceChangeSource::Staff, nullptr, Reason) == EPTAppearanceResult::Applied);
	TestTrue(TEXT("Systems skip the ownership check"),
		PTAppearance::CheckRequest(WithSuit, *Catalog, EPTAppearanceChangeSource::System, nullptr, Reason) == EPTAppearanceResult::Applied);

	FPTAppearance Broken = WithSuit;
	Broken.Dye[0] = 200;
	TestTrue(TEXT("Staff requests are still validated"),
		PTAppearance::CheckRequest(Broken, *Catalog, EPTAppearanceChangeSource::Staff, nullptr, Reason) == EPTAppearanceResult::Invalid);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTAppearanceWireSizeTest, "PT.Gameplay.Appearance.WireSize", PTAppearanceTest::Flags)

bool FPTAppearanceWireSizeTest::RunTest(const FString& Parameters)
{
	// docs/gdd/rede.md: the look replicates as small ids only. A name, path or float here breaks the byte budget.
	int32 Bytes = 0;
	int32 PartBytes = 0;
	for (const UScriptStruct* Struct : { FPTAppearance::StaticStruct(), FPTAppearanceOverrides::StaticStruct() })
	{
		for (TFieldIterator<FProperty> It(Struct); It; ++It)
		{
			TestTrue(FString::Printf(TEXT("%s.%s is uint8 or uint16"), *Struct->GetName(), *It->GetName()),
				It->IsA<FByteProperty>() || It->IsA<FUInt16Property>());
			Bytes += It->GetSize();
			if (Struct == FPTAppearance::StaticStruct() && (It->GetFName() == TEXT("Parts") || It->GetFName() == TEXT("HairColor") || It->GetFName() == TEXT("EyeColor") || It->GetFName() == TEXT("Sliders")))
			{
				PartBytes += It->GetSize();
			}
		}
	}
	TestEqual(TEXT("Original body/outfit/dye/override values stay 22 bytes"), Bytes - PartBytes, 22);
	TestTrue(TEXT("Original fields stay within their 24-byte budget"), Bytes - PartBytes <= 24);
	TestEqual(TEXT("Authorized parts/palettes/sliders add exactly 10 bytes"), PartBytes, 10);
	TestEqual(TEXT("Extended appearance + overrides stay within 32 bytes of values"), Bytes, 32);

	auto IsReplicated = [](const UStruct* Owner, const TCHAR* Name)
	{
		const FProperty* Property = FindFProperty<FProperty>(Owner, Name);
		return Property && Property->HasAnyPropertyFlags(CPF_Net);
	};
	TestTrue(TEXT("The component replicates Appearance"), IsReplicated(UPTAppearanceComponent::StaticClass(), TEXT("Appearance")));
	TestTrue(TEXT("The component replicates Overrides"), IsReplicated(UPTAppearanceComponent::StaticClass(), TEXT("Overrides")));
	TestNotNull(TEXT("The PlayerState keeps the record"), FindFProperty<FProperty>(APTPlayerState::StaticClass(), TEXT("Appearance")));
	TestFalse(TEXT("...without replicating it (the PlayerState is always relevant)"), IsReplicated(APTPlayerState::StaticClass(), TEXT("Appearance")));

	const UPTAppearanceComponent* Component = GetDefault<APTTrainerCharacter>()->GetAppearance();
	if (TestNotNull(TEXT("The trainer has an Appearance component"), Component))
	{
		TestTrue(TEXT("...that replicates"), Component->GetIsReplicated());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTAppearanceDyeTest, "PT.Gameplay.Appearance.DyeCPD", PTAppearanceTest::Flags)

bool FPTAppearanceDyeTest::RunTest(const FString& Parameters)
{
	using namespace PTAppearanceTest;
	FPTTestWorld TestWorld;
	APTTrainerCharacter* Trainer = TestWorld.World->SpawnActor<APTTrainerCharacter>();
	if (!TestNotNull(TEXT("Trainer spawned"), Trainer))
	{
		return false;
	}
	USkeletalMeshComponent* Body = Trainer->GetMesh();
	TArray<USkeletalMeshComponent*> Targets = { Body };
	for (int32 Index = 0; Index < 2; ++Index)
	{
		USkeletalMeshComponent* Part = NewObject<USkeletalMeshComponent>(Trainer);
		Part->SetupAttachment(Body);
		Part->RegisterComponent();
		Part->SetLeaderPoseComponent(Body);
		Targets.Add(Part);
	}

	const UPTAppearanceCatalog* Catalog = MakeCatalog();
	FPTAppearance Appearance = Catalog->MakeStarterAppearance(1);
	Appearance.Dye[static_cast<int32>(EPTAppearanceRegion::Body)] = 1; // green
	Appearance.Dye[static_cast<int32>(EPTAppearanceRegion::Legs)] = 2; // blue
	Appearance.SkinTone = 1;
	const FPTAppearanceColors Colors = Catalog->ResolveColors(Appearance);

	for (USkeletalMeshComponent* Target : Targets)
	{
		PTAppearance::WriteColors(*Target, Colors);
	}

	auto ReadColor = [](const USkeletalMeshComponent* Component, int32 Index)
	{
		const TArray<float>& Data = Component->GetCustomPrimitiveData().Data;
		return Data.Num() >= Index + 4 ? FLinearColor(Data[Index], Data[Index + 1], Data[Index + 2], Data[Index + 3]) : FLinearColor::Transparent;
	};
	for (const USkeletalMeshComponent* Target : Targets)
	{
		const FString Name = Target == Body ? TEXT("body") : Target->GetName();
		TestEqual(FString::Printf(TEXT("%s: Head dye (red) at %d"), *Name, PTAppearance::DyeIndex(EPTAppearanceRegion::Head)),
			ReadColor(Target, PTAppearance::DyeIndex(EPTAppearanceRegion::Head)), FLinearColor::Red);
		TestEqual(FString::Printf(TEXT("%s: Body dye (green)"), *Name), ReadColor(Target, PTAppearance::DyeIndex(EPTAppearanceRegion::Body)), FLinearColor::Green);
		TestEqual(FString::Printf(TEXT("%s: Legs dye (blue)"), *Name), ReadColor(Target, PTAppearance::DyeIndex(EPTAppearanceRegion::Legs)), FLinearColor::Blue);
		TestEqual(FString::Printf(TEXT("%s: skin at %d"), *Name, PTAppearance::SkinIndex), ReadColor(Target, PTAppearance::SkinIndex), Catalog->SkinPalette[1]);
		TestEqual(FString::Printf(TEXT("%s: no material override (no dynamic instance)"), *Name), Target->GetNumOverrideMaterials(), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTAppearanceCapsuleTest, "PT.Gameplay.Appearance.CapsuleUnchanged", PTAppearanceTest::Flags)

bool FPTAppearanceCapsuleTest::RunTest(const FString& Parameters)
{
	FPTTestWorld TestWorld;
	APTTrainerCharacter* Trainer = TestWorld.World->SpawnActor<APTTrainerCharacter>();
	if (!TestNotNull(TEXT("Trainer spawned"), Trainer))
	{
		return false;
	}
	const UCapsuleComponent* Capsule = Trainer->GetCapsuleComponent();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const FVector MeshScale = Trainer->GetMesh()->GetRelativeScale3D();

	Trainer->GetAppearance()->ApplyLookScale(1.5f);
	TestEqual(TEXT("The mesh is scaled"), Trainer->GetMesh()->GetRelativeScale3D(), MeshScale * 1.5f);
	TestEqual(TEXT("The capsule radius is unchanged"), Capsule->GetScaledCapsuleRadius(), Radius);
	TestEqual(TEXT("The capsule half-height is unchanged"), Capsule->GetScaledCapsuleHalfHeight(), HalfHeight);

	Trainer->GetAppearance()->ApplyLookScale(1.f);
	TestEqual(TEXT("Scale 1 restores the mesh"), Trainer->GetMesh()->GetRelativeScale3D(), MeshScale);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTAppearanceCatalogTest, "PT.Gameplay.Appearance.Catalog",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPTAppearanceCatalogTest::RunTest(const FString& Parameters)
{
	// The real catalog (Tools/unreal/m1_appearance_assets.py) loads and passes its data validation.
	const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog();
	if (!TestNotNull(TEXT("The configured appearance catalog loads"), Catalog))
	{
		return false;
	}
#if WITH_EDITOR
	FDataValidationContext Context;
	const EDataValidationResult Result = Catalog->IsDataValid(Context);
	for (const FDataValidationContext::FIssue& Issue : Context.GetIssues())
	{
		if (Issue.Severity == EMessageSeverity::Error)
		{
			AddError(Issue.Message.ToString());
		}
		else
		{
			AddWarning(Issue.Message.ToString());
		}
	}
	TestNotEqual(TEXT("The catalog is valid"), Result, EDataValidationResult::Invalid);
#endif
	// The character pack that lives only on one machine (UPTLocalTrainerVisuals).
	TestTrue(TEXT("A local body is shown when it is on and the asset has it"), UPTLocalTrainerVisuals::ShouldUse(true, true, 0));
	TestFalse(TEXT("...not when it is off, or the asset has no such body"), UPTLocalTrainerVisuals::ShouldUse(false, true, 0) || UPTLocalTrainerVisuals::ShouldUse(true, false, 0));
	TestFalse(TEXT("...and a full look (a transformation) still wins"), UPTLocalTrainerVisuals::ShouldUse(true, true, 3));
	UPTLocalTrainerVisuals* LocalBodies = NewObject<UPTLocalTrainerVisuals>();
	LocalBodies->Bodies.AddDefaulted_GetRef().BodyId = 2;
	TestTrue(TEXT("A body is found by its id"), LocalBodies->FindBody(2) != nullptr && LocalBodies->FindBody(1) == nullptr);
	TestTrue(TEXT("The local asset is never inside the project's own content"), UPTLocalTrainerVisuals::AssetPath.GetLongPackageName().StartsWith(TEXT("/Game/_LocalPlaceholder/")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
