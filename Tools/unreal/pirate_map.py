"""L_Pirate: the owner's bought "Pirate Island" map made playable as a test place (the owner, 26/10: a new world built on
the new packs, islands around, gyms spread out). Local only, like the pack: /Game/_LocalPirate is git-ignored.

Run headless, editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/pirate_map.py" -unattended -AllowCommandletRendering
It makes /Game/_LocalPirate/L_Pirate, a level of its own that streams the pack's /Game/PIrateIsland/Levels/Pirate_Island
in, always loaded and untouched (a copy of that map loses its landscape's look), and adds (again on every run):
- the game's own game mode (the level's world settings have none: the project's default);
- no Lumen (rule 7): an unbound post process volume of a higher priority than the pack's one, no dynamic GI and
  screen-space reflections; it is also the grade L_World01 has (fixed exposure);
- L_World01's light (the owner, 27/10): a mood volume over the whole island with the Island mood (World01's Forest with
  a stop more exposure for the darker sand), and the pack's own sun,
  sky light and fog set to that mood as L_World01's are (the sky light from the same grey cube, the clouds cast no
  shadow). This is the one change saved in the pack's map: a copy of the original is kept in
  Saved/Backups/PirateIsland (put it back to undo);
- the two copied islands of pirate_islands.py (run it first), a landscape apart in the sea, turned;
- one swim volume over the whole sea: the shallows are walked up to the hip, deeper water asks for Surf;
- on every island a town zone over the village (a sanctuary), the navigation, fixed spawn points of the species with a
  model on its open ground, away from the village; rings of flying creatures (APTAmbientFlyers) over it, and people
  in the villages without a town; the player starts in the starting island's town (pirate_town.py).
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import math
import os
import sys

import unreal

sys.path.insert(0, os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Tools", "unreal"))
import pirate_town  # noqa: E402  (the starting island's town, beside this script)

SOURCE = "/Game/PIrateIsland/Levels/Pirate_Island"
MAP = "/Game/_LocalPirate/L_Pirate"
SPAWN_DIR = "/Game/TamerOnline/Data/Spawning"
CREATURE_CLASS = "/Game/TamerOnline/Core/BP_Creature_Base.BP_Creature_Base_C"
# Which tables each island gets, by ring around its village (spawn_tables.csv, the Pirate_* lines): the starting
# island first forms, the cove the main mix, the north the evolved ones.
ISLAND_TABLES = {"Main": ((("Pirate_Main_Shore", "Pirate_Main_Partners"), (500.0, 9000.0)),
                          (("Pirate_Main_Forest", "Pirate_Main_Rocks", "Pirate_Main_Haunt", "Pirate_Main_Cliffs",
                            "Pirate_Main_Volcano", "Pirate_Main_Caves", "Pirate_Main_Grove", "Pirate_Main_Tidepools"), (9000.0, 60000.0))),
                 "North": ((("Pirate_North_Peak", "Pirate_North_Evolved", "Pirate_North_Wild", "Pirate_North_Shore",
                             "Pirate_North_Ruins", "Pirate_North_Sky", "Pirate_North_Deep", "Pirate_North_Arena", "Pirate_North_Legends"), (500.0, 60000.0)),),
                 "South": ((("Pirate_Start_Field", "Pirate_Start_Grass", "Pirate_Start_Shore"), (500.0, 9000.0)),
                           (("Pirate_Start_Hill", "Pirate_Start_Field", "Pirate_Start_Meadow", "Pirate_Start_Woods", "Pirate_Start_Burrows"), (9000.0, 60000.0)))}
# The creatures flying over each island instead of the pack's gulls (APTAmbientFlyers rings: species, how many
# rings, birds per ring, ring radius, height above the ground in cm).
FLYERS = {"Main": ((16, 17, 21), 3, 4, 1600.0, 2600.0), "South": ((16, 21), 2, 4, 1400.0, 2200.0),
          "North": ((17, 18, 22, 169, 142, 149), 3, 3, 2200.0, 3200.0)}
# People in the villages of the islands without a town (BP_PT_Npc): dialogue, flags, shop, offset from the middle (cm).
NPC_BP = "/Game/TamerOnline/Interaction/BP_PT_Npc"
VILLAGE_PEOPLE = (("Healer", ("heals_team",), None, (600.0, 0.0)), ("Mart", (), "Mart_Starter", (-600.0, 300.0)),
                  ("Citizen", (), None, (0.0, -700.0)))
# The island a new player starts on (the starting island: the professor's town).
START_ISLAND = "South"
POINTS_PER_TABLE = 5
# The copied islands of pirate_islands.py: (name, offset in cm, yaw). A full landscape (1008 m) apart, so their
# terrains never overlap; the pack's ocean (3 km) holds them all.
ISLANDS_DIR = "/Game/_LocalPirate/Islands"
COPIES = (("North", (0.0, 100800.0), 90.0), ("South", (0.0, -100800.0), 180.0))
# The sea's swim volume: its half width and its depth under the surface (cm).
SEA_HALF, SEA_DEPTH = 160000.0, 20000.0
SPAWN_RADIUS = 450.0
# The village is the middle of the pack's shacks; the town zone reaches the nearer VILLAGE_SHARE of them plus a margin
# (a few shacks stand far out on the shore). Spawn rings start at the zone's edge (cm beyond it).
VILLAGE_CLASS_HINT = "WoodenShack"
VILLAGE_SHARE = 0.75
VILLAGE_MARGIN = 1500.0
# Open ground for a spawn: the landscape itself, gentle, above the sea by this much (cm).
ABOVE_SEA = 150.0
MIN_NORMAL_Z = 0.9
SAMPLE_STEP = 1000.0
# The start is looked for this far around the village middle, on this grid (cm).
START_SEARCH, START_STEP = 4000, 250
FOLDER = "Pirate/Gameplay"
# L_World01's look (world01_build.py): its grade's fixed exposure and its Forest mood made for the islands' darker sand.
MOOD = "/Game/TamerOnline/World/Moods/DA_PT_Mood_Island"
MOOD_BOX_HALF = 500.0  # APTMoodVolume's box before scaling
AMBIENT_CUBEMAP = "/Engine/EngineResources/GrayLightTextureCube"

eal = unreal.EditorAssetLibrary
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


class StageFailed(Exception):
    pass


def log(message):
    unreal.log(f"[PT] {message}")


def trace(world, x, y, top=20000.0):
    """(z, normal z, hit actor) of the first thing under (x, y), or None."""
    hit = unreal.SystemLibrary.line_trace_single(world, unreal.Vector(x, y, top), unreal.Vector(x, y, -20000.0),
                                                 unreal.TraceTypeQuery.ECC_VISIBILITY, False, [], unreal.DrawDebugTrace.NONE, True)
    if not hit:
        return None
    t = hit.to_tuple()
    if not t[0]:
        return None
    return t[4].z, t[7].z, t[9]


def spawn(cls, label, where, rotation=None):
    actor = actors_sub.spawn_actor_from_class(cls, where, rotation or unreal.Rotator(0.0, 0.0, 0.0))
    if not actor.get_path_name().startswith(MAP + "."):
        raise StageFailed(f"{label} went into another level: {actor.get_path_name()}")
    actor.set_actor_label(label)
    actor.set_folder_path(FOLDER)
    return actor


def no_lumen():
    """Above the pack's post process volume (it asks for Lumen): no dynamic GI, screen-space reflections."""
    volume = spawn(unreal.PostProcessVolume, "NoLumen", unreal.Vector(0.0, 0.0, 0.0))
    volume.set_editor_property("unbound", True)
    volume.set_editor_property("priority", 100.0)
    settings = volume.get_editor_property("settings")
    settings.set_editor_property("override_dynamic_global_illumination_method", True)
    settings.set_editor_property("dynamic_global_illumination_method", unreal.DynamicGlobalIlluminationMethod.NONE)
    settings.set_editor_property("override_reflection_method", True)
    settings.set_editor_property("reflection_method", unreal.ReflectionMethod.SCREEN_SPACE)
    settings.set_editor_property("override_auto_exposure_method", True)
    settings.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
    settings.set_editor_property("override_auto_exposure_apply_physical_camera_exposure", True)
    settings.set_editor_property("auto_exposure_apply_physical_camera_exposure", False)
    settings.set_editor_property("override_auto_exposure_bias", True)
    settings.set_editor_property("auto_exposure_bias", eal.load_asset(MOOD).get_editor_property("values").exposure_compensation)
    volume.set_editor_property("settings", settings)


