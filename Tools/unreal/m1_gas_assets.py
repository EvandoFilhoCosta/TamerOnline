"""Stage 3a assets: trainer level curve and the trainer's base attribute data (ADR-004, ADR-005, ADR-011).
Creature data moved to Tools/unreal/m2s2_creature_data.py (M2 S2, ADR-012).

Idempotent: the curve table is (re)imported from its CSV every run; the data assets are created once and re-configured
on every run. The one deletion: a base stats asset of the wrong class is replaced at the same path (M2 S1 gave the
trainer its own defensive-only class, UPTTrainerBaseData; ADR-011).
Run inside the editor (Output Log > Python):  py "C:/games/TamerOnline/Tools/unreal/m1_gas_assets.py"
Needs the C++ built (UPTTrainerBaseData, UPTProgressionSettings).

The paths below must match DefaultGame.ini [/Script/PTGameplay.PTProgressionSettings]; the script checks that.
"""
import os
import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
CURVE_CSV = os.path.join(PROJECT_DIR, "Tools", "unreal", "data", "trainer_level.csv")

PROGRESSION_DIR = "/Game/TamerOnline/Data/Progression"
CURVE_NAME = "CT_PT_TrainerLevel"
CURVE_PATH = f"{PROGRESSION_DIR}/{CURVE_NAME}"

ATTRIBUTES_DIR = "/Game/TamerOnline/Data/Attributes"
TRAINER_STATS_PATH = f"{ATTRIBUTES_DIR}/DA_PT_TrainerBaseStats"

# Base values (the first attribute layer). Placeholders until the design numbers exist. Creatures get theirs from species
# data (M2 S2, Tools/unreal/m2s2_creature_data.py). The trainer is defensive only (combate.md section 7, ADR-011):
# no MP, no Attack/SpAttack/Speed/Accuracy. Trainer MoveSpeed 600: the faster pace, which plays BS_Idle_Walk_Run's jog
# sample (600). Design choice (2026-09-30): it replaces the earlier 400 walking pace. No sprint key; faster still comes from
# progression, items and mounts (layers). Defense 12 and SpDefense 14 (2026-10-03, PROVISIONAL; 20 -> 12 -> 24 -> 12/14): calibrated so
# an uncovered level-1 trainer falls in ~8 / 6 / 4 s to a basic / middle / final creature (combate.md section 10).
TRAINER_BASE = {
    "max_health": 1500.0,  # x10 with every health pool (ADR-025 section 11)
    "defense": 12.0, "sp_defense": 14.0, "evasion": 100.0, "move_speed": 600.0,
}

eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[PT] {msg}")


def warn(msg):
    unreal.log_warning(f"[PT] {msg}")


def error(msg):
    unreal.log_error(f"[PT] {msg}")


def split(path):
    return path.rsplit("/", 1)


# --- 1. CT_PT_TrainerLevel: (re)import from the CSV, linear between the level keys --------------------------------
def enum_value(enum_cls, *names):
    for name in names:
        if hasattr(enum_cls, name):
            return getattr(enum_cls, name)
    raise AttributeError(f"{enum_cls} has none of {names}")


def import_curve():
    if not os.path.isfile(CURVE_CSV):
        error(f"{CURVE_CSV} not found")
        return None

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
        error(f"import of {CURVE_CSV} did not produce a CurveTable at {CURVE_PATH}")
        return None
    rows = unreal.DataTableFunctionLibrary.get_curve_table_row_names(curve)
    log(f"{CURVE_PATH}: imported {len(rows)} rows from {os.path.basename(CURVE_CSV)} ({', '.join(str(r) for r in rows)})")
    return curve


# --- 2. Base attribute data assets --------------------------------------------------------------------------------
def build_base_stats(path, values, data_class):
    data = eal.load_asset(path) if eal.does_asset_exist(path) else None
    if data is not None and not isinstance(data, data_class):
        # The trainer asset moved to its own class (M2 S1, ADR-011); its config path stays the same.
        log(f"{path} is a {data.get_class().get_name()}, expected {data_class.static_class().get_name()}: replacing it")
        data = None
        # In 5.8, delete_asset can return True and still leave the package (seen headless in M2 S1), and create_asset
        # then refuses the path ("already exists"). Check, and say what to do instead of failing later.
        if not eal.delete_asset(path) or eal.does_asset_exist(path):
            error(f"could not delete {path}: close the editor, delete its .uasset file by hand, then run this again")
            return None
    if data is None:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", data_class)
        folder, name = split(path)
        data = asset_tools.create_asset(name, folder, data_class, factory)
        if data is None:
            error(f"could not create {path}")
            return None
        log(f"created {path}")

    base = data.get_editor_property("base")
    for key, value in values.items():
        base.set_editor_property(key, value)
    data.set_editor_property("base", base)
    eal.save_asset(path, only_if_is_dirty=False)
    log(f"{path}: MaxHealth {values['max_health']}, MoveSpeed {values['move_speed']}")
    return data


# --- 4. Check the config points at these assets -------------------------------------------------------------------
# The trainer has no Blueprint wiring: APTPlayerState reads TrainerBaseStats and TrainerLevelCurve from
# UPTProgressionSettings (DefaultGame.ini [/Script/PTGameplay.PTProgressionSettings]). This step only verifies them.
def check_config_asset(settings_class_path, cpp_property, expected_path):
    """Logs whether a developer-settings soft reference (DefaultGame.ini) points at expected_path.

    Settings classes without BlueprintType have no Python wrapper of their own: the default object comes back as a plain
    unreal.DeveloperSettings, which can't translate a Python name like 'trainer_base_stats'. get_editor_property with the
    C++ name ('TrainerBaseStats') finds the property directly (PyWrapperObject.cpp, FindEditorPropertyImpl), and a soft
    reference is returned loaded (PyConversion.cpp, LoadObjectPropertyValue), or None if it is empty or the asset is
    missing. Every warning here is a real config problem.
    """
    settings_class = unreal.load_class(None, settings_class_path)
    if settings_class is None:
        warn(f"class {settings_class_path} not found; build the C++ and restart the editor")
        return
    name = f"{settings_class_path.rsplit('.', 1)[1]}.{cpp_property}"
    value = unreal.get_default_object(settings_class).get_editor_property(cpp_property)
    if value is None:
        warn(f"{name} is empty or its asset is missing; expected '{expected_path}' (DefaultGame.ini)")
    elif value.get_path_name() != expected_path:
        warn(f"{name} is '{value.get_path_name()}', expected '{expected_path}' (DefaultGame.ini)")
    else:
        log(f"{name} -> {expected_path}")


def check_settings():
    # The trainer's wiring is config (UPTProgressionSettings), not a Blueprint.
    settings = "/Script/PTGameplay.PTProgressionSettings"
    check_config_asset(settings, "TrainerBaseStats", f"{TRAINER_STATS_PATH}.{split(TRAINER_STATS_PATH)[1]}")
    check_config_asset(settings, "TrainerLevelCurve", f"{CURVE_PATH}.{CURVE_NAME}")


def main():
    import_curve()
    build_base_stats(TRAINER_STATS_PATH, TRAINER_BASE, unreal.PTTrainerBaseData)
    check_settings()
    log("Stage 3a GAS assets done")


main()
