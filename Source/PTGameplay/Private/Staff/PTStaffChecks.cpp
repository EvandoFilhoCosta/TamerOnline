// Copyright TamerOnline. All Rights Reserved.

#include "Staff/PTStaffChecks.h"
#include "Framework/PTPlayerState.h"
#include "PTGameplay.h"
#include "GameFramework/Controller.h"

namespace PTStaff
{
	namespace
	{
		const APTPlayerState* GetPlayerState(const AController* Controller)
		{
			return Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
		}
	}

	bool HasPermission(const AController* Controller, EPTStaffPermission Permission)
	{
		if (!ensureMsgf(Controller && Controller->HasAuthority(), TEXT("PTStaff::HasPermission is server only")))
		{
			return false;
		}
		const APTPlayerState* PS = GetPlayerState(Controller);
		return PS && GetDefault<UPTStaffSettings>()->RoleHasPermission(PS->GetStaffRole(), Permission);
	}

	void LogCommand(const AController* Controller, const TCHAR* Command, const FString& Arguments)
	{
		const APTPlayerState* PS = GetPlayerState(Controller);
		UE_LOG(LogPTGameplay, Log, TEXT("Staff command: %s (%s) ran %s %s"),
			PS ? *PS->GetPlayerName() : *GetNameSafe(Controller),
			PS ? *UEnum::GetValueAsString(PS->GetStaffRole()) : TEXT("no role"),
			Command, *Arguments);
	}
}
