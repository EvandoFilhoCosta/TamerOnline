// Copyright TamerOnline. All Rights Reserved.

#include "Hud/PTOptionsWidget.h"
#include "Localization/PTLocalization.h"
#include "PTOptionsSubsystem.h"
#include "PTUI.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTOptionsRulesTest, "PT.UI.Options.Rules", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPTOptionsRulesTest::RunTest(const FString& Parameters)
{
	FPTOptions Outside;
	Outside.QualityPreset = 99;
	Outside.MasterVolume = -1.f;
	Outside.MusicVolume = 2.f;
	Outside.EffectsVolume = 1.5f;
	Outside.Culture = TEXT("unknown");
	Outside.UiScale = 7.f;
	const FPTOptions Clamped = UPTOptionsSubsystem::ClampOptions(Outside);
	TestEqual(TEXT("Preset clamps"), Clamped.QualityPreset, 3);
	TestEqual(TEXT("Master clamps"), Clamped.MasterVolume, 0.f);
	TestEqual(TEXT("Music clamps"), Clamped.MusicVolume, 1.f);
	TestEqual(TEXT("Effects clamp"), Clamped.EffectsVolume, 1.f);
	TestEqual(TEXT("Unknown culture becomes the default"), Clamped.Culture, GetDefault<UPTLanguageSettings>()->DefaultCulture);
	TestEqual(TEXT("UI scale clamps"), Clamped.UiScale, 1.3f);
	TestEqual(TEXT("A value steps up by one tenth"), UPTOptionsSubsystem::StepValue(0.5f, 1), 0.6f);
	TestEqual(TEXT("A value cannot step below zero"), UPTOptionsSubsystem::StepValue(0.f, -1), 0.f);
	TestEqual(TEXT("Preset stops at Epic"), UPTOptionsSubsystem::NextPreset(3, 1), 3);
	TestEqual(TEXT("The next culture follows the configured list"), UPTOptionsSubsystem::NextCulture(TEXT("pt-BR")), FString(TEXT("en")));
	TestEqual(TEXT("The row walk stops at the first row"), UPTOptionsWidget::MoveRow(0, -1), 0);
	TestEqual(TEXT("The row walk stops at the last row"), UPTOptionsWidget::MoveRow(6, 1), 6);

	const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(PTUIStringTables::UI);
	if (!TestTrue(TEXT("The UI String Table is registered"), Table.IsValid()))
	{
		return false;
	}
	const TCHAR* const Keys[] = { TEXT("Options.Title"), TEXT("Options.Quality"), TEXT("Options.Quality.Low"), TEXT("Options.Quality.Medium"),
		TEXT("Options.Quality.High"), TEXT("Options.Quality.Epic"), TEXT("Options.MasterVolume"), TEXT("Options.MusicVolume"),
		TEXT("Options.EffectsVolume"), TEXT("Options.Language"), TEXT("Options.Language.Portuguese"), TEXT("Options.Language.English"),
		TEXT("Options.UiScale"), TEXT("Options.CameraShake"), TEXT("Options.On"), TEXT("Options.Off"), TEXT("Options.Apply"), TEXT("Options.Close") };
	for (const TCHAR* Key : Keys)
	{
		TestTrue(*FString::Printf(TEXT("%s has a text"), Key), Table->FindEntry(FTextKey(Key)).IsValid());
	}
	return true;
}

#endif
