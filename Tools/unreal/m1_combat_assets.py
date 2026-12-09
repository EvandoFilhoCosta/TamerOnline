"""Stage 3b assets: type chart table, in-place death montage, vitals bar and death wiring (ADR-006).

Idempotent: the type chart is (re)imported from its CSV every run; the in-place sequence and the montage are created
once and re-configured on every run; Blueprint defaults are set every run.
The only deletion: a death montage that plays anything other than the in-place sequence is deleted and rebuilt at the
same path (Python can't edit a montage's segments), as in m1_net_emote_assets.py.
Run inside the editor (Output Log > Python):  py "C:/games/TamerOnline/Tools/unreal/m1_combat_assets.py"
Needs the Stage 3b C++ built (FPTTypeMatchupRow, UPTVitalBarWidget, APTCharacterBase.VitalBar / DeathMontage).
Classes and structs are loaded by path, never through unreal.<Name> (not every type has a Python wrapper).
"""
import os
import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
TYPE_CHART_CSV = os.path.join(PROJECT_DIR, "Tools", "unreal", "data", "type_chart.csv")

COMBAT_DATA_DIR = "/Game/TamerOnline/Data/Combat"
TYPE_CHART_NAME = "DT_PT_TypeChart"
TYPE_CHART_PATH = f"{COMBAT_DATA_DIR}/{TYPE_CHART_NAME}"
TYPE_ROW_STRUCT = "/Script/PTGameplay.PTTypeMatchupRow"

ANIM_DIR = "/Game/TamerOnline/Combat/Anims"
# Placeholder death: the mannequin's front death. It may have root motion, so the montage plays an in-place copy
# (root motion off, root locked to the reference pose). The engine asset is never modified.
DEATH_SOURCE = "/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01"
DEATH_INPLACE_PATH = f"{ANIM_DIR}/AS_PT_Death_InPlace"
DEATH_MONTAGE_PATH = f"{ANIM_DIR}/AM_PT_Death"
FALLBACK_SKELETON = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
BLEND_IN = 0.15

VITAL_BAR_WIDGET = "/Script/PTUI.PTVitalBarWidget"
TRAINER_BP = "/Game/TamerOnline/Core/BP_Trainer"
CREATURE_BP = "/Game/TamerOnline/Core/BP_Creature_Base"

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


def enum_value(enum_cls, *names):
    for name in names:
        if hasattr(enum_cls, name):
            return getattr(enum_cls, name)
    raise AttributeError(f"{enum_cls} has none of {names}")


# --- 1. DT_PT_TypeChart: (re)import from the CSV ----------------------------------------------------------------
def import_type_chart():
    if not os.path.isfile(TYPE_CHART_CSV):
        error(f"{TYPE_CHART_CSV} not found")
        return None
    row_struct = unreal.load_object(None, TYPE_ROW_STRUCT)
    if row_struct is None:
        error(f"{TYPE_ROW_STRUCT} not found; build the Stage 3b C++ and restart the editor")
        return None

    settings = unreal.CSVImportSettings()
    settings.set_editor_property("import_type", enum_value(unreal.CSVImportType, "ECSV_DATA_TABLE", "ECSV_DataTable"))
    settings.set_editor_property("import_row_struct", row_struct)
    factory = unreal.CSVImportFactory()
    factory.set_editor_property("automated_import_settings", settings)

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", TYPE_CHART_CSV)
    task.set_editor_property("destination_path", COMBAT_DATA_DIR)
    task.set_editor_property("destination_name", TYPE_CHART_NAME)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    task.set_editor_property("factory", factory)
    asset_tools.import_asset_tasks([task])

    table = eal.load_asset(TYPE_CHART_PATH) if eal.does_asset_exist(TYPE_CHART_PATH) else None
    if not isinstance(table, unreal.DataTable):
        error(f"import of {TYPE_CHART_CSV} did not produce a DataTable at {TYPE_CHART_PATH}")
        return None
    rows = unreal.DataTableFunctionLibrary.get_data_table_row_names(table)
    log(f"{TYPE_CHART_PATH}: imported {len(rows)} matchups from {os.path.basename(TYPE_CHART_CSV)}")
    return table


# --- 2. AS_PT_Death_InPlace + AM_PT_Death ------------------------------------------------------------------------
def build_inplace_anim(source_path, target_path):
    anim = eal.load_asset(target_path) if eal.does_asset_exist(target_path) else None
    if anim is None:
        if not eal.does_asset_exist(source_path):
            error(f"{source_path} not found")
            return None
        anim = eal.duplicate_asset(source_path, target_path)
        if anim is None:
            error(f"could not duplicate {source_path} to {target_path}")
            return None
        log(f"created {target_path} from {source_path}")

    anim.set_editor_property("enable_root_motion", False)
    anim.set_editor_property("force_root_lock", True)
    anim.set_editor_property("root_motion_root_lock", enum_value(unreal.RootMotionRootLock, "REF_POSE", "RefPose"))
    eal.save_asset(target_path, only_if_is_dirty=False)
    log(f"{target_path}: root motion off, root locked to the reference pose")
    return anim