def mood_over(origin, extent):
    """World01's mood over the whole island (the mood subsystem drives the pack's sun, sky, fog and the top grade)."""
    if not eal.does_asset_exist(MOOD):
        raise StageFailed(f"no mood {MOOD}: run world_moods.py")
    volume = spawn(unreal.PTMoodVolume, "Mood_Pirate", origin)
    volume.set_actor_scale3d(unreal.Vector(extent.x * 1.5 / MOOD_BOX_HALF, extent.y * 1.5 / MOOD_BOX_HALF, 40000.0 / MOOD_BOX_HALF))
    volume.set_editor_property("mood", eal.load_asset(MOOD))


def light_like_world01(actors):
    """The pack's sun, sky light and fog lit as L_World01's (world01_build.py), from the mood's own numbers."""
    values = eal.load_asset(MOOD).get_editor_property("values")
    changed = 0
    for actor in actors:
        if not actor.get_path_name().startswith(SOURCE + "."):
            continue
        if isinstance(actor, unreal.DirectionalLight):
            light = actor.get_component_by_class(unreal.DirectionalLightComponent)
            light.set_mobility(unreal.ComponentMobility.MOVABLE)
            light.set_editor_property("intensity", values.sun_intensity)
            light.set_editor_property("cast_cloud_shadows", False)
            # The pack's sun had distance-field shadows only (they shaded the whole island from above); World01's own.
            light.set_editor_property("use_ray_traced_distance_field_shadows", False)
            light.set_editor_property("dynamic_shadow_distance_movable_light", 20000.0)
            actor.set_actor_rotation(unreal.Rotator(0.0, values.sun_pitch, values.sun_yaw), False)
        elif isinstance(actor, unreal.SkyLight):
            light = actor.get_component_by_class(unreal.SkyLightComponent)
            light.set_mobility(unreal.ComponentMobility.MOVABLE)
            light.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
            light.set_editor_property("cubemap", unreal.load_asset(AMBIENT_CUBEMAP))
            light.set_editor_property("real_time_capture", False)
            light.set_editor_property("intensity", values.sky_intensity)
        elif isinstance(actor, unreal.ExponentialHeightFog):
            actor.get_component_by_class(unreal.ExponentialHeightFogComponent).set_editor_property("fog_density", values.fog_density)
        else:
            continue
        changed += 1
    if changed < 3:
        raise StageFailed(f"the pack's sun, sky light and fog: only {changed} found")
    log(f"pack lights set as L_World01's ({changed})")




