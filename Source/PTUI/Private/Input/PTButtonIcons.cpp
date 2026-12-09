// Copyright TamerOnline. All Rights Reserved.

#include "Input/PTButtonIcons.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "UObject/StrongObjectPtr.h"

namespace PTButtonIconsPrivate
{
	const TMap<FName, FString>& Names()
	{
		static const TMap<FName, FString> Map = []()
		{
			TMap<FName, FString> Out;
			// The pad (Xbox layout, controles.md).
			Out.Add(TEXT("Gamepad_FaceButton_Bottom"), TEXT("pad_a"));
			Out.Add(TEXT("Gamepad_FaceButton_Right"), TEXT("pad_b"));
			Out.Add(TEXT("Gamepad_FaceButton_Left"), TEXT("pad_x"));
			Out.Add(TEXT("Gamepad_FaceButton_Top"), TEXT("pad_y"));
			Out.Add(TEXT("Gamepad_LeftShoulder"), TEXT("pad_lb"));
			Out.Add(TEXT("Gamepad_RightShoulder"), TEXT("pad_rb"));
			Out.Add(TEXT("Gamepad_LeftTrigger"), TEXT("pad_lt"));
			Out.Add(TEXT("Gamepad_LeftTriggerAxis"), TEXT("pad_lt"));
			Out.Add(TEXT("Gamepad_RightTrigger"), TEXT("pad_rt"));
			Out.Add(TEXT("Gamepad_RightTriggerAxis"), TEXT("pad_rt"));
			Out.Add(TEXT("Gamepad_Special_Left"), TEXT("pad_view"));
			Out.Add(TEXT("Gamepad_Special_Right"), TEXT("pad_menu"));
			Out.Add(TEXT("Gamepad_LeftThumbstick"), TEXT("pad_l3"));
			Out.Add(TEXT("Gamepad_RightThumbstick"), TEXT("pad_r3"));
			Out.Add(TEXT("Gamepad_DPad_Up"), TEXT("pad_dpad_up"));
			Out.Add(TEXT("Gamepad_DPad_Down"), TEXT("pad_dpad_down"));
			Out.Add(TEXT("Gamepad_DPad_Left"), TEXT("pad_dpad_left"));
			Out.Add(TEXT("Gamepad_DPad_Right"), TEXT("pad_dpad_right"));
			Out.Add(TEXT("Gamepad_Left2D"), TEXT("pad_left_stick"));
			Out.Add(TEXT("Gamepad_LeftX"), TEXT("pad_left_stick"));
			Out.Add(TEXT("Gamepad_LeftY"), TEXT("pad_left_stick"));
			Out.Add(TEXT("Gamepad_Right2D"), TEXT("pad_right_stick"));
			Out.Add(TEXT("Gamepad_RightX"), TEXT("pad_right_stick"));
			Out.Add(TEXT("Gamepad_RightY"), TEXT("pad_right_stick"));
			// The mouse.
			Out.Add(TEXT("LeftMouseButton"), TEXT("mouse_left"));
			Out.Add(TEXT("RightMouseButton"), TEXT("mouse_right"));
			Out.Add(TEXT("MouseWheelAxis"), TEXT("mouse_wheel"));
			Out.Add(TEXT("MouseScrollUp"), TEXT("mouse_wheel"));
			Out.Add(TEXT("MouseScrollDown"), TEXT("mouse_wheel"));
			// The keyboard's named keys (letters and F-keys are by their own name below).
			const TCHAR* Digits[] = { TEXT("Zero"), TEXT("One"), TEXT("Two"), TEXT("Three"), TEXT("Four"), TEXT("Five"), TEXT("Six"), TEXT("Seven"), TEXT("Eight"), TEXT("Nine") };
			for (int32 Digit = 0; Digit < 10; ++Digit)
			{
				Out.Add(Digits[Digit], FString::Printf(TEXT("kb_%d"), Digit));
			}
			Out.Add(TEXT("SpaceBar"), TEXT("kb_space"));
			Out.Add(TEXT("LeftShift"), TEXT("kb_shift"));
			Out.Add(TEXT("RightShift"), TEXT("kb_shift"));
			Out.Add(TEXT("LeftControl"), TEXT("kb_ctrl"));
			Out.Add(TEXT("RightControl"), TEXT("kb_ctrl"));
			Out.Add(TEXT("Escape"), TEXT("kb_esc"));
			Out.Add(TEXT("Tab"), TEXT("kb_tab"));
			return Out;
		}();
		return Map;
	}

	/** The icons asked for: loaded (kept alive) or still loading (null). */
	TMap<FString, TStrongObjectPtr<UTexture2D>>& Loaded()
	{
		static TMap<FString, TStrongObjectPtr<UTexture2D>> Map;
		return Map;
	}
}

FString PTButtonIcons::IconName(FName KeyName)
{
	if (const FString* Known = PTButtonIconsPrivate::Names().Find(KeyName))
	{
		return *Known;
	}
	const FString Name = KeyName.ToString();
	// A single letter, or an F-key (F1-F12).
	if (Name.Len() == 1 && FChar::IsAlpha(Name[0]))
	{
		return TEXT("kb_") + Name.ToLower();
	}
	if (Name.Len() >= 2 && Name.Len() <= 3 && Name[0] == TEXT('F') && Name.RightChop(1).IsNumeric())
	{
		return TEXT("kb_") + Name.ToLower();
	}
	return FString();
}

UTexture2D* PTButtonIcons::Get(const FKey& Key)
{
	const FString Name = IconName(Key.GetFName());
	if (Name.IsEmpty())
	{
		return nullptr;
	}
	if (TStrongObjectPtr<UTexture2D>* Known = PTButtonIconsPrivate::Loaded().Find(Name))
	{
		return Known->Get();
	}
	PTButtonIconsPrivate::Loaded().Add(Name); // asked once; null until it arrives
	const FSoftObjectPath Path(FString::Printf(TEXT("/Game/TamerOnline/UI/Buttons/%s.%s"), *Name, *Name));
	UAssetManager::GetStreamableManager().RequestAsyncLoad(Path, FStreamableDelegate::CreateLambda([Name, Path]()
	{
		if (UTexture2D* Texture = Cast<UTexture2D>(Path.ResolveObject()))
		{
			PTButtonIconsPrivate::Loaded().Add(Name, TStrongObjectPtr<UTexture2D>(Texture));
		}
	}));
	return nullptr;
}