def montage_source(montage):
    try:
        tracks = montage.get_editor_property("slot_anim_tracks")
        segments = tracks[0].get_editor_property("anim_track").get_editor_property("anim_segments")
        return segments[0].get_editor_property("anim_reference")
    except Exception:
        return None


def build_death_montage(anim):
    montage = eal.load_asset(DEATH_MONTAGE_PATH) if eal.does_asset_exist(DEATH_MONTAGE_PATH) else None
    if montage is not None:
        source = montage_source(montage)
        if source is None or source.get_path_name() != anim.get_path_name():
            log(f"{DEATH_MONTAGE_PATH} plays {source.get_name() if source else 'nothing'}; rebuilding it from {anim.get_name()}")
            if not eal.delete_asset(DEATH_MONTAGE_PATH):
                error(f"could not delete {DEATH_MONTAGE_PATH}; delete it by hand and run again")
                return None
            montage = None
    if montage is None:
        skeleton = None
        try:
            skeleton = anim.get_editor_property("skeleton")
        except Exception:
            pass
        skeleton = skeleton or eal.load_asset(FALLBACK_SKELETON)
        factory = unreal.AnimMontageFactory()
        factory.set_editor_property("target_skeleton", skeleton)
        factory.set_editor_property("source_animation", anim)
        folder, name = split(DEATH_MONTAGE_PATH)
        montage = asset_tools.create_asset(name, folder, unreal.AnimMontage, factory)
        if montage is None:
            error(f"could not create {DEATH_MONTAGE_PATH}")
            return None
        log(f"created {DEATH_MONTAGE_PATH} from {anim.get_name()}")

    # Hold the last pose until the body is replaced at respawn.
    montage.set_editor_property("enable_auto_blend_out", False)
    try:
        blend = montage.get_editor_property("blend_in")
        blend.set_editor_property("blend_time", BLEND_IN)
        montage.set_editor_property("blend_in", blend)
    except Exception as exc:
        warn(f"could not set blend_in on the death montage ({exc})")
    eal.save_asset(DEATH_MONTAGE_PATH, only_if_is_dirty=False)
    return montage


# --- 3. Blueprint wiring -------------------------------------------------------------------------------------------
def wire_body(bp_path, widget_class, death_montage=None):
    bp = eal.load_asset(bp_path)
    if not bp:
        error(f"{bp_path} not found")
        return
    cdo = unreal.get_default_object(bp.generated_class())
    vital_bar = cdo.get_editor_property("vital_bar")
    if vital_bar is None:
        error(f"{bp_path} has no VitalBar component; build the Stage 3b C++ and restart the editor")
        return
    vital_bar.set_editor_property("widget_class", widget_class)
    if death_montage is not None:
        cdo.set_editor_property("death_montage", death_montage)
    eal.save_asset(bp_path, only_if_is_dirty=False)
    log(f"{split(bp_path)[1]}: VitalBar.WidgetClass = {widget_class.get_name()}"
        + (f", DeathMontage = {death_montage.get_name()}" if death_montage else ""))


# --- 4. Check the config points at the table ----------------------------------------------------------------------
def check_config_asset(settings_class_path, cpp_property, expected_path):
    """Logs whether a developer-settings soft reference (DefaultGame.ini) points at expected_path.

    Settings classes without BlueprintType have no Python wrapper of their own: the default object comes back as a plain
    unreal.DeveloperSettings, which can't translate a Python name like 'type_chart'. get_editor_property with the C++
    name ('TypeChart') finds the property directly (PyWrapperObject.cpp, FindEditorPropertyImpl), and a soft reference
    is returned loaded (PyConversion.cpp, LoadObjectPropertyValue), or None if it is empty or the asset is missing.
    Every warning here is a real config problem.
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
    check_config_asset("/Script/PTGameplay.PTCombatSettings", "TypeChart", f"{TYPE_CHART_PATH}.{TYPE_CHART_NAME}")


def main():
    import_type_chart()

    anim = build_inplace_anim(DEATH_SOURCE, DEATH_INPLACE_PATH)
    montage = build_death_montage(anim) if anim else None

    widget_class = unreal.load_class(None, VITAL_BAR_WIDGET)
    if widget_class is None:
        error(f"{VITAL_BAR_WIDGET} not found; build the Stage 3b C++ and restart the editor")
    else:
        wire_body(TRAINER_BP, widget_class, montage)
        wire_body(CREATURE_BP, widget_class)

    check_settings()
    log("Stage 3b combat assets done")


main()
