"""M2 S2 assets: creature data from the spreadsheets (ADR-012, docs/gdd/criaturas.md).

Idempotent. Run it after editing the CSVs:
- in the editor (Output Log > Python):  py "C:/games/TamerOnline/Tools/unreal/m2s2_creature_data.py"
- or headless, editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m2s2_creature_data.py" -unattended -nullrhi

What it does:
1. UPTCreatureDataImporter (PTEditor, C++) reads Tools/unreal/data/species.csv, species_moves.csv and moves.csv and
   creates or updates DA_PT_Species_*, DA_PT_Move_* and DA_PT_Archetype_* under /Game/TamerOnline/Data/Creatures.
2. BP_Creature_Base gets SpeciesId (the test creature in L_Dev is a species from the data).
3. The one deletion (approved for M2 S2): DA_PT_CreatureBaseStats_Test, which species data replaces. The script checks
   that it is really gone; 5.8 can report a headless delete as done and keep the file (M2 S1).
Validation: each asset's IsDataValid plus the cross-asset checks (unique ids, moves, evolutions, names) run in the editor
validator (Tools > Validate Data) and in the PT.Editor.Content.CreatureData test.
"""
import os
import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
DATA_DIR = os.path.join(PROJECT_DIR, "Tools", "unreal", "data")

CREATURE_BP = "/Game/TamerOnline/Core/BP_Creature_Base"
TEST_CREATURE_SPECIES = 4  # the test creature of L_Dev: a species id from species.csv
OLD_CREATURE_STATS = "/Game/TamerOnline/Data/Attributes/DA_PT_CreatureBaseStats_Test"

eal = unreal.EditorAssetLibrary


def log(msg):
    unreal.log(f"[PT] {msg}")


def error(msg):
    unreal.log_error(f"[PT] {msg}")


def import_data():
    report = unreal.PTCreatureDataImporter.import_creature_data(DATA_DIR)
    ok = True
    for line in report.splitlines():
        if line.startswith("ERROR"):
            ok = False
            error(line)
        else:
            log(line)
    if not ok:
        error("creature data import failed; fix the CSVs above and run again")
    return ok


def wire_creature():
    bp = eal.load_asset(CREATURE_BP)
    if not bp:
        error(f"{CREATURE_BP} not found")
        return
    cdo = unreal.get_default_object(bp.generated_class())
    cdo.set_editor_property("species_id", TEST_CREATURE_SPECIES)
    # Saving also drops the old BaseStats value (the property was removed in M2 S2).
    eal.save_asset(CREATURE_BP, only_if_is_dirty=False)
    log(f"BP_Creature_Base.SpeciesId = {TEST_CREATURE_SPECIES}")


def delete_old_stats():
    if not eal.does_asset_exist(OLD_CREATURE_STATS):
        log(f"{OLD_CREATURE_STATS}: already gone")
        return
    if not eal.delete_asset(OLD_CREATURE_STATS) or eal.does_asset_exist(OLD_CREATURE_STATS):
        error(f"could not delete {OLD_CREATURE_STATS}: close the editor, delete its .uasset file by hand, then run this again")
        return
    log(f"deleted {OLD_CREATURE_STATS}")


def main():
    if not import_data():
        return
    wire_creature()
    delete_old_stats()
    log("M2 S2 creature data done")


main()