def stream_islands(world):
    """The pack's island, untouched, and the copies of pirate_islands.py at their places in the sea."""
    streamed = [lv.get_path_name().split(".")[0] for lv in unreal.EditorLevelUtils.get_levels(world)]
    if SOURCE not in streamed:
        if not unreal.EditorLevelUtils.add_level_to_world(world, SOURCE, unreal.LevelStreamingAlwaysLoaded):
            raise StageFailed(f"could not stream {SOURCE} in")
    for name, (dx, dy), yaw in COPIES:
        path = f"{ISLANDS_DIR}/L_PirateIsland_{name}"
        if path in streamed:
            continue
        if not eal.does_asset_exist(path):
            raise StageFailed(f"no {path}: run pirate_islands.py first")
        where = unreal.Transform(unreal.Vector(dx, dy, 0.0), unreal.Rotator(0.0, 0.0, yaw), unreal.Vector(1.0, 1.0, 1.0))
        if not unreal.EditorLevelUtils.add_level_to_world_with_transform(world, path, unreal.LevelStreamingAlwaysLoaded, where):
            raise StageFailed(f"could not stream {path} in")


def island_of(actor):
    """"Main" for the pack's own map, the copy's name for a copy, else None."""
    path = actor.get_path_name()
    for name, _, _ in COPIES:
        if f"L_PirateIsland_{name}." in path:
            return name
    return "Main" if path.startswith(SOURCE + ".") else None


