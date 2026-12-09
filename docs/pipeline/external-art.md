# External placeholder art

## Supplied modular Unity character package — 08/10/2026

Inspected actual package `docs/maps/Modular Stylized Character 1 v2.0.3.unitypackage`, preserved locally.
Restored GUID paths under `docs/maps/_ThirdParty/ModularStylizedCharacter`; raw/prepared imports under
`Content/_LocalModularCharacter`, ignored and excluded from cooking. No vendor file is tracked.
Use already authorized by ADR-029; no license reapproval or Unity installation requested.
Tools are project-owned and versioned; all models, textures, masks, prefabs, scripts and derived art stay local.
Inventory, budgets, reproducible commands and unresolved bind-pose/material gates:
[modular-character.md](modular-character.md). This is a pipeline sample, not integrated player/NPC art.

Some placeholder art (for now: creature models) is third-party material. It is never committed, never shipped in a
build and never published (no screenshots, videos or portfolio material that show it).

## Where it lives
| What | Path | In git |
|---|---|---|
| Placeholder creature models (source zips) | `C:\games\TamerOnline\docs\TamerOnline_Externos\criaturas\` | never (ignored) |
| What the import script extracts | `Saved/PlaceholderImport/` | never (`Saved/` is ignored) |
| What the import script creates in Unreal | `Content/_LocalPlaceholder/` (`/Game/_LocalPlaceholder`) | never (ignored, never cooked) |

- Since 2026-10-01 the folder sits **inside** the repo folder, under `docs\`, for easier access. It is only safe there
  because of the guards below. (Before that it lived next to the repo, in `C:\games\TamerOnline_Externos\`.)
- Checked on 2026-10-01: `git check-ignore -v` matches `/docs/TamerOnline_Externos*/` for the folder and its files,
  `git ls-files docs/TamerOnline_Externos` is empty and the path has no history.

## Guards
- `.gitignore` ignores `/docs/TamerOnline_Externos*/` and any `*criaturas*` **directory** under `docs/`. Directories only:
  the tracked `docs/serie/*Criaturas*.pdf` must stay tracked, and git ignores case on Windows.
- Never stage anything from the folder: no `git add -f`, and no renaming it to a name the guard doesn't match.
- Before committing, check `git status` for files from outside `Art/`, `Content/` and the files you changed.

## Using it
- Only for local tests (e.g. checking a creature's scale or rig in a private map). Assets imported from it must not
  be committed either: they go only to `Content/_LocalPlaceholder/`. If one is ever needed in the project, it gets
  replaced by our own asset first (`docs/gdd/arte.md`, `docs/budgets.md`).
- **The one exception to "`Tools/` scripts only read repo-owned files":** the M2 S3 placeholder import
  (`Tools/unreal/m2s3_import_placeholders.py`) reads this folder. Its default path is
  `C:\games\TamerOnline\docs\TamerOnline_Externos\criaturas`; the `PT_EXTERNAL_ART` environment variable overrides it. Everything it
  writes is local only (see the table above).

## Environment art packs for the stylized art test (2026-10-05)
The user put environment packs in `C:\games\TamerOnline\docs\maps\` (git-ignored: `/docs/maps/`, checked with
`git check-ignore -v`). **Nothing below is a license statement by the project:** only what a file inside the pack says
is recorded as verified; the rest is what the user stated, still to be confirmed per asset (the intake process of
`docs/gdd/mundo.md`) before anything is committed or shipped.

| Pack (folder) | What it is | Engine / Nanite | License | Used in the test |
|---|---|---|---|---|
| `Wildlands` | Unreal content (root `/Game/Wildlands`): 874 assets, 165 static meshes (pines, snow pines, rocks, bushes, props), Niagara, demo maps, creatures | saved with 5.4; **Nanite was on in 121 of the 124 meshes copied** (turned off, ADR-001); 6 LODs each | **Not verified.** No license file in the pack. Stated by the user as purchased | yes: `MESH`, `MATERIALS`, `TEXTURE` only |
| `Beach_Environment` | Unreal content (root `/Game/Beach_Environment`): 299 assets, 50 static meshes (palms, cliff rocks, dock, boats, props), a water material | saved with 5.0; no Nanite | **Not verified.** No license file. Stated by the user as purchased | yes: `Meshes`, `Materials`, `Textures`, `RVT` |
| `Stylized Nature MegaKit[Standard]` | FBX / OBJ / glTF + 20 PNG textures: 68 nature models (Quaternius) | not Unreal content; no Nanite | **Verified in the pack: CC0 1.0** (`License_Standard.txt`) | yes: 26 FBX imported |
| `Stylized Nature & Environment Vol. 1 (5.2+)` | Unreal content (root `/Game/SoStylized`): 672 assets | saved with 5.2 | **Origin not verified: the folder contains a shortcut to `psdly.com`** (a site that redistributes paid assets). No proof of purchase in the pack | **local only since 2026-10-09** (the user asked for the import and states it was bought): `Content/SoStylized/` (git-ignored), used by `art_dense_map.py`. On 2026-10-10 the user confirmed it: **bought at the original store, licensed, with an invoice.** Scenery screenshots of it may be committed (`docs/media/screenshots/2026-10-10/`); the pack itself stays outside git |

The user's message named Wildlands, Green Meadows, Tropical Beach and the Stylized Nature MegaKit; the folders found
are the four above (no folder is called Green Meadows or Tropical Beach).

**What is on this machine only (all git-ignored, never cooked):**
| What | Path |
|---|---|
| The parts of the packs the test uses, under the packs' own root names (their internal references need them) | `Content/Wildlands/`, `Content/Beach_Environment/` |
| The MegaKit import (meshes, textures, two small materials) | `Content/StylizedNatureMegaKit/` |
| The test map and its ground materials | `Content/_LocalArtTest/` (`L_ArtTest_Stylized`) |
| The second test (2026-10-09): the pack's parts and the dense map with three places | `Content/SoStylized/`, `Content/_LocalArtTest/L_ArtTest_Dense` (scripts `art_dense_map.py`, `art_dense_shots.py`) |
| Screenshots with the placeholder creatures | `Saved/Screenshots/TamerOnline_Local/` |

**Committed:** only the three scripts (`Tools/unreal/art_test_audit.py`, `art_test_map.py`, `art_test_shots.py`) and the
scenery screenshots without any placeholder creature (`docs/media/screenshots/2026-10-06/`). The repository is private;
if it is ever opened, those screenshots are reviewed against each pack's license first.

**Audit (`Saved/ArtTest/audit.md`, `used_meshes.csv`):**
- Every material instance has its textures (0 empty texture parameters in both Unreal packs).
- Against `docs/budgets.md`: of the 77 different meshes the test map uses, 19 are above 2,500 triangles at LOD0 and
  5 above 12,000 (pines of 13–17 k); the map forces those 5 to LOD 2. The packs' heaviest meshes were left out
  (bushes of 135–160 k, big pines of 47–62 k triangles). Textures: Wildlands mostly 2048², Beach 2048² with four
  8192² ground textures (the test uses two of them): far above the 2048² atlas budget, to be reduced on import if the
  pack is adopted.

## UI fonts from Google Fonts (2026-10-15)
- **What:** Teko (Medium, SemiBold, Bold), Barlow (Regular, Medium, SemiBold, Bold), JetBrains Mono (Medium, Bold).
- **Where from:** only Google Fonts: the list from `fonts.googleapis.com/css2`, the files from `fonts.gstatic.com`
  (`Tools/ui/fetch_fonts.py` refuses any other address). The user's permission of 2026-10-15.
- **Licence:** SIL Open Font License 1.1 for the three. They may be bundled and redistributed with the game; they may
  not be sold by themselves; a modified version may not keep a reserved name. Each family's copyright line (read from
  the font files) is in `Art/UI/Fonts/<Family>/LICENSE.txt`; the licence's text is `Art/UI/Fonts/OFL-1.1.txt`.
  Google Fonts serves the files with the licence's URL only, so that text is the standard OFL 1.1 written out, not a
  download: compare it with the official text before a public release.
- **In the repository:** yes (the `.ttf` files, the licence files and the Font Face assets). Unlike the placeholder
  creature models and the bought environment packs, these may be published.
- **Checked by the fetch script:** every file has the accented letters Portuguese needs.

## The character pack "Action Male and Female" (2026-10-19)
- **What:** modular stylized humans (male, petite female, tall female): heads, body parts, clothes, hair, glasses,
  hats, 62 animations, three animation Blueprints and a character builder Blueprint with its UI. The user bought it
  and put it in `docs/maps/Stylized Male and Female characters, with assets and UI` (its own root:
  `/Game/Action_Male_and_Female`).
- **Licence:** **not confirmed.** No licence file comes in the folder. Until the user says where it was bought and
  under which terms, it is treated like the environment packs: local only.
- **In the repository:** no. `Content/Action_Male_and_Female/` and the asset that points at it
  (`/Game/_LocalPlaceholder/DA_PT_LocalTrainerVisuals`) are git-ignored; nothing committed references the pack
  (`UPTLocalTrainerVisuals` only names the local asset's path). A screenshot that shows these models is local too.
- **Measured** (`Tools/unreal/pack_characters_audit.py`, `Saved/ArtTest/characters_audit.csv`):

| | Pack | Budget (`budgets.md`) | Verdict |
|---|---|---|---|
| Skeleton | 68 bones, one per body type | the standard UE5 skeleton | Its own skeleton: the project's emotes, death and hit clips need retargeting |
| A dressed male (head, hoodie, jeans, sneakers, hands, hair) | 24,815 triangles | 12,000 to 20,000 | **Over** (the head is 10,302); a lighter head (7,500) and shoes bring it to about 20,500 |
| A dressed tall female (same parts) | 20,364 triangles | 12,000 to 20,000 | At the edge |
| LODs | 1 per mesh | LODs for the phone | **Missing**: to generate before any phone build |
| Textures | 83 at 2048, 7 at 4096, 72 at 1024 | a 2048 atlas per trainer | Too many and too big for the phone; fine for the PC test |
| Logic | Blueprints (builder, animation) | C++ does, Blueprint configures | The builder is not used; the animation Blueprints are, as placeholders |

- **Use today:** the PC test the user asked for ("so we can test it later"): body 1 = male, body 2 = tall female.

## Licences and the creatures' sprites (2026-10-20, ADR-029)
- **Licences:** the user states that every pack he puts in the project was bought and is licensed (Fab, Marketplace,
  compatible Unity packs, other sites). It is not asked again; the origin is written here when known. The character
  pack above is therefore licensed; it stays local like every third party's pack.
- **Creature sprites** (`docs/maps/sprits`: per species id, the official artwork at 475 px, the small sprites and
  icons, plus types, items and badges): characters of another company. **Never in git, never published**, like the
  placeholder models. `Tools/unreal/local_creature_sprites.py` imports an icon and a portrait per species into
  `/Game/_LocalPlaceholder/Sprites` (git-ignored). The committed game shows the type's icon instead.
- A screenshot that shows a sprite is local only (`Saved/Screenshots/TamerOnline_Local`).
