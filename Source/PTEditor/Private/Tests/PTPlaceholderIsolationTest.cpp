// Copyright TamerOnline. All Rights Reserved.

#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Settings/ProjectPackagingSettings.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTPlaceholderIsolationTestPrivate
{
	/** Local-only third-party placeholder art (M2 S3, docs/pipeline/external-art.md). */
	const FString PlaceholderPath(TEXT("/Game/_LocalPlaceholder"));

	bool IsInPlaceholder(const FName& PackageName)
	{
		const FString Name = PackageName.ToString();
		return Name == PlaceholderPath || Name.StartsWith(PlaceholderPath + TEXT("/"));
	}

	/** A package of a machine-local folder git ignores ("/Content/_Local<Name>/"): never committed, so it may use the placeholders. */
	bool IsInIgnoredLocalFolder(const FName& PackageName, const TArray<FString>& GitIgnore)
	{
		FString Name = PackageName.ToString();
		if (!Name.StartsWith(TEXT("/Game/_Local")))
		{
			return false;
		}
		Name.RightChopInline(6); // "/Game/"
		FString Folder;
		Name.Split(TEXT("/"), &Folder, nullptr);
		const FString Line = FString::Printf(TEXT("/Content/%s/"), *Folder);
		return GitIgnore.ContainsByPredicate([&Line](const FString& Entry) { return Entry.TrimStartAndEnd() == Line; });
	}
}

/**
 * M2 S3: placeholder art never leaks. Nothing outside /Game/_LocalPlaceholder references anything inside it (so it is
 * never cooked through a reference and the committed project works without it), except another machine-local folder
 * git ignores (the pirate island's Creature129 in /Game/_LocalPirate); the folder is never cooked, and git ignores it.
 * Passes with and without the folder on disk.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPlaceholderIsolationTest, "PT.Editor.Content.PlaceholderIsolation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPTPlaceholderIsolationTest::RunTest(const FString& Parameters)
{
	using namespace PTPlaceholderIsolationTestPrivate;

	TArray<FString> GitIgnore;
	const bool bRead = FFileHelper::LoadFileToStringArray(GitIgnore, *FPaths::Combine(FPaths::ProjectDir(), TEXT(".gitignore")));

	IAssetRegistry& Registry = IAssetRegistry::GetChecked();
	Registry.WaitForCompletion();

	TArray<FAssetData> Placeholders;
	Registry.GetAssetsByPath(FName(*PlaceholderPath), Placeholders, /*bRecursive*/ true);
	TSet<FName> PlaceholderPackages;
	for (const FAssetData& Asset : Placeholders)
	{
		PlaceholderPackages.Add(Asset.PackageName);
	}
	for (const FName& Package : PlaceholderPackages)
	{
		TArray<FName> Referencers;
		Registry.GetReferencers(Package, Referencers);
		for (const FName& Referencer : Referencers)
		{
			if (!IsInPlaceholder(Referencer) && !IsInIgnoredLocalFolder(Referencer, GitIgnore))
			{
				AddError(FString::Printf(TEXT("%s references the local placeholder %s; committed assets must never point into %s"),
					*Referencer.ToString(), *Package.ToString(), *PlaceholderPath));
			}
		}
	}
	AddInfo(FString::Printf(TEXT("%d local placeholder package(s) checked"), PlaceholderPackages.Num()));

	const UProjectPackagingSettings* Packaging = GetDefault<UProjectPackagingSettings>();
	const bool bNeverCooked = Packaging->DirectoriesToNeverCook.ContainsByPredicate(
		[](const FDirectoryPath& Directory) { return Directory.Path == PlaceholderPath; });
	TestTrue(TEXT("DefaultGame.ini [ProjectPackagingSettings] has +DirectoriesToNeverCook=(Path=\"/Game/_LocalPlaceholder\")"), bNeverCooked);

	TestTrue(TEXT(".gitignore is readable"), bRead);
	TestTrue(TEXT(".gitignore ignores /Content/_LocalPlaceholder/"), GitIgnore.ContainsByPredicate(
		[](const FString& Line) { return Line.TrimStartAndEnd() == TEXT("/Content/_LocalPlaceholder/"); }));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
