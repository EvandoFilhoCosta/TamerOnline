// Copyright TamerOnline. All Rights Reserved.

#include "Staff/PTStaff.h"
#include "PTCore.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

bool UPTStaffSettings::RoleHasPermission(EPTStaffRole Role, EPTStaffPermission Permission) const
{
	for (const FPTStaffRolePermissions& Entry : RolePermissions)
	{
		if (Entry.Role == Role)
		{
			return Entry.Permissions.Contains(Permission);
		}
	}
	return false;
}

EPTStaffRole UPTStaffSettings::GetDevStaffRole() const
{
#if UE_BUILD_SHIPPING
	return EPTStaffRole::None;
#else
	FString FromCommandLine;
	if (FParse::Value(FCommandLine::Get(), TEXT("PTDevStaffRole="), FromCommandLine))
	{
		const UEnum* Enum = StaticEnum<EPTStaffRole>();
		const int64 Value = Enum->GetValueByNameString(FromCommandLine);
		if (Value != INDEX_NONE)
		{
			return static_cast<EPTStaffRole>(Value);
		}
		UE_LOG(LogPTCore, Warning, TEXT("-PTDevStaffRole=%s is not a staff role; using the config value"), *FromCommandLine);
	}
	return DevStaffRole;
#endif
}
