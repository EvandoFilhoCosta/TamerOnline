// Copyright TamerOnline. All Rights Reserved.

#include "PTGameplayTags.h"
#include "Staff/PTStaff.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTTagsAndStaffTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext
		| EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTTypeTagsTest, "PT.Core.Tags.Types", PTTagsAndStaffTest::Flags)

bool FPTTypeTagsTest::RunTest(const FString& Parameters)
{
	const TArray<FGameplayTag>& Types = PTTags::GetAllTypeTags();
	TestEqual(TEXT("All 18 types are declared"), Types.Num(), 18);

	TSet<FGameplayTag> Unique;
	for (const FGameplayTag& Type : Types)
	{
		TestTrue(FString::Printf(TEXT("%s is valid"), *Type.ToString()), Type.IsValid());
		TestTrue(FString::Printf(TEXT("%s is under Type"), *Type.ToString()), Type.MatchesTag(PTTags::Type));
		Unique.Add(Type);
	}
	TestEqual(TEXT("No type is listed twice"), Unique.Num(), Types.Num());

	TestTrue(TEXT("State.Dead resolves by name"), FGameplayTag::RequestGameplayTag(TEXT("State.Dead"), false).IsValid());
	TestTrue(TEXT("Variant.Shiny resolves by name"), FGameplayTag::RequestGameplayTag(TEXT("Variant.Shiny"), false).IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTStaffRolesTest, "PT.Core.Staff.Permissions", PTTagsAndStaffTest::Flags)

bool FPTStaffRolesTest::RunTest(const FString& Parameters)
{
	// The table in DefaultGame.ini [/Script/PTCore.PTStaffSettings] (F17).
	const UPTStaffSettings* Settings = GetDefault<UPTStaffSettings>();
	TestFalse(TEXT("None has no debug permission"), Settings->RoleHasPermission(EPTStaffRole::None, EPTStaffPermission::DebugCommands));
	TestFalse(TEXT("Help has no debug permission"), Settings->RoleHasPermission(EPTStaffRole::Help, EPTStaffPermission::DebugCommands));
	TestFalse(TEXT("Tutor has no debug permission"), Settings->RoleHasPermission(EPTStaffRole::Tutor, EPTStaffPermission::DebugCommands));
	TestTrue(TEXT("GM has debug permission"), Settings->RoleHasPermission(EPTStaffRole::GM, EPTStaffPermission::DebugCommands));
	TestTrue(TEXT("GOD has debug permission"), Settings->RoleHasPermission(EPTStaffRole::GOD, EPTStaffPermission::DebugCommands));

	// A table without an entry for a role gives it nothing.
	UPTStaffSettings* Empty = NewObject<UPTStaffSettings>(GetTransientPackage());
	Empty->RolePermissions.Reset();
	TestFalse(TEXT("A role missing from the table has no permission"), Empty->RoleHasPermission(EPTStaffRole::GOD, EPTStaffPermission::DebugCommands));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
