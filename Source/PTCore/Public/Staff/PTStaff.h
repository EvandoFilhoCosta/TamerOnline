// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PTStaff.generated.h"

/** Foundation F17: staff role on the account. Decided by the server (backend at M5); never read from the client. */
UENUM(BlueprintType)
enum class EPTStaffRole : uint8
{
	None,
	Help,
	Tutor,
	GM,
	GOD,
};

/** What a staff command needs. Which roles have which permission is data (UPTStaffSettings::RolePermissions). */
UENUM(BlueprintType)
enum class EPTStaffPermission : uint8
{
	/** Test commands: damage self, heal, set trainer level. */
	DebugCommands,
};

/** One role's permissions. */
USTRUCT(BlueprintType)
struct FPTStaffRolePermissions
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Staff")
	EPTStaffRole Role = EPTStaffRole::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Staff")
	TArray<EPTStaffPermission> Permissions;
};

/**
 * Staff roles and permissions (F17). Values live in DefaultGame.ini [/Script/PTCore.PTStaffSettings].
 * The check itself is one function on the server (PTStaff::HasPermission in PTGameplay).
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "TamerOnline Staff"))
class PTCORE_API UPTStaffSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Role → permissions. A role without an entry has none. */
	UPROPERTY(config, EditAnywhere, Category = "Staff")
	TArray<FPTStaffRolePermissions> RolePermissions;

	/**
	 * Development only, until the backend owns roles (M5): the role the server gives every player who logs in.
	 * Ignored in Shipping. Keep it None in DefaultGame.ini; set it per developer in Config/UserGame.ini (git-ignored).
	 * The command line -PTDevStaffRole=<Role> overrides it.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Staff|Development")
	EPTStaffRole DevStaffRole = EPTStaffRole::None;

	/** True if Role has Permission in RolePermissions. */
	bool RoleHasPermission(EPTStaffRole Role, EPTStaffPermission Permission) const;

	/** The development role (command line, then config). Always None in Shipping. */
	EPTStaffRole GetDevStaffRole() const;
};
