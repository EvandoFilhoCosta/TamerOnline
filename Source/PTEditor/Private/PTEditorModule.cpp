// Copyright TamerOnline. All Rights Reserved.

#include "PTEditor.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogPTEditor);

class FPTEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		UE_LOG(LogPTEditor, Log, TEXT("PTEditor module started"));
	}
};

IMPLEMENT_MODULE(FPTEditorModule, PTEditor);
