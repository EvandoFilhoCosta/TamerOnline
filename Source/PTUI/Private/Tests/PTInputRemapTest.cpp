// Copyright TamerOnline. All Rights Reserved.

#include "PTInputRemap.h"
#include "PTOptionsSubsystem.h"
#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTInputRemapTest, "PT.UI.Input.Remap", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPTInputRemapTest::RunTest(const FString& Parameters)
{
	TMap<FName, FKey> Keys = { { TEXT("One"), EKeys::One }, { TEXT("Two"), EKeys::Two },
		{ TEXT("W"), EKeys::W }, { TEXT("E"), EKeys::E }, { TEXT("RightMouseButton"), EKeys::RightMouseButton },
		{ TEXT("MouseWheelAxis"), EKeys::MouseWheelAxis }, { TEXT("Escape"), EKeys::Escape } };
	TestTrue(TEXT("A free key is accepted"), PTInputRemap::Assign(Keys, TEXT("One"), EKeys::F9));
	TestEqual(TEXT("The requested binding changes"), Keys.FindChecked(TEXT("One")), EKeys::F9);
	TestTrue(TEXT("A conflict swaps"), PTInputRemap::Assign(Keys, TEXT("Two"), EKeys::F9));
	TestEqual(TEXT("The other binding gets the old key"), Keys.FindChecked(TEXT("One")), EKeys::Two);
	TestEqual(TEXT("The requested binding owns the used key"), Keys.FindChecked(TEXT("Two")), EKeys::F9);
	TestTrue(TEXT("Same-key assignment is harmless"), PTInputRemap::Assign(Keys, TEXT("Two"), EKeys::F9));
	TestTrue(TEXT("Mouse buttons swap with keyboard keys"), PTInputRemap::Assign(Keys, TEXT("W"), EKeys::RightMouseButton));
	TestEqual(TEXT("Mouse binding retains the displaced movement key"), Keys.FindChecked(TEXT("RightMouseButton")), EKeys::W);
	TestTrue(TEXT("Wheel can be assigned"), PTInputRemap::Assign(Keys, TEXT("E"), EKeys::MouseWheelAxis));
	const TMap<FName, FKey> Before = Keys;
	TestFalse(TEXT("Missing binding is refused"), PTInputRemap::Assign(Keys, TEXT("Missing"), EKeys::L));
	TestFalse(TEXT("Escape is reserved"), PTInputRemap::Assign(Keys, TEXT("One"), EKeys::Escape));
	TestFalse(TEXT("Menu cannot be changed"), PTInputRemap::Assign(Keys, TEXT("Escape"), EKeys::L));
	TestFalse(TEXT("Gamepad is ignored"), PTInputRemap::Assign(Keys, TEXT("One"), EKeys::Gamepad_FaceButton_Bottom));
	TestFalse(TEXT("Touch is refused"), PTInputRemap::Assign(Keys, TEXT("One"), EKeys::TouchKeys[0]));
	TestFalse(TEXT("Pointer axes are refused"), PTInputRemap::Assign(Keys, TEXT("One"), EKeys::MouseX));
	TestFalse(TEXT("Invalid key is refused"), PTInputRemap::Assign(Keys, TEXT("One"), FKey()));
	TestFalse(TEXT("AnyKey cannot be bound"), PTInputRemap::Assign(Keys, TEXT("One"), EKeys::AnyKey));
	TestTrue(TEXT("Refusals leave all bindings unchanged"), Keys.OrderIndependentCompareEqual(Before));

	// Exercise the same config property used by the options subsystem, in an isolated file.
	const FString File = FPaths::ProjectSavedDir() / TEXT("Tests/InputRemap.ini");
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
	UGameInstance* Game = NewObject<UGameInstance>();
	UPTOptionsSubsystem* Writer = NewObject<UPTOptionsSubsystem>(Game);
	Writer->KeyboardKeys = Keys;
	Writer->SaveConfig(CPF_Config, *File);
	UPTOptionsSubsystem* Reader = NewObject<UPTOptionsSubsystem>(Game);
	Reader->LoadConfig(nullptr, *File);
	TestTrue(TEXT("All keyboard and mouse overrides survive config reload"), Reader->KeyboardKeys.OrderIndependentCompareEqual(Keys));
	IFileManager::Get().Delete(*File);
	return true;
}

#endif

