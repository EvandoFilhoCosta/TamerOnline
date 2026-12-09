# Languages and fonts

Vol. 3 ch. 6. Written 2026-10-15.

## 1. The rule
Every text a player reads is an entry of a String Table, made with `FText::FromStringTable` (CLAUDE.md). The source
strings are English ("en"). The game's default language is Brazilian Portuguese ("pt-BR"); English is every key's
fallback.

## 2. Where the texts are
| Table | English (source) | Other languages |
|---|---|---|
| `PTUI` | `LOCTABLE_SETSTRING` in `Source/PTUI/Private/PTUIModule.cpp` | `Content/Localization/StringTables/<Culture>/PTUI.csv` |
| `PTWorld`, `PTCombat` | `Source/PTGameplay/Private/PTGameplayModule.cpp` | `<Culture>/PTWorld.csv`, `<Culture>/PTCombat.csv` |
| `PTItems`, `PTCreatures`, `PTDialogue` | `Content/Localization/StringTables/<Table>.csv` | `<Culture>/<Table>.csv` |

A translated CSV has the same header (`Key,SourceString`) and the same keys; a text keeps the `{arguments}` of its
source. Species and move names (`Species.*`, `Move.*`) are proper names: no translation is asked for them.

## 3. How it works
`PTLocalization::RegisterTable` (PTCore) is called by each module right after it registers a table: it reads the
table's CSV of every culture of `UPTLanguageSettings::Cultures` and hands each entry to the engine as polyglot text
data (the engine's own mechanism for translations that arrive at run time). From then on the engine does the rest:
`FText::FromStringTable` shows the text of the current culture and changes live when the culture changes. There is no
gather step, no `.po`, no `.locres`: adding a language is adding a folder of CSVs and its name to the settings.

## 4. Which language
- A game (standalone, packaged): the player's saved choice (`GameUserSettings.ini`, `[PT.Language] Culture`), else
  `DefaultCulture` (pt-BR). Numbers follow the same culture (a decimal comma in pt-BR).
- A game started from the editor (PIE): the same culture, as the engine's "game language preview"; the editor itself
  keeps its language.
- A dedicated server, a commandlet, an unattended run (the battery, the unit tests): English, so logs and tests do not
  depend on the machine. `-PTCulture=pt-BR` or the environment variable `PT_CULTURE` forces one (the screenshots).
- The player changes it on the login screen (the language line) or with the command `PTLanguage en`; the options menu
  will have it when it exists.

## 5. Fonts
The three families of the canvas, from Google Fonts under the SIL Open Font License 1.1 (`docs/pipeline/external-art.md`):
Barlow (every label), Teko (names, big numbers), JetBrains Mono (keys, costs, tags). Files and licences in
`Art/UI/Fonts/`; assets in `/Game/TamerOnline/UI/Fonts/` (`Tools/unreal/ui_import_fonts.py`); which asset is which weight in
`[/Script/PTUI.PTUIFontSettings]`. In code: `PTUIStyle::Font(EPTFont, Size, Weight)`; `PTUIStyle::SetFontSize` gives a
label Barlow SemiBold. A tree without the assets falls back to the engine's font.

## 6. The test
`PT.UI.Text.Languages`: every key of every table has its text in every language with the same arguments; accents
survive; the language switches live; no literal text in the UI's code; every key the code names exists.

## 7. Not built
Voices; translated species and move names; the font of text boxes; right-to-left and CJK fonts; a language picker in
an options menu.

## 8. Language per category (decided 2026-10-16, not built; ADR-027)
Many players want the game in Portuguese but some things in English, the way they learned them. The options menu will
have **one language per category**, each with the same list of cultures:

| Category | What it covers | Where the text lives |
|---|---|---|
| Interface | menus, HUD, notices | `PTUI`, `PTCombat`, `PTWorld` |
| Dialogue | NPC conversations, quest text | `PTDialogue` |
| Voices | recorded lines (when audio exists) | one sound set per culture |
| Names of moves and items | `Move.*.Name`, `Item.*.Name` | `PTCreatures`, `PTItems` |
| Descriptions | `Move.*.Desc`, `Item.*.Desc` | the same tables |

- Example: names in English, descriptions in Portuguese.
- A name and its description must be **separate keys** so each category reads its own culture. The reader is a helper
  that takes a category and returns the text in that category's culture (a text carries its culture only at the point it
  is built; no global switch).
- Species names follow "names of moves and items" unless the user asks for their own line.
- Saved in `GameUserSettings.ini` (`[PT.Language] Interface=`, `Dialogue=`, `Voices=`, `Names=`, `Descriptions=`),
  default all = `DefaultCulture`. Server and tests stay in English.
- Test (to write with the build): every category resolves in every culture; changing one category leaves the others.
