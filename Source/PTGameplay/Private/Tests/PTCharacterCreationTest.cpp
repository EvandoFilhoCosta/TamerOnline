// Copyright TamerOnline. All Rights Reserved.

#include "Appearance/PTCharacterCreation.h"
#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTAppearanceRules.h"
#include "Appearance/PTAppearanceSettings.h"
#include "JsonObjectConverter.h"
#include "Appearance/PTBodyParts.h"
#include "Appearance/PTOutfitDefinition.h"
#include "Interaction/PTNpcActor.h"
#include "Framework/PTPlayerController.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTCreationTest
{
	TSoftObjectPtr<USkeletalMesh> Mesh(const TCHAR* Name)
	{
		return TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(FString::Printf(TEXT("/Game/Test/%s.%s"), Name, Name)));
	}

	UPTOutfitDefinition* Outfit(uint16 Id, EPTOutfitSlot Slot, TConstArrayView<uint8> Bodies, bool bStarter = true)
	{
		UPTOutfitDefinition* Result = NewObject<UPTOutfitDefinition>();
		Result->OutfitId = Id;
		Result->Slots = 1 << static_cast<int32>(Slot);
		Result->bStarter = bStarter;
		for (const uint8 BodyId : Bodies)
		{
			FPTBodyMesh Row;
			Row.BodyId = BodyId;
			Row.Mesh = Mesh(TEXT("Cloth"));
			Result->Meshes.Add(Row);
		}
		return Result;
	}
}

