// Copyright TamerOnline. All Rights Reserved.

#include "Input/PTInputConfig.h"
#include "Input/PTPressGesture.h"
#include "Touch/PTTouchControlsWidget.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputTriggers.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTInputCoverageTestPrivate
{
	const TCHAR* InputConfigPath = TEXT("/Game/TamerOnline/Input/DA_PT_InputConfig.DA_PT_InputConfig");
	const TCHAR* TouchControlsPath = TEXT("/Game/TamerOnline/UI/Touch/WBP_TouchControls.WBP_TouchControls_C");

	const TCHAR* DeviceName(EPTInputDevice Device)
	{
		switch (Device)
		{
		case EPTInputDevice::KeyboardMouse: return TEXT("keyboard+mouse");
		case EPTInputDevice::Gamepad:       return TEXT("gamepad");
		default:                            return TEXT("touch");
		}
	}

	bool IsMapped(const UInputMappingContext* Context, const UInputAction* Action)
	{
		return Context && Context->GetMappings().ContainsByPredicate([Action](const FEnhancedActionKeyMapping& Mapping)
		{
			return Mapping.Action == Action;
		});
	}
}

/**
 * CLAUDE.md "Input on every device": every action in DA_PT_InputConfig has, per device, a mapping row (keyboard+mouse,
 * gamepad), an on-screen button (touch), or a DeviceExceptions entry with a reason. Also: no key drives two different
 * actions in one context (the old R1 conflict), and no stale exception for an action that is bound after all.
 * Needs the assets from Tools/unreal/m1_create_input_assets.py and m1c13_touch_controls.py.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTInputDeviceCoverageTest, "PT.UI.Input.DeviceCoverage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPTInputDeviceCoverageTest::RunTest(const FString& Parameters)
{
	using namespace PTInputCoverageTestPrivate;
	FPTPressGesture View;
	View.Begin();
	TestTrue(TEXT("View tap requests Dex"), View.Release());
	TestFalse(TEXT("Repeated release does not request Dex again"), View.Release());
	View.Begin();
	TestTrue(TEXT("View hold requests Map"), View.Hold());
	TestFalse(TEXT("View hold cannot also request Dex"), View.Release());
	View.Begin();
	View.Cancel();
	TestFalse(TEXT("Canceled View does not open another screen"), View.Release());
	TestFalse(TEXT("Canceled timer does not open Map"), View.Hold());

	const UPTInputConfig* Config = LoadObject<UPTInputConfig>(nullptr, InputConfigPath);
	UClass* TouchClass = LoadClass<UPTTouchControlsWidget>(nullptr, TouchControlsPath);
	if (!TestNotNull(TEXT("DA_PT_InputConfig loads"), Config) || !TestNotNull(TEXT("WBP_TouchControls loads"), TouchClass))
	{
		return false;
	}
	const UPTTouchControlsWidget* Touch = GetDefault<UPTTouchControlsWidget>(TouchClass);
	TestNotNull(TEXT("Keyboard+mouse context is set"), Config->KeyboardMouseContext.Get());
	TestNotNull(TEXT("Gamepad context is set"), Config->GamepadContext.Get());

	const TArray<const UInputAction*> Actions = Config->GetAllActions();
	TestTrue(TEXT("The config lists actions"), Actions.Num() > 0);

	for (const UInputAction* Action : Actions)
	{
		const bool bBound[] = {
			IsMapped(Config->KeyboardMouseContext, Action),
			IsMapped(Config->GamepadContext, Action),
			Touch->GetButtonSpecs().ContainsByPredicate([Action](const FPTTouchButtonSpec& Spec) { return Spec.Action == Action; }),
		};
		for (const EPTInputDevice Device : { EPTInputDevice::KeyboardMouse, EPTInputDevice::Gamepad, EPTInputDevice::Touch })
		{
			const FPTInputDeviceException* Exception = Config->FindDeviceException(Action, Device);
			const bool bIsBound = bBound[static_cast<int32>(Device)];
			if (!bIsBound && !Exception)
			{
				AddError(FString::Printf(TEXT("%s has no %s binding and no DeviceExceptions entry"), *GetNameSafe(Action), DeviceName(Device)));
			}
			if (Exception && Exception->Reason.TrimStartAndEnd().IsEmpty())
			{
				AddError(FString::Printf(TEXT("%s: the %s exception has no reason"), *GetNameSafe(Action), DeviceName(Device)));
			}
			if (bIsBound && Exception)
			{
				AddError(FString::Printf(TEXT("%s is bound on %s but still has an exception (stale)"), *GetNameSafe(Action), DeviceName(Device)));
			}
		}
	}

	for (const UInputMappingContext* Context : { Config->KeyboardMouseContext.Get(), Config->GamepadContext.Get(), Config->TouchContext.Get() })
	{
		if (!Context)
		{
			continue;
		}
		TMap<FKey, const UInputAction*> ActionByKey;
		for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings())
		{
			// A chorded mapping (LT + X, ADR-025) shares its key on purpose: it only fires with its chord action held, and
			// Enhanced Input blocks the plain mapping of that key meanwhile. Its chord action must be bound in this context.
			const UInputTriggerChordAction* Chord = nullptr;
			for (const UInputTrigger* Trigger : Mapping.Triggers)
			{
				Chord = Chord ? Chord : Cast<UInputTriggerChordAction>(Trigger);
			}
			if (Chord)
			{
				if (!Chord->ChordAction || !IsMapped(Context, Chord->ChordAction))
				{
					AddError(FString::Printf(TEXT("%s: %s is chorded with an action that this context doesn't bind"), *Context->GetName(), *GetNameSafe(Mapping.Action)));
				}
				continue;
			}
			const UInputAction* const* Existing = ActionByKey.Find(Mapping.Key);
			if (Existing && *Existing != Mapping.Action)
			{
				AddError(FString::Printf(TEXT("%s: key %s drives both %s and %s"), *Context->GetName(), *Mapping.Key.ToString(),
					*GetNameSafe(*Existing), *GetNameSafe(Mapping.Action)));
			}
			ActionByKey.Add(Mapping.Key, Mapping.Action);
		}
	}
	return true;
}

#endif