def sea_water(sea):
    """One swim volume over the whole sea, its top on the surface: the shallows are walked up to the hip, deeper
    water asks for Surf (UPTSurfComponent)."""
    volume = spawn(unreal.PTWaterVolume, "Sea_WaterVolume", unreal.Vector(0.0, 0.0, sea - SEA_DEPTH / 2.0))
    volume.set_actor_scale3d(unreal.Vector(SEA_HALF / 100.0, SEA_HALF / 100.0, SEA_DEPTH / 200.0))


def copy_place(name, x, y):
    """Where a point of the pack's own map lands on the copied island name (its streaming transform)."""
    for copy, (dx, dy), yaw in COPIES:
        if copy == name:
            a = math.radians(yaw)
            return x * math.cos(a) - y * math.sin(a) + dx, x * math.sin(a) + y * math.cos(a) + dy
    return x, y


def village_people(world, name, vx, vy, top, landscape, sea):
    """A healer, a shopkeeper and a villager on the open ground near the village's middle."""
    npc = eal.load_asset(NPC_BP)
    placed = 0
    for dialogue, flags, shop, (dx, dy) in VILLAGE_PEOPLE:
        spot = None
        for ring in range(0, 3000, 150):
            for step in range(12):
                x = vx + dx + ring * math.cos(step * math.pi / 6.0)
                y = vy + dy + ring * math.sin(step * math.pi / 6.0)
                hit = trace(world, x, y, top)
                # The village floor is mostly walkways and piers: any level floor will do, never a shack's roof.
                standing = hit and (hit[2] == landscape or VILLAGE_CLASS_HINT not in hit[2].get_class().get_name())
                if standing and hit[1] >= MIN_NORMAL_Z and hit[0] > sea + 50.0:
                    spot = (x, y, hit[0])
                    break
            if spot:
                break
        if not spot:
            continue
        facing = math.degrees(math.atan2(vy - spot[1], vx - spot[0]))
        actor = spawn(npc.generated_class(), f"Npc_{name}_{dialogue}", unreal.Vector(spot[0], spot[1], spot[2] + 5.0), unreal.Rotator(0.0, 0.0, facing))
        for flag in flags:
            actor.set_editor_property(flag, True)
        actor.set_editor_property("dialogue_id", dialogue)
        if shop:
            actor.set_editor_property("shop_id", shop)
        placed += 1
    log(f"{name}: {placed} villagers")


def place_flyers(name, open_ground, vx, vy):
    """Rings of flying creatures over the island: over the village and over its open ground further out."""
    species, rings, count, radius, height = FLYERS[name]
    spots = sorted(open_ground, key=lambda p: p[3])
    picks = [spots[0]] + [spots[int(len(spots) * (index + 1) / (rings + 1))] for index in range(rings - 1)]
    for index, (px, py, pz, _) in enumerate(picks):
        flyers = spawn(unreal.PTAmbientFlyers, f"Flyers_{name}_{index}", unreal.Vector(px, py, pz + height))
        flyers.set_editor_property("species_ids", list(species))
        flyers.set_editor_property("count", count)
        flyers.set_editor_property("radius", radius)
    log(f"{name}: {len(picks)} rings of flyers")