/**
 * The creation screen's rules (ui.md 1.4): which bodies, hairs and sets of clothes are offered, and that any choice,
 * even one the catalogs don't have, makes a look the server's own checks accept.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCharacterCreationRulesTest, "PT.Gameplay.Appearance.Creation.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTCharacterCreationRulesTest::RunTest(const FString& Parameters)
{
	using namespace PTCreationTest;
	// Glasses ride the head: their colour row is the head region, never the top (F31 of 18/10: it dyed the jacket).
	TestEqual(TEXT("An accessory is coloured with the head"), PTCharacterCreation::RegionForSlot(EPTOutfitSlot::Accessory), EPTAppearanceRegion::Head);
	TestEqual(TEXT("A top is coloured with the body"), PTCharacterCreation::RegionForSlot(EPTOutfitSlot::Top), EPTAppearanceRegion::Body);
	UPTAppearanceCatalog* Catalog = NewObject<UPTAppearanceCatalog>();
	Catalog->SkinPalette = { FLinearColor::White, FLinearColor::Gray, FLinearColor::Black };
	Catalog->DyePalette = { FLinearColor::Red, FLinearColor::Green, FLinearColor::Blue, FLinearColor::Yellow };
	const uint8 Both[] = { 1, 2 };
	const uint8 OnlyOne[] = { 1 };
	UPTOutfitDefinition* Shirt = Outfit(10, EPTOutfitSlot::Top, Both);
	UPTOutfitDefinition* Trousers = Outfit(11, EPTOutfitSlot::Bottom, Both);
	UPTOutfitDefinition* Coat = Outfit(12, EPTOutfitSlot::Top, OnlyOne);
	UPTOutfitDefinition* Paid = Outfit(13, EPTOutfitSlot::Top, Both, false);
	UPTOutfitDefinition* Hat = Outfit(14, EPTOutfitSlot::Hat, Both);
	UPTOutfitDefinition* Unoffered = Outfit(15, EPTOutfitSlot::Accessory, Both);
	Catalog->Outfits = { Shirt, Trousers, Coat, Paid, Hat, Unoffered };
	for (const uint8 BodyId : { 1, 2, 3 })
	{
		FPTBodyEntry Body;
		Body.BodyId = BodyId;
		Body.Mesh = Mesh(TEXT("Body"));
		Body.StarterOutfits = { Shirt, Trousers };
		Body.DefaultParts = { 0, static_cast<uint8>(BodyId == 1 ? 5 : 0) };
		Catalog->Bodies.Add(Body);
	}
	UPTBodyPartCatalog* Parts = NewObject<UPTBodyPartCatalog>();
	Parts->HairPalette = { FLinearColor::Black, FLinearColor::Red };
	Parts->EyePalette = { FLinearColor::Blue };
	const auto AddHair = [Parts](uint8 Id, uint8 BodyId)
	{
		FPTBodyPartEntry Hair;
		Hair.Type = EPTBodyPart::Hair;
		Hair.PartId = Id;
		Hair.BodyId = BodyId;
		Hair.NameKey = TEXT("TestHair");
		Hair.RigidMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cone.Cone")));
		Hair.Bone = TEXT("head");
		Parts->Parts.Add(Hair);
	};
	AddHair(5, 1);
	AddHair(6, 2);
	AddHair(7, 0);

	TestEqual(TEXT("With no list every body is offered"), PTCharacterCreation::Bodies(*Catalog).Num(), 3);
	Catalog->CreationBodies = { 2, 1, 9 };
	const TArray<uint8> Bodies = PTCharacterCreation::Bodies(*Catalog);
	TestTrue(TEXT("The list's bodies that exist, in its order"), Bodies.Num() == 2 && Bodies[0] == 2 && Bodies[1] == 1);

	const TArray<uint8> Hairs = PTCharacterCreation::HairParts(Parts, 1);
	TestTrue(TEXT("Hairs of the body, hairs of any body, then none"), Hairs.Num() == 3 && Hairs[0] == 5 && Hairs[1] == 7 && Hairs[2] == 0);
	TestTrue(TEXT("With no part catalog only \"no hair\""), PTCharacterCreation::HairParts(nullptr, 1) == TArray<uint8>({ 0 }));

	FPTStarterPreset WithCoat;
	WithCoat.NameKey = TEXT("Coat");
	WithCoat.Outfits = { Coat, Trousers };
	WithCoat.Dye[1] = 2;
	FPTStarterPreset WithPaid;
	WithPaid.Outfits = { Paid };
	FPTStarterPreset Plain;
	Plain.Outfits = { Shirt, Trousers };
	Plain.Dye[1] = 3;
	FPTStarterPreset WithHat;
	WithHat.Outfits = { Hat, Trousers };
	WithHat.Dye[0] = 1;
	Catalog->StarterPresets = { WithCoat, WithPaid, Plain, WithHat };
	const TArray<FPTCreationSlot> Slots = PTCharacterCreation::Slots(*Catalog, 1);
	TestTrue(TEXT("Each represented slot is offered in enum order"), Slots.Num() == 3 && Slots[0].Slot == EPTOutfitSlot::Hat
		&& Slots[1].Slot == EPTOutfitSlot::Top && Slots[2].Slot == EPTOutfitSlot::Bottom);
	TestTrue(TEXT("Every preset piece appears once, in catalog order, and an empty preset adds none"),
		Slots[0].OutfitIds == TArray<uint16>({ 0, 14 }) && Slots[1].OutfitIds == TArray<uint16>({ 0, 10, 12 })
		&& Slots[2].OutfitIds == TArray<uint16>({ 11 }));
	TestFalse(TEXT("A non-starter preset never offers its piece"), Slots[1].OutfitIds.Contains(13));
	{
		const TArray<uint8> Shown = PTCharacterCreation::ShownColours(*Catalog, EPTAppearanceRegion::Body);
		TestTrue(TEXT("The screen shows at most two rows of colours"), Shown.Num() <= PTCharacterCreation::ShownColourCount);
		TestTrue(TEXT("The default colour comes first"), Shown.Num() > 0 && Shown[0] == Catalog->DefaultDye[static_cast<int32>(EPTAppearanceRegion::Body)]);
		for (const uint8 Colour : Shown)
		{
			TestTrue(TEXT("A shown colour is one a new character may have"), PTCharacterCreation::Colours(*Catalog, EPTAppearanceRegion::Body).Contains(Colour));
		}
	}
	TestTrue(TEXT("Every dye palette entry is offered in order"), PTCharacterCreation::Colours(*Catalog, EPTAppearanceRegion::Body) == TArray<uint8>({ 0, 1, 2, 3 }));

	FPTCreationChoice Choice = PTCharacterCreation::DefaultChoice(*Catalog, Parts, 1);
	TestTrue(TEXT("The default choice is the body's own hair"), Choice.BodyId == 1 && Choice.HairPart == 5);
	TestTrue(TEXT("The default uses each slot's first piece and the catalog dyes"), Choice.Outfits[1] == 0 && Choice.Outfits[2] == 0
		&& Choice.Outfits[3] == 11 && Choice.Dye[1] == Catalog->DefaultDye[1]);
	const FPTAppearance DefaultLook = PTCharacterCreation::MakeAppearance(*Catalog, Parts, Choice);
	FString Reason;
	TestTrue(TEXT("The default choice makes a valid creation look"), PTAppearance::Validate(DefaultLook, *Catalog, Reason)
		&& PTBodyParts::Validate(DefaultLook, Parts, Reason) && PTCharacterCreation::IsCreationLook(*Catalog, Parts, DefaultLook));
	TestEqual(TEXT("A body with no default hair starts on the first one offered"), PTCharacterCreation::DefaultChoice(*Catalog, Parts, 2).HairPart, static_cast<uint8>(6));

	Choice.SkinTone = 2;
	Choice.HairColor = 1;
	Choice.HairPart = 7;
	Choice.Outfits[static_cast<int32>(EPTOutfitSlot::Top)] = 12;
	Choice.Outfits[static_cast<int32>(EPTOutfitSlot::Bottom)] = 11;
	Choice.Dye[static_cast<int32>(EPTAppearanceRegion::Body)] = 2;
	FPTAppearance Look = PTCharacterCreation::MakeAppearance(*Catalog, Parts, Choice);
	TestTrue(TEXT("A choice makes that look"), Look.BodyId == 1 && Look.SkinTone == 2 && Look.HairColor == 1 && Look.Parts[1] == 7 && Look.IsWearing(12) && Look.IsWearing(11)
		&& !Look.IsWearing(10) && Look.Dye[1] == 2);
	TestTrue(TEXT("...that the server's checks accept"), PTAppearance::Validate(Look, *Catalog, Reason) && PTBodyParts::Validate(Look, Parts, Reason));
	TestTrue(TEXT("...and is recognised as a creation look"), PTCharacterCreation::IsCreationLook(*Catalog, Parts, Look));

	const int32 Combinations = 1 << Slots.Num();
	for (int32 Combination = 0; Combination < Combinations; ++Combination)
	{
		FPTCreationChoice Edge = PTCharacterCreation::DefaultChoice(*Catalog, Parts, 1);
		for (int32 SlotIndex = 0; SlotIndex < Slots.Num(); ++SlotIndex)
		{
			const FPTCreationSlot& Slot = Slots[SlotIndex];
			Edge.Outfits[static_cast<int32>(Slot.Slot)] = (Combination & (1 << SlotIndex)) != 0 ? Slot.OutfitIds.Last() : Slot.OutfitIds[0];
		}
		const FPTAppearance EdgeLook = PTCharacterCreation::MakeAppearance(*Catalog, Parts, Edge);
		TestTrue(*FString::Printf(TEXT("First/last combination %d is valid and belongs to creation"), Combination),
			PTAppearance::Validate(EdgeLook, *Catalog, Reason) && PTCharacterCreation::IsCreationLook(*Catalog, Parts, EdgeLook));
	}
	FPTAppearance Refused = Look;
	FMemory::Memzero(Refused.Worn, sizeof(Refused.Worn));
	PTAppearance::Wear(Refused, *Unoffered, *Catalog);
	TestFalse(TEXT("A registered starter outfit absent from every preset is not a creation look"), PTCharacterCreation::IsCreationLook(*Catalog, Parts, Refused));

	for (const FPTStarterPreset& Preset : Catalog->StarterPresets)
	{
		bool bFits = !Preset.Outfits.IsEmpty();
		FPTAppearance OldLook = Catalog->MakeStarterAppearance(1);
		FMemory::Memzero(OldLook.Worn, sizeof(OldLook.Worn));
		for (const UPTOutfitDefinition* Outfit : Preset.Outfits)
		{
			bFits = bFits && Outfit && Outfit->bStarter && Outfit->SupportsBody(1) && PTAppearance::Wear(OldLook, *Outfit, *Catalog);
		}
		FMemory::Memcpy(OldLook.Dye, Preset.Dye, sizeof(OldLook.Dye));
		if (bFits)
		{
			TestTrue(TEXT("Every old preset look remains a creation look"), PTCharacterCreation::IsCreationLook(*Catalog, Parts, OldLook));
		}
	}

	// What the catalogs don't have never reaches the look.
	Choice.SkinTone = 200;
	Choice.HairColor = 200;
	Choice.HairPart = 6; // made for the other body
	Choice.Outfits[static_cast<int32>(EPTOutfitSlot::Top)] = 999;
	Look = PTCharacterCreation::MakeAppearance(*Catalog, Parts, Choice);
	TestTrue(TEXT("An unknown choice keeps offered defaults"), Look.SkinTone == Catalog->DefaultSkinTone && Look.HairColor == 0 && Look.Parts[1] == 5 && !Look.IsWearing(999));
	TestTrue(TEXT("...and is still a valid look"), PTAppearance::Validate(Look, *Catalog, Reason) && PTBodyParts::Validate(Look, Parts, Reason));
	Choice.BodyId = 99;
	TestEqual(TEXT("A body that doesn't exist makes no look"), PTCharacterCreation::MakeAppearance(*Catalog, Parts, Choice).BodyId, static_cast<uint8>(0));

	// An NPC's look (dialogo.md): its own clothes and colours, paid outfits allowed (an NPC owns nothing), and no
	// figure at all when the data can't be worn as written.
	FPTNpcLook Npc;
	Npc.Key = TEXT("Guard");
	Npc.BodyId = 2;
	Npc.SkinTone = 1;
	Npc.HairPart = 6;
	Npc.HairColor = 1;
	Npc.Outfits = { Paid, Trousers };
	Npc.Dye[1] = 3;
	Catalog->NpcLooks = { Npc };
	TestNotNull(TEXT("An NPC's look is found by its key"), Catalog->FindNpcLook(TEXT("Guard")));
	TestNull(TEXT("An NPC with no entry has no look"), Catalog->FindNpcLook(TEXT("Nobody")));
	TestNull(TEXT("No key, no look"), Catalog->FindNpcLook(NAME_None));
	FPTAppearance Dressed = PTCharacterCreation::MakeNpcAppearance(*Catalog, Parts, Npc);
	TestTrue(TEXT("The NPC wears what its data says"), Dressed.BodyId == 2 && Dressed.SkinTone == 1 && Dressed.HairColor == 1 && Dressed.Parts[1] == 6
		&& Dressed.IsWearing(13) && Dressed.IsWearing(11) && !Dressed.IsWearing(10) && Dressed.Dye[1] == 3);
	Npc.Outfits = { Coat }; // made for body 1 only
	TestEqual(TEXT("Clothes not made for the body: no figure"), PTCharacterCreation::MakeNpcAppearance(*Catalog, Parts, Npc).BodyId, static_cast<uint8>(0));
	Npc.Outfits.Reset();
	Npc.HairPart = 5; // made for body 1
	TestEqual(TEXT("A hair not made for the body: no figure"), PTCharacterCreation::MakeNpcAppearance(*Catalog, Parts, Npc).BodyId, static_cast<uint8>(0));
	Npc.HairPart = 0;
	Dressed = PTCharacterCreation::MakeNpcAppearance(*Catalog, Parts, Npc);
	TestTrue(TEXT("With no clothes named the NPC wears the body's starter clothes"), Dressed.BodyId == 2 && Dressed.IsWearing(10) && Dressed.IsWearing(11));
	Npc.BodyId = 99;
	TestEqual(TEXT("A body that doesn't exist: no figure"), PTCharacterCreation::MakeNpcAppearance(*Catalog, Parts, Npc).BodyId, static_cast<uint8>(0));

	// How a figure turns (cosmetic): to a visitor within reach, never past its limit, else its own glance.
	const FVector Here(0.0, 0.0, 0.0);
	const FVector Ahead(200.0, 0.0, 0.0);
	const FVector Left(0.0, -200.0, 0.0);
	const FVector Behind(-200.0, 0.0, 0.0);
	const FVector Far(2000.0, 0.0, 0.0);
	TestEqual(TEXT("A visitor straight ahead: no turn"), APTNpcActor::WantedYaw(Here, 0.f, &Ahead, 450.f, 70.f, 20.f), 0.f);
	TestEqual(TEXT("A visitor at the side: turned to them"), APTNpcActor::WantedYaw(Here, 0.f, &Left, 450.f, 120.f, 20.f), -90.f);
	TestEqual(TEXT("A visitor behind: only as far as the neck goes"), FMath::Abs(APTNpcActor::WantedYaw(Here, 0.f, &Behind, 450.f, 70.f, 20.f)), 70.f);
	TestEqual(TEXT("A visitor far away: the glance"), APTNpcActor::WantedYaw(Here, 0.f, &Far, 450.f, 70.f, 20.f), 20.f);
	TestEqual(TEXT("Nobody: the glance"), APTNpcActor::WantedYaw(Here, 0.f, nullptr, 450.f, 70.f, -25.f), -25.f);
	TestEqual(TEXT("The NPC's own facing counts"), APTNpcActor::WantedYaw(Here, 90.f, &Ahead, 450.f, 120.f, 0.f), -90.f);
	return true;
}

/**
 * The catalogs this machine really uses (the project's own, or the local character pack's when it is active): every
 * body the creation screen offers, with every hair and every set of clothes, makes a look that a PLAYER may ask for
 * (valid ids, starter clothes only), and that look survives the trip the backend gives it (JSON out, JSON in).
 * Run with -PTModularCatalog to check the local pack's catalog.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCharacterCreationCatalogTest, "PT.Gameplay.Appearance.Creation.Catalog",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTCharacterCreationCatalogTest::RunTest(const FString& Parameters)
{
	const UPTAppearanceSettings* Settings = GetDefault<UPTAppearanceSettings>();
	const UPTAppearanceCatalog* Catalog = Settings->GetCatalog();
	const UPTBodyPartCatalog* Parts = Settings->GetBodyParts();
	if (!TestNotNull(TEXT("The appearance catalog loads"), Catalog))
	{
		return false;
	}
	AddInfo(FString::Printf(TEXT("Catalog in use: %s (local pack %s)"), *Catalog->GetPathName(), UPTAppearanceSettings::IsLocalCatalogActive() ? TEXT("active") : TEXT("not active")));
	const TArray<uint8> Bodies = PTCharacterCreation::Bodies(*Catalog);
	TestTrue(TEXT("The creation screen has a body to offer"), Bodies.Num() > 0);
	int32 Looks = 0;
	for (const uint8 BodyId : Bodies)
	{
		const TArray<FPTCreationSlot> Slots = PTCharacterCreation::Slots(*Catalog, BodyId);
		const int32 Combinations = 1 << Slots.Num();
		for (const uint8 Hair : PTCharacterCreation::HairParts(Parts, BodyId))
		{
			for (int32 Combination = 0; Combination < Combinations; ++Combination)
			{
				FPTCreationChoice Choice = PTCharacterCreation::DefaultChoice(*Catalog, Parts, BodyId);
				Choice.HairPart = Hair;
				for (int32 SlotIndex = 0; SlotIndex < Slots.Num(); ++SlotIndex)
				{
					const FPTCreationSlot& Slot = Slots[SlotIndex];
					Choice.Outfits[static_cast<int32>(Slot.Slot)] = (Combination & (1 << SlotIndex)) != 0 ? Slot.OutfitIds.Last() : Slot.OutfitIds[0];
				}
				const FPTAppearance Look = PTCharacterCreation::MakeAppearance(*Catalog, Parts, Choice);
				FString Reason;
				const bool bParts = PTBodyParts::Validate(Look, Parts, Reason);
				const bool bAllowed = bParts && PTAppearance::CheckRequest(Look, *Catalog, EPTAppearanceChangeSource::Player, nullptr, Reason) == EPTAppearanceResult::Applied;
				TestTrue(*FString::Printf(TEXT("Body %d hair %d combination %d is a creation look a player may ask for (%s)"), BodyId, Hair, Combination, *Reason),
					bAllowed && Look.BodyId == BodyId && PTCharacterCreation::IsCreationLook(*Catalog, Parts, Look));

				FPTAppearance Back;
				const TSharedPtr<FJsonObject> Json = FJsonObjectConverter::UStructToJsonObject(Look);
				TestTrue(*FString::Printf(TEXT("Body %d hair %d combination %d survives the backend's JSON"), BodyId, Hair, Combination),
					Json.IsValid() && FJsonObjectConverter::JsonObjectToUStruct(Json.ToSharedRef(), &Back) && Back == Look);
				++Looks;
			}
		}
		for (const FPTStarterPreset& Preset : Catalog->StarterPresets)
		{
			bool bFits = !Preset.Outfits.IsEmpty();
			FPTAppearance OldLook = Catalog->MakeStarterAppearance(BodyId);
			FMemory::Memzero(OldLook.Worn, sizeof(OldLook.Worn));
			for (const UPTOutfitDefinition* Outfit : Preset.Outfits)
			{
				bFits = bFits && Outfit && Outfit->bStarter && Outfit->SupportsBody(BodyId) && PTAppearance::Wear(OldLook, *Outfit, *Catalog);
			}
			FMemory::Memcpy(OldLook.Dye, Preset.Dye, sizeof(OldLook.Dye));
			if (bFits)
			{
				TestTrue(*FString::Printf(TEXT("Body %d keeps accepting an old preset look"), BodyId), PTCharacterCreation::IsCreationLook(*Catalog, Parts, OldLook));
			}
		}
	}
	// Every NPC look of this catalog can be worn as written (else that NPC would silently keep its shapes).
	for (const FPTNpcLook& Npc : Catalog->NpcLooks)
	{
		TestTrue(*FString::Printf(TEXT("The NPC look \"%s\" can be worn"), *Npc.Key.ToString()), PTCharacterCreation::MakeNpcAppearance(*Catalog, Parts, Npc).BodyId == Npc.BodyId && Npc.BodyId != 0);
	}
	AddInfo(FString::Printf(TEXT("%d bodies, %d looks, %d NPC looks checked"), Bodies.Num(), Looks, Catalog->NpcLooks.Num()));
	return true;
}

/** F13, F14 of 18/10: the old body pick screen never shows under the account screens (it took the keyboard). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTBodySelectUnderAccountTest, "PT.Gameplay.Appearance.Creation.NoPickUnderAccount",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTBodySelectUnderAccountTest::RunTest(const FString& Parameters)
{
	using C = APTPlayerController;
	TestTrue(TEXT("In the game, a body not chosen: the pick screen"), C::WantsBodySelectScreen(true, false, true, false));
	TestFalse(TEXT("The login, characters or creation open: never"), C::WantsBodySelectScreen(true, false, true, true));
	TestFalse(TEXT("Chosen: never"), C::WantsBodySelectScreen(true, true, true, false));
	TestFalse(TEXT("No record yet: never"), C::WantsBodySelectScreen(false, false, true, false));
	return true;
}

#endif
