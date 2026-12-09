// Copyright TamerOnline. All Rights Reserved.

#include "PTTest.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogPTTest);

class FPTTestModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		UE_LOG(LogPTTest, Log, TEXT("PTTest module started"));
	}
};

IMPLEMENT_MODULE(FPTTestModule, PTTest);
