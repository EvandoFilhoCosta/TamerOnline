"""Stage 1b assets: the click-to-move marker shell, the controller wiring and (until 2026-10-10) a creature in L_Dev to test selection, now removed.

Idempotent: BP_ClickMarker is created once and re-configured on every run; the test creature carries the tag
"PT_M1bGenerated" and is moved back into place instead of being spawned again.
Run inside the editor (Output Log > Python):  py "C:/games/TamerOnline/Tools/unreal/m1b_click_to_move_assets.py"
Needs the Stage 1b C++ (APTClickMarker, UPTClickToMoveComponent) built. See ADR-002, "Mouse cursor and click-to-move".
"""
import unreal

CORE_DIR = "/Game/TamerOnline/Core"
MARKER_BP = f"{CORE_DIR}/BP_ClickMarker"
CONTROLLER_BP = f"{CORE_DIR}/BP_PTPlayerController"
CREATURE_BP = f"{CORE_DIR}/BP_Creature_Base"
MAP_PATH = "/Game/TamerOnline/Maps/L_Dev"

MARKER_MESH = "/Engine/BasicShapes/Cylinder"
MARKER_MATERIAL = "/Engine/BasicShapes/BasicShapeMaterial"
# The engine cylinder is 100 cm wide and 100 cm tall, pivot at the centre: a flat disc about 40 cm across.
MARKER_SCALE = unreal.Vector(0.4, 0.4, 0.02)

TAG = "PT_M1bGenerated"
CREATURE_LABEL = "Creature_SelectTest"
# Clear of the PlayerStarts (x = 0), the fadeable props, the sign and the chest (M2 S4: Tab cycles creatures only, so it
# must not stand next to the interactables the battery faces in 1.7), on the floor's navmesh.
CREATURE_LOCATION = unreal.Vector(-1000.0, 1400.0, 100.0)

eal = unreal.EditorAssetLibrary
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


def log(msg):
    unreal.log(f"[PT] {msg}")


def error(msg):
    unreal.log_error(f"[PT] {msg}")


# --- 1. BP_ClickMarker: config shell of APTClickMarker ------------------------------------------------
def build_marker():
    bp = eal.load_asset(MARKER_BP) if eal.does_asset_exist(MARKER_BP) else None
    if bp is None:
        factory = unreal.BlueprintFactory()
        factory.set_editor_property("parent_class", unreal.PTClickMarker)
        folder, name = MARKER_BP.rsplit("/", 1)
        bp = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.Blueprint, factory)
        if bp is None:
            error(f"could not create {MARKER_BP}")
            return None
        log(f"created {MARKER_BP}")

    cdo = unreal.get_default_object(bp.generated_class())
    mesh_comp = cdo.get_editor_property("mesh")
    mesh_comp.set_editor_property("static_mesh", eal.load_asset(MARKER_MESH))
    mesh_comp.set_material(0, eal.load_asset(MARKER_MATERIAL))
    mesh_comp.set_editor_property("relative_scale3d", MARKER_SCALE)

    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    eal.save_asset(MARKER_BP, only_if_is_dirty=False)
    log(f"BP_ClickMarker: {MARKER_MESH} scaled {MARKER_SCALE}")
    return bp


# --- 2. BP_PTPlayerController: ClickToMove.MarkerClass --------------------------------------------------
def wire_controller(marker_bp):
    bp = eal.load_asset(CONTROLLER_BP)
    if not bp:
        error(f"{CONTROLLER_BP} not found")
        return
    cdo = unreal.get_default_object(bp.generated_class())
    click_to_move = cdo.get_editor_property("click_to_move")
    if click_to_move is None:
        error("BP_PTPlayerController has no ClickToMove component; rebuild the C++ (Stage 1b) and restart the editor")
        return
    click_to_move.set_editor_property("marker_class", marker_bp.generated_class())
    eal.save_asset(CONTROLLER_BP, only_if_is_dirty=False)
    log(f"BP_PTPlayerController.ClickToMove.MarkerClass = {marker_bp.get_name()}")


# --- 3. L_Dev: one creature to test selection ----------------------------------------------------------
def open_map():
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if world is None or world.get_path_name().split(".")[0] != MAP_PATH:
        if not level_sub.load_level(MAP_PATH):
            raise RuntimeError(f"could not load {MAP_PATH}")


def remove_creature():
    """The M1 test creature is retired (2026-10-10): real wild creatures and PTSpawnCreature do its job. Removes it."""
    existing = [a for a in actors_sub.get_all_level_actors() if a.actor_has_tag(TAG) and a.get_actor_label() == CREATURE_LABEL]
    for actor in existing:
        actors_sub.destroy_actor(actor)
    log(f"{CREATURE_LABEL}: {len(existing)} removed from the map" if existing else f"{CREATURE_LABEL} is not in the map")


def main():
    marker_bp = build_marker()
    if marker_bp:
        wire_controller(marker_bp)
    open_map()
    remove_creature()
    if not level_sub.save_current_level():
        error(f"could not save {MAP_PATH}")
        return
    log("Stage 1b assets done")


main()
