// Copyright TamerOnline. All Rights Reserved.
#include "Appearance/PTBodyParts.h"
#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTAppearanceRules.h"
#include "Engine/SkeletalMesh.h"
#include "Appearance/PTAppearanceSettings.h"
#include "Framework/PTPersistence.h"
#include "Misc/AutomationTest.h"
#include "Engine/StaticMesh.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace PTPartsTest
{
    constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
    UPTBodyPartCatalog* Catalog()
    {
        UPTBodyPartCatalog* Result = NewObject<UPTBodyPartCatalog>();
        Result->HairPalette = {FLinearColor::Black, FLinearColor::Red};
        Result->EyePalette = {FLinearColor::Blue};
        FPTBodyPartEntry Part;
        Part.Type = EPTBodyPart::Hair;
        Part.PartId = 1;
        Part.NameKey = TEXT("TestHair");
        Part.BodyId = 1;
        Part.RigidMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cone.Cone")));
        Part.Bone = TEXT("head");
        Result->Parts.Add(Part);
        return Result;
    }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTBodyPartsRulesTest, "PT.Gameplay.Appearance.BodyParts.Rules", PTPartsTest::Flags)
bool FPTBodyPartsRulesTest::RunTest(const FString& Parameters)
{
    UPTBodyPartCatalog* Catalog = PTPartsTest::Catalog();
    FPTAppearance Appearance;
    Appearance.BodyId = 1;
    Appearance.Parts[static_cast<int32>(EPTBodyPart::Hair)] = 1;
    FString Reason;
    TestTrue(TEXT("A known part fits its body"), PTBodyParts::Validate(Appearance, Catalog, Reason));
    Appearance.Parts[1] = 255;
    TestFalse(TEXT("Unknown stable part ids are rejected"), PTBodyParts::Validate(Appearance, Catalog, Reason));
    Appearance.Parts[1] = 1;
    Appearance.BodyId = 2;
    TestFalse(TEXT("Another body cannot wear a body-specific part"), PTBodyParts::Validate(Appearance, Catalog, Reason));
    Appearance.BodyId = 1;
    Appearance.HairColor = 2;
    TestFalse(TEXT("A colour outside the palette is refused"), PTBodyParts::Validate(Appearance, Catalog, Reason));
    Appearance.HairColor = 1;
    TestTrue(TEXT("Brows share the hair colour"), PTBodyParts::TintOf(EPTBodyPart::Brows, Appearance, Catalog) == FLinearColor::Red);
    TestFalse(TEXT("A missing catalog refuses a part"), PTBodyParts::Validate(Appearance, nullptr, Reason));
    Appearance.Parts[static_cast<int32>(EPTBodyPart::Hair)] = 0;
    Appearance.HairColor = 0;
    TestTrue(TEXT("An old default appearance works without a catalog"), PTBodyParts::Validate(Appearance, nullptr, Reason));
    Appearance.Sliders[1] = 129;
    TestFalse(TEXT("An unimplemented slider cannot be applied"), PTBodyParts::Validate(Appearance, nullptr, Reason));
    Appearance.Sliders[1] = 128;
    Appearance.Sliders[2] = 0;
    TestFalse(TEXT("The other reserved slider must also remain neutral"), PTBodyParts::Validate(Appearance, nullptr, Reason));
    Appearance.Sliders[2] = 128;
    TestEqual(TEXT("Neutral height remains unchanged"), PTBodyParts::HeightScale(128), 1.f);
    TestEqual(TEXT("Minimum height"), PTBodyParts::HeightScale(0), 0.92f);
    TestEqual(TEXT("Maximum height"), PTBodyParts::HeightScale(255), 1.08f);
    TestTrue(TEXT("Valid catalog has no problems"), Catalog->ValidateData().IsEmpty());
    TestTrue(TEXT("The part tint is outside the skin colour"), PTBodyParts::TintIndex >= PTAppearance::SkinIndex + 4);
    const FPTBodyPartEntry OriginalPart = Catalog->Parts[0];
    Catalog->Parts[0].Mesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Test/Body.Body")));
    TestFalse(TEXT("A part can't be skinned and rigid at once"), Catalog->ValidateData().IsEmpty());
    Catalog->Parts[0] = OriginalPart;
    Catalog->Parts[0].Offset.SetScale3D(FVector(-1.f, 1.f, 1.f));
    TestFalse(TEXT("A negative scale is refused"), Catalog->ValidateData().IsEmpty());
    Catalog->Parts[0] = OriginalPart;
    Catalog->HairPalette[0].R = 2.f;
    TestFalse(TEXT("A colour above 1 is refused"), Catalog->ValidateData().IsEmpty());
    Catalog->HairPalette[0] = FLinearColor::Black;
    UPTAppearanceCatalog* Bodies = NewObject<UPTAppearanceCatalog>();
    Appearance.Parts[1] = 1;
    FPTAppearance Swapped = PTAppearance::WithBody(Appearance, 2, *Bodies, Catalog);
    TestEqual(TEXT("A body switch drops the part made for the old body"), Swapped.Parts[1], static_cast<uint8>(0));
    Catalog->Parts[0].BodyId = 0;
    Swapped = PTAppearance::WithBody(Appearance, 2, *Bodies, Catalog);
    TestEqual(TEXT("A body switch keeps a part made for any body"), Swapped.Parts[1], static_cast<uint8>(1));
    Swapped = PTAppearance::WithBody(Appearance, 2, *Bodies);
    TestEqual(TEXT("With no part catalog a body switch keeps no part"), Swapped.Parts[1], static_cast<uint8>(0));
    Catalog->Parts[0] = OriginalPart;
    const FPTBodyPartEntry Duplicate = Catalog->Parts[0];
    Catalog->Parts.Add(Duplicate);
    TestFalse(TEXT("Duplicate stable ids are refused"), Catalog->ValidateData().IsEmpty());
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTBodyPartsAssetsTest, "PT.Gameplay.Appearance.BodyParts.Assets", PTPartsTest::Flags)
bool FPTBodyPartsAssetsTest::RunTest(const FString& Parameters)
{
    const UPTBodyPartCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetBodyParts();
    if (!TestNotNull(TEXT("Configured body part catalog loads"), Catalog)) { return false; }
    TestTrue(TEXT("Imported catalog validates"), Catalog->ValidateData().IsEmpty());
    if (UPTAppearanceSettings::IsLocalCatalogActive())
    {
        // The local character pack's catalog leaves the project's test hair out (it is not a hair of its bodies).
        AddInfo(TEXT("The local pack's part catalog is in use: the project's own test entry is not looked for"));
        return true;
    }
    const FPTBodyPartEntry* Hair = Catalog->FindPart(EPTBodyPart::Hair, 1);
    if (!TestNotNull(TEXT("Own test hair entry is imported"), Hair)) { return false; }
    TestNotNull(TEXT("Own cone resolves"), Hair->RigidMesh.LoadSynchronous());
    TestNotNull(TEXT("Shared tint material resolves"), Hair->Material.LoadSynchronous());
    TestEqual(TEXT("Attachment is the head bone"), Hair->Bone, FName(TEXT("head")));
    TestTrue(TEXT("CSV pitch is pitch, not roll"), Hair->Offset.Rotator().Equals(FRotator(-90.f, 0.f, 0.f), 0.01f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTBodyPartsSaveTest, "PT.Gameplay.Appearance.BodyParts.Save", PTPartsTest::Flags)
bool FPTBodyPartsSaveTest::RunTest(const FString& Parameters)
{
    FPTCharacterSnapshot Snapshot;
    Snapshot.bHasAppearance = true;
    Snapshot.Appearance.BodyId = 1;
    Snapshot.Appearance.Parts[1] = 1;
    Snapshot.Appearance.HairColor = 3;
    Snapshot.Appearance.EyeColor = 2;
    Snapshot.Appearance.Sliders[0] = 200;
    const FString Json = PTCharacterSnapshot::ToSaveJson(Snapshot).LeftChop(1)
        + TEXT(",\"id\":\"00000000-0000-0000-0000-000000000001\",\"name\":\"Parts Test\",\"version\":0,\"staff_role\":0}");
    FPTCharacterSnapshot Loaded;
    TestTrue(TEXT("The stored appearance can be read"), PTCharacterSnapshot::FromLoadJson(Json, Loaded));
    TestTrue(TEXT("Parts, colour indices and sliders survive save/load"), Loaded.bHasAppearance && Loaded.Appearance == Snapshot.Appearance);
    const FString Old = TEXT("{\"id\":\"00000000-0000-0000-0000-000000000001\",\"name\":\"Old Test\",\"version\":0,\"staff_role\":0,\"trainer_level\":1,\"money\":0,\"region\":\"\",\"appearance\":{\"BodyId\":1}}");
    FPTCharacterSnapshot OldLoaded;
    TestTrue(TEXT("Old saves without parts keep loading"), PTCharacterSnapshot::FromLoadJson(Old, OldLoaded));
    TestEqual(TEXT("Old saves keep a neutral height"), OldLoaded.Appearance.Sliders[0], static_cast<uint8>(128));
    TestEqual(TEXT("Old saves have no extra hair"), OldLoaded.Appearance.Parts[1], static_cast<uint8>(0));
    return true;
}
#endif
