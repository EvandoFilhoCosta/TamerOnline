// Copyright TamerOnline. All Rights Reserved.

#include "PTCore.h"
#include "PTRenderingSettings.h"
#include "Modules/ModuleManager.h"
#include "Scalability.h"

DEFINE_LOG_CATEGORY(LogPTCore);

class FPTCoreModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		UE_LOG(LogPTCore, Log, TEXT("PTCore module started"));

		// Per-preset desktop anti-aliasing (ADR-001): Scalability.ini cannot set r.AntiAliasingMethod.
		// Desktop only: mobile (ES3.1) reads r.Mobile.AntiAliasing instead, so the hook is not compiled there.
#if PLATFORM_DESKTOP
		if (!IsRunningDedicatedServer())
		{
			UPTRenderingSettings::ApplyAntiAliasingForQuality(Scalability::GetQualityLevels().AntiAliasingQuality);
			ScalabilityChangedHandle = Scalability::OnScalabilitySettingsChanged.AddStatic(&FPTCoreModule::HandleScalabilityChanged);
		}
#endif
	}

	virtual void ShutdownModule() override
	{
		Scalability::OnScalabilitySettingsChanged.Remove(ScalabilityChangedHandle);
	}

private:
	static void HandleScalabilityChanged(const Scalability::FQualityLevels& QualityLevels)
	{
		UPTRenderingSettings::ApplyAntiAliasingForQuality(QualityLevels.AntiAliasingQuality);
	}

	FDelegateHandle ScalabilityChangedHandle;
};

IMPLEMENT_MODULE(FPTCoreModule, PTCore);
