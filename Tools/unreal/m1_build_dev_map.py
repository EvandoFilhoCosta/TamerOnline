"""Builds the M1 dev map L_Dev and wires the controller shell to the input config.

Idempotent: every actor it places has the tag "PT_M1Generated"; those are deleted and placed again on each run.
Hand-placed actors (without the tag) are left alone.
Run inside the editor (Output Log > Python):  py "C:/games/TamerOnline/Tools/unreal/m1_build_dev_map.py"
Layout follows Vol. 1 ch. 9 (docs/prompts/M1-ch09-11.md, Stage 1) and ADR-002.
"""
import unreal

MAP_PATH = "/Game/TamerOnline/Maps/L_Dev"
CONTROLLER_BP = "/Game/TamerOnline/Core/BP_PTPlayerController"
INPUT_CONFIG = "/Game/TamerOnline/Input/DA_PT_InputConfig"
FADEABLE_PROP_BP = "/Game/TamerOnline/Core/BP_PT_FadeableProp"
FLOOR_MESH = "/Engine/BasicShapes/Cube"
FLOOR_MATERIAL = "/Engine/EngineMaterials/WorldGridMaterial"

TAG = "PT_M1Generated"
FLOOR_SIZE_CM = 4000.0  # ~40 x 40 m
FLOOR_THICKNESS_CM = 20.0
SHADOW_DISTANCE_CM = 5000.0  # short: the top-down camera sees ~20-30 m
SHADOW_CASCADES = 2

# The camera sits behind the trainer on -X (arm yaw 0, pitch -52, length 1300-1900). A prop on -X, close to a
# PlayerStart and taller than the camera ray at that point, blocks the view and must fade.
PLAYER_STARTS = [(0.0, -600.0), (0.0, 0.0), (0.0, 600.0)]
# (x, y, size x, size y, height) in cm. The first three stand between the camera and each PlayerStart.
FADEABLE_PROPS = [
    (-300.0, -600.0, 100.0, 300.0, 450.0),
    (-300.0, 0.0, 100.0, 300.0, 450.0),
    (-350.0, 600.0, 200.0, 200.0, 500.0),
    (800.0, -900.0, 200.0, 200.0, 300.0),
    (1200.0, 700.0, 400.0, 100.0, 350.0),
]

eal = unreal.EditorAssetLibrary
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


def log(msg):
    unreal.log(f"[PT] {msg}")


def warn(msg):
    unreal.log_warning(f"[PT] {msg}")


def vec(x, y, z):
    return unreal.Vector(x, y, z)


def spawn(actor_class, label, location, rotation=unreal.Rotator(0, 0, 0), folder="M1"):
    actor = actors_sub.spawn_actor_from_class(actor_class, location, rotation)
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    actor.tags = list(actor.tags) + [TAG]
    return actor


def scale_to_size(actor, size_x, size_y, height):
    """Scales an actor so its bounds match the given size, centres them on its spawn x/y and puts its base on the
    floor (z = 0). Re-centring matters: meshes like LevelPrototyping's SM_Cube have their pivot at a corner."""
    target = actor.get_actor_location()
    actor.set_actor_scale3d(vec(1, 1, 1))
    origin, extent = actor.get_actor_bounds(False)
    if extent.x <= 0 or extent.y <= 0 or extent.z <= 0:
        warn(f"{actor.get_actor_label()} has empty bounds; left unscaled")
        return
    actor.set_actor_scale3d(vec(size_x / (2 * extent.x), size_y / (2 * extent.y), height / (2 * extent.z)))
    origin, extent = actor.get_actor_bounds(False)
    loc = actor.get_actor_location()
    actor.set_actor_location(
        vec(loc.x + (target.x - origin.x), loc.y + (target.y - origin.y), loc.z + (extent.z - origin.z)), False, False
    )


# --- 1. Controller shell: input config ---------------------------------------------------------------
def wire_controller():
    bp = eal.load_asset(CONTROLLER_BP)
    config = eal.load_asset(INPUT_CONFIG)
    if not bp or not config:
        unreal.log_error("[PT] controller Blueprint or input config not found; run m1_create_input_assets.py first")
        return
    cdo = unreal.get_default_object(bp.generated_class())
    cdo.set_editor_property("input_config", config)
    eal.save_asset(CONTROLLER_BP, only_if_is_dirty=False)
    log(f"BP_PTPlayerController.InputConfig = {config.get_name()}")


# --- 2. Map ------------------------------------------------------------------------------------------
def open_map():
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if world is None or world.get_path_name().split(".")[0] != MAP_PATH:
        if not level_sub.load_level(MAP_PATH):
            raise RuntimeError(f"could not load {MAP_PATH}")


