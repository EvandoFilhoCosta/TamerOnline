// Copyright TamerOnline. All Rights Reserved.

#include "Hud/PTMapWidget.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMapTest, "PT.UI.Map.Picture",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTMapTest::RunTest(const FString& Parameters)
{
	FPTMapPicture Picture;
	Picture.Center = FVector2D(1000.0, 0.0);
	Picture.Size = FVector2D(4000.0, 2000.0);
	TestTrue(TEXT("The center is the picture's middle"), UPTMapSettings::WorldToPicture(Picture, FVector2D(1000.0, 0.0)).Equals(FVector2D(0.5, 0.5)));
	TestTrue(TEXT("Ahead (+X) is up the picture"), UPTMapSettings::WorldToPicture(Picture, FVector2D(3000.0, 0.0)).Equals(FVector2D(0.5, 0.0)));
	TestTrue(TEXT("+Y is to the right"), UPTMapSettings::WorldToPicture(Picture, FVector2D(1000.0, 1000.0)).Equals(FVector2D(1.0, 0.5)));

	// The game's own maps have their pictures.
	const UPTMapSettings* Settings = GetDefault<UPTMapSettings>();
	for (const TCHAR* Map : { TEXT("L_Starter"), TEXT("L_Dev") })
	{
		const FPTMapPicture* Entry = Settings->Find(Map);
		TestTrue(*FString::Printf(TEXT("%s has a picture"), Map), Entry && !Entry->Picture.IsNull() && Entry->Size.X > 0.0 && Entry->Size.Y > 0.0);
	}
	return true;
}

#endif
