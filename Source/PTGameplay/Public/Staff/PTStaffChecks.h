// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Staff/PTStaff.h"

class AController;

/**
 * The one permission check for staff commands (F17). Server only: it reads the role the server stored on the
 * player's PlayerState, never anything the client sent.
 */
namespace PTStaff
{
	PTGAMEPLAY_API bool HasPermission(const AController* Controller, EPTStaffPermission Permission);

	/** The staff command log: one line per executed command (player, role, command, arguments). */
	PTGAMEPLAY_API void LogCommand(const AController* Controller, const TCHAR* Command, const FString& Arguments);
}