def clear_generated():
    removed = 0
    for actor in actors_sub.get_all_level_actors():
        if actor.actor_has_tag(TAG):
            actors_sub.destroy_actor(actor)
            removed += 1
    if removed:
        log(f"removed {removed} generated actors from the previous run")


def build_floor():
    floor = spawn(unreal.StaticMeshActor, "Floor", vec(0, 0, 0))
    comp = floor.static_mesh_component
    comp.set_static_mesh(eal.load_asset(FLOOR_MESH))
    comp.set_material(0, eal.load_asset(FLOOR_MATERIAL))
    comp.set_mobility(unreal.ComponentMobility.STATIC)
    scale_to_size(floor, FLOOR_SIZE_CM, FLOOR_SIZE_CM, FLOOR_THICKNESS_CM)
    loc = floor.get_actor_location()
    floor.set_actor_location(vec(loc.x, loc.y, loc.z - FLOOR_THICKNESS_CM), False, False)  # top face at z = 0


def build_lighting():
    sun = spawn(unreal.DirectionalLight, "Sun", vec(0, 0, 1000), unreal.Rotator(roll=0, pitch=-55, yaw=-35), "M1/Lighting")
    light = sun.get_component_by_class(unreal.DirectionalLightComponent)
    light.set_mobility(unreal.ComponentMobility.MOVABLE)
    light.set_editor_property("dynamic_shadow_cascades", SHADOW_CASCADES)
    light.set_editor_property("dynamic_shadow_distance_movable_light", SHADOW_DISTANCE_CM)
    light.set_editor_property("atmosphere_sun_light", True)

    # The sky light captures the scene once (no real-time capture); the atmosphere gives it a sky to capture.
    spawn(unreal.SkyAtmosphere, "SkyAtmosphere", vec(0, 0, 0), folder="M1/Lighting")
    sky = spawn(unreal.SkyLight, "SkyLight", vec(0, 0, 500), folder="M1/Lighting")
    sky_comp = sky.get_component_by_class(unreal.SkyLightComponent)
    sky_comp.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky_comp.set_editor_property("real_time_capture", False)
    sky_comp.recapture_sky()


def build_gameplay():
    for i, (x, y) in enumerate(PLAYER_STARTS, start=1):
        spawn(unreal.PlayerStart, f"PlayerStart_{i}", vec(x, y, 100), folder="M1/Gameplay")

    nav = spawn(unreal.NavMeshBoundsVolume, "NavMeshBounds", vec(0, 0, 0), folder="M1/Gameplay")
    scale_to_size(nav, FLOOR_SIZE_CM + 200, FLOOR_SIZE_CM + 200, 1000)
    loc = nav.get_actor_location()
    nav.set_actor_location(vec(loc.x, loc.y, loc.z - 200), False, False)

    # Scaling from Python skips PostEditChangeProperty, so the nav system never hears about the new bounds and
    # the navmesh keeps the tile count of the default 2 m brush. OnNavigationBoundsUpdated is a member function.
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    nav_sys = unreal.NavigationSystemV1.get_navigation_system(world)
    if nav_sys is None:
        warn("no navigation system in the editor world; navmesh not rebuilt")
        return
    nav_sys.on_navigation_bounds_updated(nav)
    # A resizable navmesh (no fixed tile pool) recalculates its max tiles from the bounds on rebuild.
    for navmesh in actors_sub.get_all_level_actors():
        if isinstance(navmesh, unreal.RecastNavMesh) and navmesh.get_editor_property("fixed_tile_pool_size"):
            navmesh.set_editor_property("fixed_tile_pool_size", False)
            log(f"{navmesh.get_name()}: fixed tile pool turned off so it can cover the whole floor")
    unreal.SystemLibrary.execute_console_command(world, "RebuildNavigation")


def build_props():
    prop_bp = eal.load_asset(FADEABLE_PROP_BP)
    if not prop_bp:
        unreal.log_error(f"[PT] {FADEABLE_PROP_BP} not found; props skipped")
        return
    for i, (x, y, sx, sy, h) in enumerate(FADEABLE_PROPS, start=1):
        prop = spawn(prop_bp.generated_class(), f"FadeableProp_{i}", vec(x, y, 0), folder="M1/Props")
        scale_to_size(prop, sx, sy, h)
        if not prop.get_component_by_class(unreal.PTFadeableComponent):
            warn(f"{prop.get_actor_label()} has no PTFadeableComponent: it will not fade")


def main():
    wire_controller()
    open_map()
    clear_generated()
    build_floor()
    build_lighting()
    build_gameplay()
    build_props()
    if not level_sub.save_current_level():
        unreal.log_error(f"[PT] could not save {MAP_PATH}")
        return
    count = sum(1 for a in actors_sub.get_all_level_actors() if a.actor_has_tag(TAG))
    log(f"{MAP_PATH} built and saved ({count} actors)")


main()