def build_island(world, name, landscape, sea, creature_class, main_village):
    """One island's village (a sanctuary zone), navigation and spawn points; the player start and the town on the
    starting island. main_village is (x, y, reach) of the main island's village (a cleared copy's is the same place,
    turned). Returns this island's (x, y, reach)."""
    suffix = "" if name == "Main" else f"_{name}"
    actors = actors_sub.get_all_level_actors()
    shacks = [a.get_actor_location() for a in actors if VILLAGE_CLASS_HINT in a.get_class().get_name() and island_of(a) == name]
    if shacks:
        vx = sum(p.x for p in shacks) / len(shacks)
        vy = sum(p.y for p in shacks) / len(shacks)
        distances = sorted(math.hypot(p.x - vx, p.y - vy) for p in shacks)
        reach = distances[min(int(len(distances) * VILLAGE_SHARE), len(distances) - 1)] + VILLAGE_MARGIN
    elif main_village:
        vx, vy = copy_place(name, main_village[0], main_village[1])
        reach = main_village[2]
    else:
        raise StageFailed(f"{name}: no shacks, where is the village?")
    log(f"{name}: village {len(shacks)} shacks around ({vx:.0f}, {vy:.0f}), radius {reach:.0f}")

    # Open ground of the island: a grid of traces that land on its landscape, gentle and dry.
    land_origin, land_extent = landscape.get_actor_bounds(False)
    open_ground = []
    x = land_origin.x - land_extent.x
    while x < land_origin.x + land_extent.x:
        y = land_origin.y - land_extent.y
        while y < land_origin.y + land_extent.y:
            hit = trace(world, x, y)
            if hit and hit[2] == landscape and hit[1] >= MIN_NORMAL_Z and hit[0] > sea + ABOVE_SEA:
                open_ground.append((x, y, hit[0], math.hypot(x - vx, y - vy)))
            y += SAMPLE_STEP
        x += SAMPLE_STEP
    if not open_ground:
        raise StageFailed(f"{name}: no open ground found")
    low = [min(p[i] for p in open_ground) for i in range(3)]
    high = [max(p[i] for p in open_ground) for i in range(3)]
    log(f"{name}: open ground {len(open_ground)} points, box {[round(v) for v in low]} to {[round(v) for v in high]}")

    top = high[2] + 3000.0
    zone = spawn(unreal.PTZoneRulesVolume, f"Zone_PirateVillage{suffix}", unreal.Vector(vx, vy, sea + 2000.0))
    zone.set_actor_scale3d(unreal.Vector(reach / 100.0, reach / 100.0, 60.0))
    rules = unreal.PTZoneRules()
    rules.set_editor_property("sanctuary", True)
    rules.set_editor_property("region", "Pirate")
    zone.set_editor_property("rules", rules)

    if name == START_ISLAND:
        footprints, square, doors = pirate_town.build_town(world, unreal.Vector(vx, vy, 0.0), sea, landscape, trace, spawn)
        for actor in pirate_town.dress_town(world, square, footprints, doors, sea, landscape, trace):
            actor.set_folder_path(FOLDER)
        # The start: the open ground nearest the town's square (outside the buildings), on a finer grid.
        in_village = []
        for gx in range(-START_SEARCH, START_SEARCH + 1, START_STEP):
            for gy in range(-START_SEARCH, START_SEARCH + 1, START_STEP):
                px, py = square.x + gx, square.y + gy
                if any(math.hypot(px - fx, py - fy) < fr + 200.0 for fx, fy, fr in footprints):
                    continue
                hit = trace(world, px, py, top)
                if hit and hit[2] == landscape and hit[1] >= MIN_NORMAL_Z and hit[0] > sea + ABOVE_SEA:
                    in_village.append((px, py, hit[0], math.hypot(gx, gy)))
        in_village.sort(key=lambda p: p[3])
        if not in_village:
            in_village = sorted(open_ground, key=lambda p: p[3])[:1]
        sx, sy, sz, _ = in_village[0]
        for index, (dx, dy) in enumerate(((0.0, 0.0), (250.0, 0.0), (0.0, 250.0), (-250.0, 0.0))):
            hit = trace(world, sx + dx, sy + dy, top)
            spawn(unreal.PlayerStart, f"PlayerStart_{index}", unreal.Vector(sx + dx, sy + dy, (hit[0] if hit else sz) + 120.0))
        log(f"start at ({sx:.0f}, {sy:.0f}, {sz:.0f})")

    if name != START_ISLAND:
        village_people(world, name, vx, vy, top, landscape, sea)
    place_flyers(name, open_ground, vx, vy)

    # The navigation: the island's dry land and a margin of shore.
    middle = unreal.Vector((low[0] + high[0]) / 2.0, (low[1] + high[1]) / 2.0, (sea + high[2]) / 2.0)
    size = unreal.Vector(high[0] - low[0] + 6000.0, high[1] - low[1] + 6000.0, high[2] - sea + 3000.0)
    nav = spawn(unreal.NavMeshBoundsVolume, f"NavMeshBounds_Pirate{suffix}", middle)
    nav.set_actor_scale3d(unreal.Vector(size.x / 200.0, size.y / 200.0, size.z / 200.0))
    nav_sys = unreal.NavigationSystemV1.get_navigation_system(world)
    if nav_sys:
        nav_sys.on_navigation_bounds_updated(nav)

    # Spawn points: each table on points spread around its ring (every n-th by angle, so they don't bunch).
    placed = 0
    for tables, ring in ISLAND_TABLES[name]:
        points = sorted((p for p in open_ground if reach + ring[0] <= p[3] < reach + ring[1]), key=lambda p: math.atan2(p[1] - vy, p[0] - vx))
        wanted = len(tables) * POINTS_PER_TABLE
        if len(points) < wanted:
            log(f"{name} ring {ring}: only {len(points)} points for {wanted} spawns")
        step = max(len(points) // max(wanted, 1), 1)
        for index in range(min(wanted, len(points))):
            px, py, pz, _ = points[(index * step) % len(points)]
            table_name = tables[index % len(tables)]
            table = eal.load_asset(f"{SPAWN_DIR}/DA_PT_Spawn_{table_name}")
            if table is None:
                raise StageFailed(f"DA_PT_Spawn_{table_name} not found: run Tools/unreal/spawn_tables.py first")
            spawn_zone = spawn(unreal.PTSpawnZone, f"Spawn{suffix}_{table_name}_{index}", unreal.Vector(px, py, pz + 50.0))
            spawn_zone.set_editor_property("table", table)
            spawn_zone.set_editor_property("creature_class", creature_class)
            spawn_zone.set_editor_property("radius", SPAWN_RADIUS)
            placed += 1
    log(f"{name}: {placed} spawn points")
    return vx, vy, reach


def main():
    result = "OK"
    try:
        if eal.does_asset_exist(MAP):
            if not level_sub.load_level(MAP):
                raise StageFailed(f"could not open {MAP}")
        elif not level_sub.new_level(MAP):
            raise StageFailed(f"could not create {MAP}")
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        # Again on an existing level: what this script placed goes (it is all in the level itself, never the islands').
        for actor in actors_sub.get_all_level_actors():
            if str(actor.get_folder_path()).startswith(FOLDER):
                actors_sub.destroy_actor(actor)
        stream_islands(world)
        # New actors go into this level, never into the islands' maps.
        if not level_sub.set_current_level_by_name(MAP.rsplit("/", 1)[1]):
            raise StageFailed("could not make the level current")
        unreal.PTEditorLevelLibrary.finish_compilation()
        actors = actors_sub.get_all_level_actors()
        no_lumen()
        light_like_world01(actors)

        sea = 0.0
        landscapes = {}
        for actor in actors:
            if actor.get_class().get_name() == "WaterBodyOcean" and island_of(actor) == "Main":
                sea = actor.get_actor_location().z
            if isinstance(actor, unreal.Landscape) and island_of(actor):
                landscapes[island_of(actor)] = actor
        names = ["Main"] + [c[0] for c in COPIES]
        if sorted(landscapes) != sorted(names):
            raise StageFailed(f"landscapes found: {sorted(landscapes)}")
        log(f"sea at {sea:.0f}")

        # L_World01's mood over every island (mood_over takes a box two thirds of its own); the sea's swim volume.
        boxes = [ls.get_actor_bounds(False) for ls in landscapes.values()]
        low = [min(o.x - e.x for o, e in boxes), min(o.y - e.y for o, e in boxes)]
        high = [max(o.x + e.x for o, e in boxes), max(o.y + e.y for o, e in boxes)]
        mood_over(unreal.Vector((low[0] + high[0]) / 2.0, (low[1] + high[1]) / 2.0, boxes[0][0].z),
                  unreal.Vector((high[0] - low[0]) / 3.0, (high[1] - low[1]) / 3.0, 0.0))
        sea_water(sea)

        creature_class = unreal.load_class(None, CREATURE_CLASS)
        main_village = None
        for name in names:
            village = build_island(world, name, landscapes[name], sea, creature_class, main_village)
            main_village = main_village or village
        if not unreal.PTEditorLevelLibrary.build_navigation_now(world):
            raise StageFailed("could not build the navigation")
        if not level_sub.save_current_level():
            raise StageFailed(f"could not save {MAP}")
        if not level_sub.save_all_dirty_levels():
            raise StageFailed(f"could not save the lights in {SOURCE}")
    except Exception as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
