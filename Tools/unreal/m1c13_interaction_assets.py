"""Stage C13 assets: the sign and chest Blueprint shells, the interaction HUD wiring, and the test objects in L_Dev.

Idempotent: the Blueprints are created once and re-configured on every run; the placed actors carry the tag
"PT_C13Generated" and are deleted and placed again on each run. Hand-placed actors are left alone.
Run inside the editor (Output Log > Python):  py "C:/games/TamerOnline/Tools/unreal/m1c13_interaction_assets.py"
Needs the C13 C++ (APTSignActor, APTChestActor, UPTInteractionWidget) built. See ADR-008, docs/gdd/interacao.md.
"""
import unreal

INTERACTION_DIR = "/Game/TamerOnline/Interaction"
SIGN_BP = f"{INTERACTION_DIR}/BP_PT_Sign"
CHEST_BP = f"{INTERACTION_DIR}/BP_PT_Chest"
CONTROLLER_BP = "/Game/TamerOnline/Core/BP_PTPlayerController"
INTERACTION_WIDGET = "/Script/PTUI.PTInteractionWidget"
MAP_PATH = "/Game/TamerOnline/Maps/L_Dev"

# Placeholder meshes: the engine cube (100 cm, pivot at the centre). Sizes in cm.
CUBE = "/Engine/BasicShapes/Cube"
MATERIAL = "/Engine/BasicShapes/BasicShapeMaterial"  # m2s4_creature_assets.py then dresses the sign and the chest in M_PT_Prop instances (S4c)

TAG = "PT_C13Generated"
# (label, Blueprint, x, y). Yaw 180: the front (+X, where the interaction point is) faces the PlayerStarts at x = 0.
# The sign and the chest stand side by side in front of PlayerStart_2 (focus and switching); the far chest is for
# the click-to-walk check and PTTestInteractFarthest. All clear of the fadeable props and Creature_SelectTest.
PLACED = [
    ("Sign_Dev", SIGN_BP, 400.0, -150.0),
    ("Chest_Dev", CHEST_BP, 400.0, 150.0),
    ("Chest_Far", CHEST_BP, 1500.0, -400.0),
]
YAW = 180.0

eal = unreal.EditorAssetLibrary
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


def log(msg):
    unreal.log(f"[PT] {msg}")


def error(msg):
    unreal.log_error(f"[PT] {msg}")


def load_or_create_bp(path, parent_class):
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent_class)
    folder, name = path.rsplit("/", 1)
    bp = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.Blueprint, factory)
    if bp is None:
        raise RuntimeError(f"[PT] could not create {path}")
    log(f"created {path}")
    return bp


def set_box(component, size_x, size_y, size_z, z):
    """A cube of this size (cm) with its base at z - size_z / 2, centred on the actor."""
    component.set_editor_property("static_mesh", eal.load_asset(CUBE))
    component.set_material(0, eal.load_asset(MATERIAL))
    component.set_editor_property("relative_scale3d", unreal.Vector(size_x / 100.0, size_y / 100.0, size_z / 100.0))
    component.set_editor_property("relative_location", unreal.Vector(0.0, 0.0, z))


def save_bp(bp, path):
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    eal.save_asset(path, only_if_is_dirty=False)


# --- 1. Blueprint shells (C++ does, Blueprint configures) ---------------------------------------------
def build_sign():
    bp = load_or_create_bp(SIGN_BP, unreal.PTSignActor)
    cdo = unreal.get_default_object(bp.generated_class())
    set_box(cdo.get_editor_property("mesh"), 10.0, 80.0, 160.0, 80.0)  # a slab standing on the floor
    save_bp(bp, SIGN_BP)
    log("BP_PT_Sign: 10 x 80 x 160 cm slab (text: PTWorld Sign.Default unless set on the instance)")
    return bp


def build_chest():
    bp = load_or_create_bp(CHEST_BP, unreal.PTChestActor)
    cdo = unreal.get_default_object(bp.generated_class())
    set_box(cdo.get_editor_property("base"), 80.0, 100.0, 50.0, 25.0)
    set_box(cdo.get_editor_property("lid"), 80.0, 100.0, 10.0, 55.0)
    save_bp(bp, CHEST_BP)
    log("BP_PT_Chest: 80 x 100 x 50 cm box with a 10 cm lid")
    return bp


# --- 2. BP_PTPlayerController: the interaction HUD -------------------------------------------------------
def wire_controller():
    bp = eal.load_asset(CONTROLLER_BP)
    widget_class = unreal.load_class(None, INTERACTION_WIDGET)
    if not bp or not widget_class:
        raise RuntimeError("[PT] BP_PTPlayerController or PTInteractionWidget not found; build the C13 C++ and restart the editor")
    cdo = unreal.get_default_object(bp.generated_class())
    cdo.set_editor_property("interaction_widget_class", widget_class)
    eal.save_asset(CONTROLLER_BP, only_if_is_dirty=False)
    log("BP_PTPlayerController.InteractionWidgetClass = PTInteractionWidget")


# --- 3. L_Dev: the test objects --------------------------------------------------------------------------
def open_map():
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if world is None or world.get_path_name().split(".")[0] != MAP_PATH:
        if not level_sub.load_level(MAP_PATH):
            raise RuntimeError(f"[PT] could not load {MAP_PATH}")


def place_objects(blueprints):
    removed = 0
    for actor in actors_sub.get_all_level_actors():
        if actor.actor_has_tag(TAG):
            actors_sub.destroy_actor(actor)
            removed += 1
    if removed:
        log(f"removed {removed} actors from the previous run")

    for label, bp_path, x, y in PLACED:
        actor = actors_sub.spawn_actor_from_class(blueprints[bp_path].generated_class(), unreal.Vector(x, y, 0.0),
                                                  unreal.Rotator(roll=0.0, pitch=0.0, yaw=YAW))
        actor.set_actor_label(label)
        actor.set_folder_path("M1/Interaction")
        actor.tags = list(actor.tags) + [TAG]
        log(f"placed {label} at ({x:.0f}, {y:.0f})")


def rebuild_navigation():
    # The chests and the sign block the navmesh; clients load the saved one (ADR-002).
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    unreal.SystemLibrary.execute_console_command(world, "RebuildNavigation")


def main():
    blueprints = {SIGN_BP: build_sign(), CHEST_BP: build_chest()}
    wire_controller()
    open_map()
    place_objects(blueprints)
    rebuild_navigation()
    if not level_sub.save_current_level():
        error(f"could not save {MAP_PATH}")
        return
    log("C13 interaction assets done")


main()
