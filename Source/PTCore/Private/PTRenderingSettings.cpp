// Copyright TamerOnline. All Rights Reserved.

#include "PTRenderingSettings.h"
#include "PTCore.h"
#include "HAL/IConsoleManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PTRenderingSettings)

bool UPTRenderingSettings::GetAntiAliasingMethodForQuality(int32 QualityLevel, EAntiAliasingMethod& OutMethod) const
{
	if (!AntiAliasingMethodPerQuality.IsValidIndex(QualityLevel))
	{
		return false;
	}

	OutMethod = AntiAliasingMethodPerQuality[QualityLevel];
	return true;
}

void UPTRenderingSettings::ApplyAntiAliasingForQuality(int32 QualityLevel)
{
	EAntiAliasingMethod Method = AAM_None;
	if (!GetDefault<UPTRenderingSettings>()->GetAntiAliasingMethodForQuality(QualityLevel, Method))
	{
		UE_LOG(LogPTCore, Warning, TEXT("No anti-aliasing method configured for quality level %d; r.AntiAliasingMethod left unchanged"), QualityLevel);
		return;
	}

	IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod"));
	if (!CVar)
	{
		UE_LOG(LogPTCore, Warning, TEXT("r.AntiAliasingMethod not found"));
		return;
	}

	CVar->Set(static_cast<int32>(Method), ECVF_SetByGameSetting);
	UE_LOG(LogPTCore, Verbose, TEXT("Anti-aliasing quality %d -> r.AntiAliasingMethod=%d"), QualityLevel, static_cast<int32>(Method));
}
