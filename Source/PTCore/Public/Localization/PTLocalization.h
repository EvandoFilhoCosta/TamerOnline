// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PTLocalization.generated.h"

/**
 * The game's languages (docs/gdd/idioma.md). Values live in DefaultGame.ini [/Script/PTCore.PTLanguageSettings].
 * The source strings of the code and of the data are English ("en"); every other culture is a set of CSV files under
 * Content/Localization/StringTables/<Culture>/, one per String Table, with the same keys.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "TamerOnline Language"))
class PTCORE_API UPTLanguageSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** The language a player gets until they choose one (the user's answer of 2026-10-15: Brazilian Portuguese). */
	UPROPERTY(config, EditAnywhere, Category = "Language")
	FString DefaultCulture = TEXT("pt-BR");

	/** The languages the player may choose, in the order the choice cycles. "en" is the fallback of every key. */
	UPROPERTY(config, EditAnywhere, Category = "Language")
	TArray<FString> Cultures;
};

/**
 * Translations without the engine's gather / compile pipeline: every String Table of the project (the ones written in
 * code and the CSV ones) keeps its English source, and the translated CSVs are handed to the engine's text
 * localization manager as polyglot data, keyed by the table's namespace and the entry's key. A text made with
 * FText::FromStringTable then follows the current culture by itself, live, like any localized text of the engine.
 * A key with no translation shows its English source.
 */
namespace PTLocalization
{
	/** The culture of the source strings. */
	PTCORE_API extern const TCHAR* NativeCulture;

	/**
	 * Hands the engine the translations of TableId for every culture of the settings (the table must be registered
	 * already). Returns how many translated entries were taken; a translated key the table does not have is logged.
	 */
	PTCORE_API int32 RegisterTable(FName TableId);

	/** The keys of TableId with no translation in Culture, except the ones that start with an exempt prefix (proper names). */
	PTCORE_API TArray<FString> MissingTranslations(FName TableId, const FString& Culture, TConstArrayView<FString> ExemptPrefixes);

	/** The translation of one key as it was read from the CSV (empty when there is none): for tests. */
	PTCORE_API FString FindTranslation(FName TableId, const FString& Culture, const FString& Key);

	/** A process that plays picks the player's language at startup; a server, a commandlet and an unattended run stay in English (pure). */
	PTCORE_API bool ShouldApplyAtStartup(bool bUnattended, bool bDedicatedServer, bool bCommandlet, bool bForced);

	/** The culture after Current in the list, wrapping; the first when Current is not in it (pure). */
	PTCORE_API FString NextCulture(const TArray<FString>& Cultures, const FString& Current);

	/** The player's choice if there is one (GameUserSettings.ini), else -PTCulture= / PT_CULTURE, else the default. */
	PTCORE_API FString GetWantedCulture();

	/**
	 * Called once, after every table is registered: a game takes the wanted culture; the editor only sets the game's
	 * preview language (PIE shows it, the editor's own interface stays as it is).
	 */
	PTCORE_API void ApplyStartupCulture();

	/** The player chose: applies it now (every string-table text on screen follows) and remembers it. False for an unknown culture. */
	PTCORE_API bool SetCulture(const FString& Culture);

	/** The culture the game's texts are in right now. */
	PTCORE_API FString GetCulture();
}
