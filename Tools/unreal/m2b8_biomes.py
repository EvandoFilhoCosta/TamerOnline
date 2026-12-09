"""The user's block 8 (2026-10-02): small placeholder biomes in L_Dev (rock, fire, ice), each with its spawn table.

Run headless after m2s4_creature_assets.py (M_PT_Prop with its emissive, the creature class), editor closed:
  UnrealEditor-Cmd.exe TamerOnline.uproject -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m2b8_biomes.py"

- A strip of floor east of the 40 x 40 m dev floor (x 2000..3800), split in three ground tiles: rock (south), fire
  (middle), ice (north). Simple engine shapes on each, colored by M_PT_Prop instances after arte.md §5-6: warm-gray
  boulders; dark basalt with glowing lava pools; pale-blue ice blocks with cyan crystals. Decoration never affects the
  navmesh (like the S4c trees); a second NavMeshBoundsVolume covers the strip and the navmesh is rebuilt.
- One APTSpawnZone per biome with its own UPTSpawnTable (DA_PT_Spawn_Biome_*): the three species we have, weighted per
  biome, a small Leader chance (ADR-019), at most 3 alive, sleeping with no player within 2000 cm (far enough from the
  start, the capture point and the battery's points). Ids only: nothing points at placeholder art.
Idempotent: everything it places carries BIOME_TAG and is replaced on the next run.
All numbers are PROVISIONAL. The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

MAP_PATH = "/Game/TamerOnline/Maps/L_Dev"
BIOME_TAG = "PT_M2B8Biome"
ZONE_TAG = "PT_BiomeZone"  # the battery's 2.3 step counts only the dev zone (PT_M2S4Generated), not these
PROP_DIR = "/Game/TamerOnline/Materials/Props"
PROP_MATERIAL = f"{PROP_DIR}/M_PT_Prop"
SPAWN_DIR = "/Game/TamerOnline/Data/Spawning"
CREATURE_CLASS = "/Game/TamerOnline/Core/BP_Creature_Base.BP_Creature_Base_C"
CUBE = "/Engine/BasicShapes/Cube"
SPHERE = "/Engine/BasicShapes/Sphere"
CYLINDER = "/Engine/BasicShapes/Cylinder"
CONE = "/Engine/BasicShapes/Cone"

STRIP_X = (2000.0, 3800.0)
FLOOR_THICKNESS = 20.0
# Material instances of M_PT_Prop: base color (linear), roughness, emissive color (linear) x strength.
MATERIALS = {
    "RockGround": ((0.30, 0.28, 0.25), 0.9, None),
    "Boulder": ((0.42, 0.39, 0.35), 0.85, None),
    "FireGround": ((0.12, 0.09, 0.08), 0.9, None),
    "Basalt": ((0.07, 0.06, 0.06), 0.8, None),
    "Lava": ((0.5, 0.12, 0.02), 0.6, ((1.0, 0.35, 0.05), 6.0)),
    "IceGround": ((0.62, 0.72, 0.80), 0.35, None),
    "IceBlock": ((0.70, 0.84, 0.95), 0.2, None),
    "Crystal": ((0.2, 0.7, 0.9), 0.15, ((0.1, 0.85, 1.0), 4.0)),
}
# (biome, y range, ground material, zone y, spawn table entries (species, weight, min alive, Leader chance))
BIOMES = (
    ("Rock", (-2000.0, -667.0), "RockGround", -1333.0, ((5, 1.0, 1, 0.1), (4, 1.0, 1, 0.0), (6, 0.5, 0, 0.1))),
    ("Fire", (-667.0, 667.0), "FireGround", 0.0, ((4, 1.0, 1, 0.1), (5, 1.0, 1, 0.1), (6, 1.0, 0, 0.15))),
    ("Ice", (667.0, 2000.0), "IceGround", 1333.0, ((6, 1.0, 1, 0.15), (5, 0.5, 0, 0.0), (4, 0.5, 0, 0.0))),
)
ZONE_X = 3100.0
ZONE_RADIUS = 400.0
MAX_ALIVE = 3
MAX_LEADERS = 1
RESPAWN_DELAY = 10.0
WAKE_DISTANCE = 2000.0
SLEEP_DELAY = 10.0
# Decoration per biome: (mesh, material, (x, y offset from the zone), (scale x, y, z), collides). Shapes stand on z = 0.
DRESSING = {
    "Rock": ((SPHERE, "Boulder", (-500, -350), (2.2, 1.8, 1.4), True), (CUBE, "Boulder", (450, 300), (1.6, 1.2, 1.1), True),
             (SPHERE, "Boulder", (500, -400), (1.4, 1.4, 1.0), True), (CUBE, "Boulder", (-450, 420), (1.0, 2.2, 0.8), True),
             (SPHERE, "Boulder", (-650, 50), (0.9, 0.9, 0.7), True)),
    "Fire": ((SPHERE, "Basalt", (-500, -300), (1.8, 1.6, 1.0), True), (CUBE, "Basalt", (480, 320), (1.4, 1.4, 1.2), True),
             (CYLINDER, "Lava", (-250, 350), (2.2, 2.2, 0.03), False), (CYLINDER, "Lava", (350, -380), (1.6, 1.6, 0.03), False),
             (CYLINDER, "Lava", (-600, 380), (1.2, 1.2, 0.03), False)),
    "Ice": ((CUBE, "IceBlock", (-500, -320), (1.6, 1.4, 1.4), True), (CUBE, "IceBlock", (470, 330), (1.2, 1.8, 1.0), True),
            (CONE, "Crystal", (-300, 380), (0.6, 0.6, 1.8), True), (CONE, "Crystal", (380, -350), (0.5, 0.5, 1.4), True),
            (CONE, "Crystal", (-620, 60), (0.4, 0.4, 1.1), True)),
}

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def error(msg):
    unreal.log_error(f"[PT] {msg}")


def new_or_existing(path, cls, factory):
    existing = eal.load_asset(path) if eal.does_asset_exist(path) else None
    if existing is not None:
        return existing
    folder, name = path.rsplit("/", 1)
    created = asset_tools.create_asset(name, folder, cls, factory)
    if created is None:
        raise StageFailed(f"could not create {path}")
    return created


def build_materials():
    master = eal.load_asset(PROP_MATERIAL)
    if master is None:
        raise StageFailed(f"{PROP_MATERIAL} not found: run m2s4_creature_assets.py first")
    instances = {}
    for name, (color, roughness, glow) in MATERIALS.items():
        path = f"{PROP_DIR}/MI_PT_Biome_{name}"
        instance = new_or_existing(path, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(instance, master)
        mel.set_material_instance_vector_parameter_value(instance, "BaseColor", unreal.LinearColor(*color, 1.0))
        mel.set_material_instance_scalar_parameter_value(instance, "Roughness", roughness)
        glow_color, strength = glow if glow else ((0.0, 0.0, 0.0), 0.0)
        mel.set_material_instance_vector_parameter_value(instance, "EmissiveColor", unreal.LinearColor(*glow_color, 1.0))
        mel.set_material_instance_scalar_parameter_value(instance, "EmissiveStrength", strength)
        mel.update_material_instance(instance)
        eal.save_asset(path, only_if_is_dirty=False)
        instances[name] = instance
    log(f"{len(instances)} biome material instances")
    return instances


def build_table(biome, entries):
    path = f"{SPAWN_DIR}/DA_PT_Spawn_Biome_{biome}"
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.PTSpawnTable)
    table = new_or_existing(path, unreal.PTSpawnTable, factory)
    rows = []
    for species_id, weight, min_alive, leader_chance in entries:
        entry = unreal.PTSpawnEntry()
        entry.set_editor_property("species_id", species_id)
        entry.set_editor_property("weight", weight)
        entry.set_editor_property("min_alive", min_alive)
        entry.set_editor_property("leader_chance", leader_chance)
        rows.append(entry)
    table.set_editor_property("entries", rows)
    table.set_editor_property("max_alive", MAX_ALIVE)
    table.set_editor_property("max_leaders", MAX_LEADERS)
    table.set_editor_property("respawn_delay", RESPAWN_DELAY)
    table.set_editor_property("wake_distance", WAKE_DISTANCE)
    table.set_editor_property("sleep_delay", SLEEP_DELAY)
    eal.save_asset(path, only_if_is_dirty=False)
    return table


def tagged(actor, label, folder, extra_tag=None):
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    tags = list(actor.tags) + [BIOME_TAG]
    if extra_tag:
        tags.append(extra_tag)
    actor.tags = tags
    return actor


def place_box(label, material, center, size, collides, folder):
    """An engine cube scaled to size (cm) with its base on z = center.z (the 100 cm cube's pivot is its center)."""
    actor = actors_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(center[0], center[1], center[2] + size[2] / 2.0))
    if actor is None:
        raise StageFailed(f"could not place {label}")
    component = actor.static_mesh_component
    component.set_static_mesh(eal.load_asset(CUBE))
    component.set_material(0, material)
    component.set_mobility(unreal.ComponentMobility.STATIC)
    actor.set_actor_scale3d(unreal.Vector(size[0] / 100.0, size[1] / 100.0, size[2] / 100.0))
    component.set_collision_profile_name("BlockAll" if collides else "NoCollision")
    return tagged(actor, label, folder)


