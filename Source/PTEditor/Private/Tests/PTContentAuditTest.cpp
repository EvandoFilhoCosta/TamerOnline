// Copyright TamerOnline. All Rights Reserved.

#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Engine/Blueprint.h"
#include "Misc/AutomationTest.h"
#include "UObject/ObjectRedirector.h"
#include "UObject/UnrealType.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTContentAuditTestPrivate
{
	const FName ProjectContentPath(TEXT("/Game/TamerOnline"));
	const TCHAR* ProjectScriptPrefix = TEXT("/Script/PT");

	IAssetRegistry& GetLoadedRegistry()
	{
		IAssetRegistry& Registry = IAssetRegistry::GetChecked();
		Registry.WaitForCompletion();
		return Registry;
	}

	bool IsProjectNative(const UStruct* Struct)
	{
		return Struct && Struct->GetPackage()->GetName().StartsWith(ProjectScriptPrefix);
	}

	/** The first native class above a Blueprint class (the C++ class the shell configures). */
	const UClass* FindNativeParent(const UClass* Class)
	{
		while (Class && !Class->HasAnyClassFlags(CLASS_Native))
		{
			Class = Class->GetSuperClass();
		}
		return Class;
	}
}

/**
 * Vol. 1 ch. 14, classic error "renamed a folder and references broke": no ObjectRedirector may stay in the project's
 * content. After a move or rename, run "Fix Up Redirectors" and commit it with the move.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTNoRedirectorsTest, "PT.Editor.Content.NoRedirectors",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPTNoRedirectorsTest::RunTest(const FString& Parameters)
{
	using namespace PTContentAuditTestPrivate;

	FARFilter Filter;
	Filter.ClassPaths.Add(UObjectRedirector::StaticClass()->GetClassPathName());
	Filter.PackagePaths.Add(FName(TEXT("/Game")));
	Filter.bRecursivePaths = true;

	TArray<FAssetData> Redirectors;
	GetLoadedRegistry().GetAssets(Filter, Redirectors);
	for (const FAssetData& Redirector : Redirectors)
	{
		AddError(FString::Printf(TEXT("Redirector left behind: %s (Fix Up Redirectors on its folder)"), *Redirector.PackageName.ToString()));
	}
	return Redirectors.IsEmpty();
}

/**
 * Vol. 1 ch. 14, classic error "changed the default in C++ and the BP_ didn't change": lists every editable property
 * declared in our C++ whose value in a Blueprint shell differs from the C++ default. Report only (shells are meant to
 * set meshes, classes and widgets); read the list when a C++ default changes. Component subobjects are skipped.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTBlueprintOverridesTest, "PT.Editor.Content.BlueprintOverrides",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPTBlueprintOverridesTest::RunTest(const FString& Parameters)
{
	using namespace PTContentAuditTestPrivate;

	FARFilter Filter;
	Filter.ClassPaths.Add(UBlueprint::StaticClass()->GetClassPathName());
	Filter.bRecursiveClasses = true;
	Filter.PackagePaths.Add(ProjectContentPath);
	Filter.bRecursivePaths = true;

	TArray<FAssetData> Blueprints;
	GetLoadedRegistry().GetAssets(Filter, Blueprints);
	Blueprints.Sort([](const FAssetData& A, const FAssetData& B) { return A.PackageName.LexicalLess(B.PackageName); });

	int32 NumChecked = 0;
	int32 NumOverrides = 0;
	for (const FAssetData& Asset : Blueprints)
	{
		const UBlueprint* Blueprint = Cast<UBlueprint>(Asset.GetAsset());
		const UClass* Generated = Blueprint ? Blueprint->GeneratedClass.Get() : nullptr;
		const UClass* Native = FindNativeParent(Generated);
		if (!Generated || !IsProjectNative(Native))
		{
			continue;
		}
		++NumChecked;

		const UObject* BlueprintDefaults = Generated->GetDefaultObject();
		const UObject* NativeDefaults = Native->GetDefaultObject();
		for (TFieldIterator<FProperty> It(Native); It; ++It)
		{
			const FProperty* Property = *It;
			if (!IsProjectNative(Property->GetOwnerStruct())
				|| !Property->HasAnyPropertyFlags(CPF_Edit)
				|| Property->HasAnyPropertyFlags(CPF_Transient | CPF_InstancedReference | CPF_ContainsInstancedReference))
			{
				continue;
			}
			for (int32 Index = 0; Index < Property->ArrayDim; ++Index)
			{
				if (Property->Identical_InContainer(BlueprintDefaults, NativeDefaults, Index))
				{
					continue;
				}
				FString BlueprintValue;
				FString NativeValue;
				Property->ExportText_InContainer(Index, BlueprintValue, BlueprintDefaults, nullptr, nullptr, PPF_None);
				Property->ExportText_InContainer(Index, NativeValue, NativeDefaults, nullptr, nullptr, PPF_None);
				AddInfo(FString::Printf(TEXT("%s (%s): %s = %s (C++ default: %s)"), *Asset.AssetName.ToString(),
					*Native->GetName(), *Property->GetName(), *BlueprintValue.Left(200), *NativeValue.Left(200)));
				++NumOverrides;
			}
		}
	}

	AddInfo(FString::Printf(TEXT("%d Blueprints on project C++ classes checked, %d overridden values"), NumChecked, NumOverrides));
	TestTrue(TEXT("Blueprint shells on project classes were found"), NumChecked > 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
