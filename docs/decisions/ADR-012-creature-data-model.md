# ADR-012: The creature data model (F5, species, moves, archetypes)

- **Status:** Accepted
- **Date:** 2026-10-01
- **Milestone / chapter:** M2 · S2 · Vol. 2 ch. 4 (F5)

## Context
- **What everything else reads:** every creature system in M2–E1 needs the same three things:
  - species (what a creature is);
  - moves (what it can do);
  - the record (the creature that belongs to someone, F5).
- **The constraints:**
  - rule 4: data, not code; the code never names a species;
  - rule 6: soft references loaded on demand;
  - F5: the full record exists from day one, because adding a field to every saved creature later is expensive.
- **What the book proposes** (Vol. 2 ch. 4): a Primary Data Asset per species plus a balance Data Table fed by CSV, a
  record with a GUID, Asset Manager registration and an editor validator.
- **What M1 left:** the creature's attributes came from one test asset, loaded synchronously (C14 audit).

## Decision
**Ids.**
- **Species id = the national dex number** (uint16): stable, never reused, readable at a glance.
- **Forms are a separate `FormId`** (0 = normal), so a Mega or a regional form never needs its own species id.
- **Moves have their own ids** from 1. A retired move stays in `moves.csv` with `retired=1`, so its id can't be taken
  again (the appearance rule, ADR-007).
- **Records store only ids**, never names or paths.

**The spreadsheets are the source; the assets are generated.**
- **The CSVs:** `Tools/unreal/data/species.csv`, `species_moves.csv` and `moves.csv`.
- **The importer:** `UPTCreatureDataImporter` (PTEditor, C++) creates or updates `DA_PT_Species_*`, `DA_PT_Move_*` and
  `DA_PT_Archetype_*`. `Tools/unreal/m2s2_creature_data.py` calls it, in the editor or headless.
- **At runtime there is one source:** the loaded data asset. No separate balance Data Table that could disagree with it.
- **The importer never touches a species' visuals or an archetype's clips** (placeholder art is local only, M2 S3).

**Names are a CSV string table.**
- `Content/Localization/StringTables/PTCreatures.csv` (keys `Species.<Key>`, `Move.<Key>`) is registered with
  `LOCTABLE_FROMFILE_GAME`.
- The C++ only builds the key, so no species name appears in code. It is staged as a plain file
  (`DirectoriesToAlwaysStageAsUFS`).

**The catalog reads ids without loading.**
- `SpeciesId`/`MoveId` are `AssetRegistrySearchable`.
- `UPTCreatureDataSubsystem` maps id → `FPrimaryAssetId` from the registry (types `PTSpecies`, `PTMove`, `PTArchetype`
  in `[/Script/Engine.AssetManagerSettings]`).
- Loading is always asynchronous through the Asset Manager.
- A creature asks for its species at BeginPlay and builds its attributes when it arrives. This replaces M1's synchronous
  load.

**The record (`FPTCreatureInstance`):**
- identity: InstanceId (server GUID), species, form, skin, nickname;
- state: current HP/MP, shiny;
- quality: Potential[6] and Enhancement[5];
- moves: EquippedMoves[6], TaughtMoves and **MoveProgress** (reserved for skill points, `ideias-backlog.md` #2);
- items: held item, mega stone;
- origin: origin, original trainer, caught-at, ball;
- binding.

There is no level and no XP.

**The team** is `UPTCreatureTeamComponent` on the PlayerState: an `FFastArraySerializer` of up to `MaxTeamSize`
records, `COND_OwnerOnly`, written only by the server.

**The F6 layers from the record:**
- `UPTGE_Layer_Potential` and `UPTGE_Layer_Enhancement` (SetByCaller per attribute, the TrainerLevel pattern);
- their numbers are in `UPTCreatureSettings`.

**The archetype's animation slots** are an array of (slot, clip) plus a separate **IdleBreaks** list. An array, not a
map, so editor scripts can write it.

**Validation:**
- each class's `IsDataValid` checks the asset itself;
- `UPTCreatureDataValidator` (PTEditor) checks across assets: unique ids, moves and evolutions that exist, names in the
  string table.

## Alternatives considered
| Alternative | Why not |
|---|---|
| Data asset + a separate balance Data Table (the book) | Two runtime sources for one species; they can drift. The CSV already is the "spreadsheet you balance in"; the importer turns it into one asset. |
| Our own id sequence for species | Dex numbers are already stable and unique, and anyone can check them. Forms get their own field, so nothing needs a second id. |
| Names as FText properties on the assets | Possible, but the CSV string table keeps all names in one editable file and one localization source. |
| Writing the assets from Python | The Python API is awkward with gameplay tags and nested structs (and turns a bool return with out parameters into "outputs or None"). A C++ importer is direct and testable; Python only calls it. |
| Loading all species at start | Fine for 3 species, wrong for 150 on a phone (Vol. 2 ch. 4.4). The catalog costs nothing until something asks. |

## Consequences
- **Positive:**
  - A new species or move is a CSV row and a re-run of the script.
  - The record is complete from day one.
  - Clients get their team and nothing else.
  - No synchronous load remains on the creature path.
- **Negative / costs:**
  - A creature's attributes arrive a moment after it spawns (asynchronous load). Systems that need them wait for
    `APTCreatureCharacter::IsSpeciesApplied`.
  - The species names are committed in the private repo's CSVs (fan project; `colaboracao.md` §5: original designs
    before any paid model).
- **Follow-ups:**
  - **M2 S3:** a local override map gives species their placeholder visuals without touching these assets.
  - **M2 S5:** release from a record (`InitFromRecord`), the partner trainer-level layer.
  - **M3:** item ids.
  - **M5:** persistence of records, with `OriginalTrainerId` filled.
- **Guards:**
  - `PT.Gameplay.Creature.RecordRoundTrip`, `.LayerOrder` and `.TeamReplication`;
  - `PT.Editor.Data.CreatureValidator` and `.CreatureCsv`;
  - `PT.Editor.Content.CreatureData`;
  - battery step 2.1 Team.