def place_shape(label, mesh, material, location, scale, collides, folder):
    """Engine shapes (100 cm, pivot at the center; the cone's at its base) standing on z = 0, never in the navmesh."""
    lift = 0.0 if mesh == CONE else 50.0 * scale[2]
    actor = actors_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(location[0], location[1], lift))
    if actor is None:
        raise StageFailed(f"could not place {label}")
    component = actor.static_mesh_component
    component.set_static_mesh(eal.load_asset(mesh))
    component.set_material(0, material)
    component.set_mobility(unreal.ComponentMobility.STATIC)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    component.set_collision_profile_name("BlockAll" if collides else "NoCollision")
    component.set_editor_property("can_ever_affect_navigation", False)
    return tagged(actor, label, folder)


def rebuild_navigation():
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    width = STRIP_X[1] - STRIP_X[0]
    nav = actors_sub.spawn_actor_from_class(unreal.NavMeshBoundsVolume, unreal.Vector((STRIP_X[0] + STRIP_X[1]) / 2.0, 0.0, 300.0))
    if nav is None:
        raise StageFailed("could not place the biome nav bounds")
    # The default brush is 200 cm: scale it to the strip (+100 cm each side), 1000 cm tall (as m1_build_dev_map.py).
    nav.set_actor_scale3d(unreal.Vector((width + 200.0) / 200.0, 4200.0 / 200.0, 1000.0 / 200.0))
    tagged(nav, "NavMeshBounds_Biomes", "M2/Biomes")
    nav_sys = unreal.NavigationSystemV1.get_navigation_system(world)
    if nav_sys is None:
        raise StageFailed("no navigation system in the editor world")
    nav_sys.on_navigation_bounds_updated(nav)
    # Synchronous (the RebuildNavigation console command is async: headless, the level would be saved before the tiles).
    if not unreal.PTEditorLevelLibrary.build_navigation_now(world):
        raise StageFailed("could not build the navigation (no navigation system)")


