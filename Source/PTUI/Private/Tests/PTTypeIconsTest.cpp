// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTCombatSettings.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "PTGameplayTags.h"

#if WITH_DEV_AUTOMATION_TESTS

/** The HUD shows a move's type as an icon: every one of the 18 types has one, and its asset is in the project. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTTypeIconsTest, "PT.UI.MoveBar.TypeIcons",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTTypeIconsTest::RunTest(const FString& Parameters)
{
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	const TArray<FGameplayTag>& Types = PTTags::GetAllTypeTags();
	TestEqual(TEXT("One icon per type"), Settings->TypeIcons.Num(), Types.Num());
	for (const FGameplayTag& Type : Types)
	{
		const TSoftObjectPtr<UTexture2D>* Icon = Settings->TypeIcons.Find(Type);
		if (TestNotNull(*FString::Printf(TEXT("%s has an icon"), *Type.ToString()), Icon))
		{
			TestTrue(*FString::Printf(TEXT("%s: the icon's asset exists (%s)"), *Type.ToString(), *Icon->ToString()),
				FPackageName::DoesPackageExist(Icon->ToSoftObjectPath().GetLongPackageName()));
		}
	}
	return true;
}

#endif
