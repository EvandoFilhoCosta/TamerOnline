// Copyright TamerOnline. All Rights Reserved.

#include "Localization/PTLocalization.h"
#include "Interaction/PTDialogueData.h"
#include "PTGameplay.h"
#include "PTUI.h"
#include "HAL/FileManager.h"
#include "Internationalization/Regex.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Internationalization/TextLocalizationManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTLanguageTestPrivate
{
	const TCHAR* Tables[] = { TEXT("PTUI"), TEXT("PTWorld"), TEXT("PTCombat"), TEXT("PTItems"), TEXT("PTDialogue"), TEXT("PTCreatures") };

	/** The {Name} and {0} of a text, sorted. A translation must keep exactly the ones of its source. */
	TArray<FString> Arguments(const FString& Text)
	{
		TArray<FString> Found;
		FRegexMatcher Matcher(FRegexPattern(TEXT("\\{[A-Za-z0-9_]+\\}")), Text);
		while (Matcher.FindNext())
		{
			Found.AddUnique(Matcher.GetCaptureGroup(0));
		}
		Found.Sort();
		return Found;
	}

	/** Every .cpp and .h of a module of the game, tests left out. */
	TArray<FString> SourceFiles(const TCHAR* Module)
	{
		TArray<FString> Files;
		IFileManager::Get().FindFilesRecursive(Files, *(FPaths::GameSourceDir() / Module), TEXT("*.*"), true, false);
		return Files.FilterByPredicate([](const FString& File)
		{
			return (File.EndsWith(TEXT(".cpp")) || File.EndsWith(TEXT(".h"))) && !File.Contains(TEXT("/Tests/"));
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTLanguageTest, "PT.UI.Text.Languages",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTLanguageTest::RunTest(const FString& Parameters)
{
	using namespace PTLanguageTestPrivate;
	const UPTLanguageSettings* Settings = GetDefault<UPTLanguageSettings>();
	TestEqual(TEXT("A new player gets Brazilian Portuguese"), Settings->DefaultCulture, FString(TEXT("pt-BR")));
	TestTrue(TEXT("English is one of the languages (it is every key's fallback)"), Settings->Cultures.Contains(PTLocalization::NativeCulture));
	TestTrue(TEXT("The default is one of the languages"), Settings->Cultures.Contains(Settings->DefaultCulture));

	// Every key of every table has its text in every other language, with the same arguments. Names of species and of
	// moves are proper names: they are the same in every language until someone translates them.
	const TArray<FString> ProperNames = { TEXT("Species."), TEXT("Move.") };
	int32 Checked = 0;
	for (const FString& Culture : Settings->Cultures)
	{
		if (Culture == PTLocalization::NativeCulture)
		{
			continue;
		}
		for (const TCHAR* TableId : Tables)
		{
			for (const FString& Missing : PTLocalization::MissingTranslations(TableId, Culture, ProperNames))
			{
				AddError(FString::Printf(TEXT("%s has no %s text for '%s'"), TableId, *Culture, *Missing));
			}
			const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(TableId);
			if (!TestTrue(*FString::Printf(TEXT("The table %s is registered"), TableId), Table.IsValid()))
			{
				continue;
			}
			Table->EnumerateSourceStrings([&](const FString& Key, const FString& Source)
			{
				const FString Translated = PTLocalization::FindTranslation(TableId, Culture, Key);
				if (!Translated.IsEmpty())
				{
					++Checked;
					if (Arguments(Source) != Arguments(Translated))
					{
						AddError(FString::Printf(TEXT("%s/%s '%s': the arguments differ from the source's (\"%s\" / \"%s\")"), *Culture, TableId, *Key, *Source, *Translated));
					}
				}
				return true;
			});
		}
	}
	TestTrue(TEXT("The translations were read (hundreds of them)"), Checked > 250);

	// Accents survive the file: the letters of Portuguese are in the texts as written.
	TestEqual(TEXT("\"nível\" has its acute accent"), PTLocalization::FindTranslation(TEXT("PTUI"), TEXT("pt-BR"), TEXT("Login.Level")), FString(TEXT("nível")));
	TestEqual(TEXT("\"Poção\" has its cedilla and its tilde"), PTLocalization::FindTranslation(TEXT("PTItems"), TEXT("pt-BR"), TEXT("Item.Potion")), FString(TEXT("Poção")));
	TestTrue(TEXT("A sentence with a comma and quotes around it is read whole"),
		PTLocalization::FindTranslation(TEXT("PTDialogue"), TEXT("pt-BR"), TEXT("Healer.Greeting")).StartsWith(TEXT("Olá, {Player}.")));

	// The engine shows the translation when the game's language is that one, and the source when it is not: live.
	const FText SignIn = FText::FromStringTable(PTUIStringTables::UI, TEXT("Login.SignIn"));
	const FText Healer = PTDialogue::Resolve(TEXT("Healer.Yes"), FText::GetEmpty());
#if WITH_EDITOR
	FTextLocalizationManager::Get().EnableGameLocalizationPreview(TEXT("pt-BR"));
	FTextLocalizationManager::Get().WaitForAsyncTasks(); // the engine loads a language in the background
	TestEqual(TEXT("In pt-BR a text made before the switch reads in Portuguese"), SignIn.ToString(), FString(TEXT("Entrar")));
	TestEqual(TEXT("...and so does a line of dialogue (data)"), PTDialogue::Resolve(TEXT("Healer.Yes"), FText::GetEmpty()).ToString(), FString(TEXT("Sim, por favor")));
	TestEqual(TEXT("...and a name of the world"), FText::FromStringTable(PTGameplayStringTables::World, TEXT("Interact.Talk")).ToString(), FString(TEXT("Falar")));
	FTextLocalizationManager::Get().EnableGameLocalizationPreview(PTLocalization::NativeCulture);
	FTextLocalizationManager::Get().WaitForAsyncTasks();
	TestEqual(TEXT("Back in English the same text reads in English"), SignIn.ToString(), FString(TEXT("Sign in")));
	FTextLocalizationManager::Get().DisableGameLocalizationPreview();
	FTextLocalizationManager::Get().WaitForAsyncTasks();
#endif

	// The rules.
	TestTrue(TEXT("A game picks the player's language"), PTLocalization::ShouldApplyAtStartup(false, false, false, false));
	TestFalse(TEXT("The battery stays in English"), PTLocalization::ShouldApplyAtStartup(true, false, false, false));
	TestFalse(TEXT("A server stays in English (its logs)"), PTLocalization::ShouldApplyAtStartup(false, true, false, false));
	TestFalse(TEXT("A commandlet stays in English"), PTLocalization::ShouldApplyAtStartup(false, false, true, false));
	TestTrue(TEXT("...unless the run asks for a language (-PTCulture=)"), PTLocalization::ShouldApplyAtStartup(true, false, false, true));
	TestEqual(TEXT("The choice cycles"), PTLocalization::NextCulture({ TEXT("pt-BR"), TEXT("en") }, TEXT("pt-BR")), FString(TEXT("en")));
	TestEqual(TEXT("...and wraps"), PTLocalization::NextCulture({ TEXT("pt-BR"), TEXT("en") }, TEXT("en")), FString(TEXT("pt-BR")));
	TestEqual(TEXT("An unknown language goes to the first"), PTLocalization::NextCulture({ TEXT("pt-BR"), TEXT("en") }, TEXT("fr")), FString(TEXT("pt-BR")));

	// No text written in the UI's code: a label is always a String Table entry (CLAUDE.md).
	const FRegexPattern Literal(TEXT("FText::FromString\\(\\s*TEXT\\(\"[^\"]*[A-Za-z]{2,}[^\"]*\"\\)\\s*\\)|\\bN?S?LOCTEXT\\(\\s*\"|INVTEXT\\("));
	for (const FString& File : SourceFiles(TEXT("PTUI")))
	{
		FString Code;
		FFileHelper::LoadFileToString(Code, *File);
		FRegexMatcher Matcher(Literal, Code);
		if (Matcher.FindNext())
		{
			AddError(FString::Printf(TEXT("%s writes a text in code: %s"), *FPaths::GetCleanFilename(File), *Matcher.GetCaptureGroup(0)));
		}
	}

	// Every key the code names exists: a literal that looks like a key of one of the tables must be one.
	TSet<FString> Keys;
	TSet<FString> Families;
	for (const TCHAR* TableId : Tables)
	{
		FStringTableRegistry::Get().FindStringTable(TableId)->EnumerateSourceStrings([&](const FString& Key, const FString&)
		{
			Keys.Add(Key);
			FString Family;
			if (Key.Split(TEXT("."), &Family, nullptr))
			{
				Families.Add(Family);
			}
			return true;
		});
	}
	// First words that are also gameplay tags or data keys of another kind: not text keys.
	for (const TCHAR* NotText : { TEXT("Status"), TEXT("Interact"), TEXT("Item"), TEXT("Species"), TEXT("Move"), TEXT("Variant"), TEXT("Emote"), TEXT("Key"), TEXT("Name") })
	{
		Families.Remove(NotText);
	}
	const FRegexPattern KeyLike(TEXT("TEXT\\(\"([A-Z][A-Za-z]+(?:\\.[A-Za-z0-9_]+)+)\"\\)"));
	int32 Named = 0;
	for (const TCHAR* Module : { TEXT("PTUI"), TEXT("PTGameplay"), TEXT("PTOnline") })
	{
		for (const FString& File : SourceFiles(Module))
		{
			FString Code;
			FFileHelper::LoadFileToString(Code, *File);
			FRegexMatcher Matcher(KeyLike, Code);
			while (Matcher.FindNext())
			{
				const FString Key = Matcher.GetCaptureGroup(1);
				FString Family;
				Key.Split(TEXT("."), &Family, nullptr);
				// The reason of a logged roll ("Capture.Chance") is a name for the log, not a text.
				const FString Before = Code.Mid(FMath::Max(Matcher.GetMatchBeginning() - 24, 0), 24);
				if (Families.Contains(Family) && !Before.Contains(TEXT("Roll")))
				{
					++Named;
					if (!Keys.Contains(Key))
					{
						AddError(FString::Printf(TEXT("%s names the text '%s', which no String Table has"), *FPaths::GetCleanFilename(File), *Key));
					}
				}
			}
		}
	}
	TestTrue(TEXT("The code was scanned for the keys it names"), Named > 150);
	return true;
}

#endif