def verify():
    """PT_M2B8_VERIFY=1: in a fresh session, the saved navmesh reaches every biome zone (spawn points, AI paths)."""
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if world is None or world.get_path_name().split(".")[0] != MAP_PATH:
        if not level_sub.load_level(MAP_PATH):
            raise StageFailed(f"could not load {MAP_PATH}")
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    missing = []
    for biome, _, _, zone_y, _ in BIOMES:
        for dx, dy in ((0.0, 0.0), (ZONE_RADIUS * 0.7, 0.0), (0.0, ZONE_RADIUS * 0.7)):
            point = unreal.Vector(ZONE_X + dx, zone_y + dy, 0.0)
            projected = unreal.NavigationSystemV1.project_point_to_navigation(world, point, None, None, unreal.Vector(50.0, 50.0, 200.0))
            if projected is None or (projected[0] if isinstance(projected, tuple) else projected) is None:
                missing.append(f"{biome} {point.x:.0f},{point.y:.0f}")
    if missing:
        raise StageFailed(f"no navmesh at {missing}")
    log("navmesh reaches all three biome zones")


def main():
    import os
    result = "OK"
    if os.environ.get("PT_M2B8_VERIFY") == "1":
        try:
            verify()
        except StageFailed as failure:
            error(str(failure))
            result = "FAILED"
        log(f"RESULT: {result}")
        return
    try:
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        if world is None or world.get_path_name().split(".")[0] != MAP_PATH:
            if not level_sub.load_level(MAP_PATH):
                raise StageFailed(f"could not load {MAP_PATH}")
        removed = 0
        for actor in actors_sub.get_all_level_actors():
            if actor.actor_has_tag(BIOME_TAG):
                actors_sub.destroy_actor(actor)
                removed += 1
        materials = build_materials()
        creature_class = unreal.load_class(None, CREATURE_CLASS)
        if creature_class is None:
            raise StageFailed(f"{CREATURE_CLASS} not found")
        for biome, (y0, y1), ground, zone_y, entries in BIOMES:
            folder = f"M2/Biomes/{biome}"
            # The ground tile: its top at z = 0, flush with the dev floor.
            place_box(f"Biome_{biome}_Ground", materials[ground], ((STRIP_X[0] + STRIP_X[1]) / 2.0, (y0 + y1) / 2.0, -FLOOR_THICKNESS),
                      (STRIP_X[1] - STRIP_X[0], y1 - y0, FLOOR_THICKNESS), True, folder)
            for index, (mesh, material, (dx, dy), scale, collides) in enumerate(DRESSING[biome], start=1):
                place_shape(f"Biome_{biome}_Prop{index}", mesh, materials[material], (ZONE_X + dx, zone_y + dy), scale, collides, folder)
            table = build_table(biome, entries)
            zone = actors_sub.spawn_actor_from_class(unreal.PTSpawnZone, unreal.Vector(ZONE_X, zone_y, 0.0))
            if zone is None:
                raise StageFailed(f"could not place the {biome} spawn zone")
            tagged(zone, f"SpawnZone_Biome_{biome}", folder, ZONE_TAG)
            zone.set_editor_property("table", table)
            zone.set_editor_property("creature_class", creature_class)
            zone.set_editor_property("radius", ZONE_RADIUS)
            log(f"{biome}: ground, {len(DRESSING[biome])} shapes, zone at ({ZONE_X:.0f}, {zone_y:.0f}), table {[e[0] for e in entries]}")
        rebuild_navigation()
        if not level_sub.save_current_level():
            raise StageFailed(f"could not save {MAP_PATH}")
        log(f"biomes placed ({removed} old actors replaced); navmesh rebuilt for x {STRIP_X[0]:.0f}..{STRIP_X[1]:.0f}")
    except StageFailed as failure:
        error(str(failure))
        result = "FAILED"
    log(f"RESULT: {result}")


main()
