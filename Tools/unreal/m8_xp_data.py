"""M8: the trainer's experience curve, from Tools/unreal/data/trainer_xp.csv (docs/gdd/progressao.md).

Writes /Game/TamerOnline/Data/Progression/CT_PT_TrainerXp: the row "XpToNext" (x = level, value = experience from that level
to the next), linear between the levels written in the CSV. Edit the CSV and run this again; never edit the asset.
The path must match DefaultGame.ini [/Script/PTGameplay.PTProgressionSettings] TrainerXpCurve.

Idempotent. Headless:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m8_xp_data.py" -unattended -nullrhi
"""
import os

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
CURVE_CSV = os.path.join(PROJECT_DIR, "Tools", "unreal", "data", "trainer_xp.csv")
PROGRESSION_DIR = "/Game/TamerOnline/Data/Progression"
CURVE_NAME = "CT_PT_TrainerXp"
CURVE_PATH = f"{PROGRESSION_DIR}/{CURVE_NAME}"

eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[PT] {msg}")


def enum_value(enum_cls, *names):
    for name in names:
        if hasattr(enum_cls, name):
            return getattr(enum_cls, name)
    raise AttributeError(f"{enum_cls} has none of {names}")


def main():
    with open(CURVE_CSV, encoding="utf-8") as source:
        header, row = [line.strip().split(",") for line in source.read().strip().splitlines()[:2]]
    levels = [int(value) for value in header[1:]]
    needs = [float(value) for value in row[1:]]
    if row[0] != "XpToNext" or levels != sorted(levels) or levels[0] != 1 or any(b < a for a, b in zip(needs, needs[1:])) or needs[0] <= 0:
        unreal.log_error(f"[PT] {CURVE_CSV}: one row 'XpToNext', levels rising from 1, values rising from above 0")
        log("RESULT: FAILED")
        return
    settings = unreal.CSVImportSettings()
    settings.set_editor_property("import_type", enum_value(unreal.CSVImportType, "ECSV_CURVE_TABLE", "ECSV_CurveTable"))
    settings.set_editor_property("import_curve_interp_mode", enum_value(unreal.RichCurveInterpMode, "RCIM_LINEAR", "RCIM_Linear"))
    factory = unreal.CSVImportFactory()
    factory.set_editor_property("automated_import_settings", settings)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", CURVE_CSV)
    task.set_editor_property("destination_path", PROGRESSION_DIR)
    task.set_editor_property("destination_name", CURVE_NAME)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    task.set_editor_property("factory", factory)
    asset_tools.import_asset_tasks([task])
    curve = eal.load_asset(CURVE_PATH) if eal.does_asset_exist(CURVE_PATH) else None
    if not isinstance(curve, unreal.CurveTable):
        unreal.log_error(f"[PT] the import of {CURVE_CSV} did not make a CurveTable at {CURVE_PATH}")
        log("RESULT: FAILED")
        return
    total = 0.0
    for level in range(1, levels[-1]):
        # the same straight line between keys the game evaluates
        for (l0, n0), (l1, n1) in zip(zip(levels, needs), zip(levels[1:], needs[1:])):
            if l0 <= level <= l1:
                total += n0 + (n1 - n0) * (level - l0) / (l1 - l0)
                break
    log(f"{CURVE_PATH}: levels {levels[0]} to {levels[-1]}, {needs[0]:.0f} experience for the first level, about {total:,.0f} in all")
    log("RESULT: OK")


main()
