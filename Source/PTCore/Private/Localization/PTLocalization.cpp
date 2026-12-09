// Copyright TamerOnline. All Rights Reserved.

#include "Localization/PTLocalization.h"
#include "PTCore.h"
#include "HAL/FileManager.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/PolyglotTextData.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Internationalization/TextLocalizationManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"

const TCHAR* PTLocalization::NativeCulture = TEXT("en");

namespace PTLocalizationPrivate
{
	/** Table -> culture -> key -> translation, as read from the CSVs. */
	TMap<FName, TMap<FString, TMap<FString, FString>>>& Translations()
	{
		static TMap<FName, TMap<FString, TMap<FString, FString>>> Read;
		return Read;
	}

	const TCHAR* ConfigSection = TEXT("PT.Language");
	FString AppliedCulture = PTLocalization::NativeCulture;
}

int32 PTLocalization::RegisterTable(FName TableId)
{
	const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(TableId);
	if (!Table.IsValid())
	{
		UE_LOG(LogPTCore, Warning, TEXT("Localization: the String Table %s is not registered"), *TableId.ToString());
		return 0;
	}
	TArray<FPolyglotTextData> Batch;
	TMap<FString, FPolyglotTextData> ByKey;
	for (const FString& Culture : GetDefault<UPTLanguageSettings>()->Cultures)
	{
		if (Culture == NativeCulture)
		{
			continue;
		}
		const FString File = FPaths::ProjectContentDir() / TEXT("Localization/StringTables") / Culture / (TableId.ToString() + TEXT(".csv"));
		if (!IFileManager::Get().FileExists(*File))
		{
			continue;
		}
		const FStringTableRef Loaded = FStringTable::NewStringTable();
		if (!Loaded->ImportStringsFromCSVFile(File))
		{
			UE_LOG(LogPTCore, Warning, TEXT("Localization: %s could not be read"), *File);
			continue;
		}
		TMap<FString, FString>& Known = PTLocalizationPrivate::Translations().FindOrAdd(TableId).FindOrAdd(Culture);
		Loaded->EnumerateSourceStrings([&](const FString& Key, const FString& Translated)
		{
			FString Native;
			if (!Table->GetSourceString(Key, Native))
			{
				UE_LOG(LogPTCore, Warning, TEXT("Localization: %s/%s translates '%s', which the table does not have"), *Culture, *TableId.ToString(), *Key);
				return true;
			}
			Known.Add(Key, Translated);
			FPolyglotTextData& Data = ByKey.FindOrAdd(Key, FPolyglotTextData(ELocalizedTextSourceCategory::Game, Table->GetNamespace(), Key, Native, NativeCulture));
			Data.AddLocalizedString(Culture, Translated);
			return true;
		});
	}
	ByKey.GenerateValueArray(Batch);
	if (!Batch.IsEmpty())
	{
		FTextLocalizationManager::Get().RegisterPolyglotTextData(Batch);
	}
	return Batch.Num();
}

TArray<FString> PTLocalization::MissingTranslations(FName TableId, const FString& Culture, TConstArrayView<FString> ExemptPrefixes)
{
	TArray<FString> Missing;
	const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(TableId);
	const TMap<FString, TMap<FString, FString>>* OfTable = PTLocalizationPrivate::Translations().Find(TableId);
	const TMap<FString, FString>* Known = OfTable ? OfTable->Find(Culture) : nullptr;
	if (Table.IsValid())
	{
		Table->EnumerateSourceStrings([&](const FString& Key, const FString&)
		{
			const bool bExempt = ExemptPrefixes.ContainsByPredicate([&Key](const FString& Prefix) { return Key.StartsWith(Prefix); });
			if (!bExempt && (!Known || !Known->Contains(Key)))
			{
				Missing.Add(Key);
			}
			return true;
		});
	}
	Missing.Sort();
	return Missing;
}

