// Copyright TamerOnline. All Rights Reserved.

#include "PTOnline.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogPTOnline);

class FPTOnlineModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		UE_LOG(LogPTOnline, Log, TEXT("PTOnline module started"));
	}
};

IMPLEMENT_MODULE(FPTOnlineModule, PTOnline);