FString PTLocalization::FindTranslation(FName TableId, const FString& Culture, const FString& Key)
{
	const TMap<FString, TMap<FString, FString>>* OfTable = PTLocalizationPrivate::Translations().Find(TableId);
	const TMap<FString, FString>* Known = OfTable ? OfTable->Find(Culture) : nullptr;
	const FString* Found = Known ? Known->Find(Key) : nullptr;
	return Found ? *Found : FString();
}

bool PTLocalization::ShouldApplyAtStartup(bool bUnattended, bool bDedicatedServer, bool bCommandlet, bool bForced)
{
	return bForced || (!bUnattended && !bDedicatedServer && !bCommandlet);
}

FString PTLocalization::NextCulture(const TArray<FString>& Cultures, const FString& Current)
{
	if (Cultures.IsEmpty())
	{
		return NativeCulture;
	}
	const int32 Index = Cultures.IndexOfByKey(Current);
	return Cultures[(Index + 1) % Cultures.Num()]; // not in the list: INDEX_NONE + 1 is the first
}

FString PTLocalization::GetWantedCulture()
{
	FString Culture;
	if (FParse::Value(FCommandLine::Get(), TEXT("PTCulture="), Culture) && !Culture.IsEmpty())
	{
		return Culture;
	}
	Culture = FPlatformMisc::GetEnvironmentVariable(TEXT("PT_CULTURE"));
	if (!Culture.IsEmpty())
	{
		return Culture;
	}
	if (GConfig && GConfig->GetString(PTLocalizationPrivate::ConfigSection, TEXT("Culture"), Culture, GGameUserSettingsIni) && !Culture.IsEmpty())
	{
		return Culture;
	}
	return GetDefault<UPTLanguageSettings>()->DefaultCulture;
}

void PTLocalization::ApplyStartupCulture()
{
	FString Forced;
	const bool bForced = FParse::Value(FCommandLine::Get(), TEXT("PTCulture="), Forced) || !FPlatformMisc::GetEnvironmentVariable(TEXT("PT_CULTURE")).IsEmpty();
	if (!ShouldApplyAtStartup(FApp::IsUnattended(), IsRunningDedicatedServer(), IsRunningCommandlet(), bForced))
	{
		return;
	}
	const FString Culture = GetWantedCulture();
#if WITH_EDITOR
	if (GIsEditor)
	{
		// The editor keeps its own language; a game started from it (PIE) previews the player's.
		FTextLocalizationManager::Get().ConfigureGameLocalizationPreviewLanguage(Culture);
		PTLocalizationPrivate::AppliedCulture = Culture;
		UE_LOG(LogPTCore, Log, TEXT("Language: games started from the editor preview '%s'"), *Culture);
		return;
	}
#endif
	if (FInternationalization::Get().SetCurrentCulture(Culture))
	{
		PTLocalizationPrivate::AppliedCulture = Culture;
		UE_LOG(LogPTCore, Log, TEXT("Language: '%s'"), *Culture);
	}
	else
	{
		UE_LOG(LogPTCore, Warning, TEXT("Language: '%s' is not a culture this build knows; staying in '%s'"), *Culture, NativeCulture);
	}
}

bool PTLocalization::SetCulture(const FString& Culture)
{
	const TArray<FString>& Cultures = GetDefault<UPTLanguageSettings>()->Cultures;
	if (!Cultures.Contains(Culture))
	{
		return false;
	}
#if WITH_EDITOR
	if (GIsEditor)
	{
		FTextLocalizationManager::Get().ConfigureGameLocalizationPreviewLanguage(Culture);
		FTextLocalizationManager::Get().EnableGameLocalizationPreview(Culture);
	}
	else
#endif
	if (!FInternationalization::Get().SetCurrentCulture(Culture))
	{
		return false;
	}
	PTLocalizationPrivate::AppliedCulture = Culture;
	if (GConfig)
	{
		GConfig->SetString(PTLocalizationPrivate::ConfigSection, TEXT("Culture"), *Culture, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	UE_LOG(LogPTCore, Log, TEXT("Language: the player chose '%s'"), *Culture);
	return true;
}

FString PTLocalization::GetCulture()
{
	return PTLocalizationPrivate::AppliedCulture;
}
