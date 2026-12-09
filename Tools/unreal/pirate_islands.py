"""The pirate island's sea life and its two copied islands (the owner, 27/10: the island copied, the skull taken out and
other things put in its place; Creature129 swimming instead of the pack's fish; the jumping fish and the crows out). Local only,
like the pack: everything it writes is under /Game/_LocalPirate (git-ignored), except the pack map's own fish and crows.

Run headless, editor closed, BEFORE pirate_map.py (which streams the copies in):
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/pirate_islands.py" -unattended -AllowCommandletRendering
What it does (again on every run):
- SM_PT_PirateCreature129: the local Creature129 model as a static mesh (a Niagara mesh renderer draws only those), and copies
  of the pack's fish systems drawing it (NS_PT_Creature129*);
- in the pack's map: every fish effect draws Creature129, the crows go (a copy of the original is in Saved/Backups);
- L_PirateIsland_North / _South: copies of the pack's map (made once; delete the file for a fresh one) with their own landscape identity, without the
  sky, lights, fog, post process, water zone and virtual texture volumes (L_Pirate's own ones serve every island) and
  without the skull, which gives its place to a rock crown (North) or stone ruins among palms (South).
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import math

import unreal

SOURCE = "/Game/PIrateIsland/Levels/Pirate_Island"
LOCAL = "/Game/_LocalPirate"
ISLANDS_DIR = f"{LOCAL}/Islands"
LIFE_DIR = f"{LOCAL}/Life"
PACK = "/Game/PIrateIsland"
MAGIKARP = "/Game/_LocalPlaceholder/Creatures/Creature129/SKM_Creature129"
MAGIKARP_MESH = f"{LIFE_DIR}/SM_PT_PirateCreature129"
CREATURE_MATERIAL = "/Game/TamerOnline/Materials/Creatures/M_PT_Creature"
# The pack's fish (SM_Fish_01) lies along Y, as Creature129's body does (its widest side is the whiskers, across X).
# The schools and the dock baskets draw Creature129 at this body length (cm). The jumping fish are out (the owner,
# 27/10: the jumping Creature129 did not look right), with the crows and the gulls (Creature016 and Creature021 fly instead:
# pirate_map.py's APTAmbientFlyers).
FISH_SYSTEMS = {"NS_FishFlock_Long_01": 45.0, "NS_FIshFlock_Short_01": 45.0, "NS_Fish_Dock_01": 45.0, "NS_Fish_Dock_02": 45.0}
DROP_SYSTEMS = ("NS_Crows_01", "NS_SeaGulls_01", "NS_FishJump_01", "NS_FishJump_02", "NS_PT_Creature129_FishJump_01", "NS_PT_Creature129_FishJump_02")
# What a copied island leaves out: L_Pirate's sky, light and grade serve all islands; one water zone draws every sea.
COPY_DROP_CLASSES = ("DirectionalLight", "SkyLight", "SkyAtmosphere", "VolumetricCloud", "ExponentialHeightFog",
                     "PostProcessVolume", "CineCameraActor", "WaterZone", "RuntimeVirtualTextureVolume")
SKULL = "SM_VolcanoSKull"
ROCKS = f"{PACK}/StaticMeshes/Rocks"
PALMS = f"{PACK}/StaticMeshes/Vegetation/PalmTrees"
STONE = f"{PACK}/StaticMeshes/StoneBuilding"
# name, what takes the skull's place ("crown" or "ruins") and its ring radius (cm), and how far around the village's
# middle the pirate village is cleared (cm; 0 = kept): the South island is the starting island, its town is
# pirate_town.py's (placed by pirate_map.py).
COPIES = (("North", "crown", 2600.0, 0.0), ("South", "ruins", 2200.0, 12000.0))
# What a cleared village loses: the pack's blueprints (shacks, barrels, fences, cannons...), its loose meshes and smoke.
VILLAGE_HINT = "WoodenShack"
FOLDER = "Pirate/Island"

eal = unreal.EditorAssetLibrary
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


class StageFailed(Exception):
    pass


def log(message):
    unreal.log(f"[PT] {message}")


def world():
    return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()


# What this script placed on the open copy: the ground under a new piece is never an older piece.
PLACED = []


def ground(x, y):
    hit = unreal.SystemLibrary.line_trace_single(world(), unreal.Vector(x, y, 30000.0), unreal.Vector(x, y, -20000.0),
                                                 unreal.TraceTypeQuery.ECC_VISIBILITY, False, PLACED, unreal.DrawDebugTrace.NONE, True)
    if not hit:
        return None
    t = hit.to_tuple()
    return t[4].z if t[0] else None


def magikarp_life():
    """The Creature129 static mesh and the fish systems that draw it; returns {pack system name: our system}."""
    skeletal = eal.load_asset(MAGIKARP)
    if skeletal is None:
        raise StageFailed(f"no {MAGIKARP} (the local creature models)")
    material = eal.load_asset(CREATURE_MATERIAL)
    if not material.get_editor_property("used_with_niagara_mesh_particles"):
        material.set_editor_property("used_with_niagara_mesh_particles", True)
        unreal.MaterialEditingLibrary.recompile_material(material)
        eal.save_loaded_asset(material, False)
        log("M_PT_Creature may be drawn by Niagara mesh particles")
    box = skeletal.get_bounds().box_extent
    meshes = {}
    for length in sorted(set(FISH_SYSTEMS.values())):
        scale = length / (2.0 * box.y)
        path = f"{MAGIKARP_MESH}_{int(length)}"
        meshes[length] = unreal.PTEditorLevelLibrary.make_static_mesh_from_skeletal(world(), skeletal, unreal.Rotator(0.0, 0.0, 0.0), scale, path)
        if meshes[length] is None:
            raise StageFailed(f"could not make {path}")
    log(f"Creature129 meshes: model box {box}, body lengths {sorted(meshes)}")
    systems = {}
    for name, length in FISH_SYSTEMS.items():
        mesh = meshes[length]
        source = f"{PACK}/VFX/Systems/{name}"
        dest = f"{LIFE_DIR}/{name.replace('NS_', 'NS_PT_Creature129_')}"
        # Kept between runs (the maps point at it): only its mesh is set again.
        system = eal.load_asset(dest) if eal.does_asset_exist(dest) else eal.duplicate_asset(source, dest)
        if system is None:
            raise StageFailed(f"could not copy {source}")
        changed = unreal.PTNiagaraBuildLibrary.set_system_mesh(system, mesh)
        if changed == 0:
            raise StageFailed(f"{name}: no mesh renderer")
        systems[name] = system
        systems[system.get_name()] = system
    if eal.does_asset_exist(MAGIKARP_MESH):
        eal.delete_asset(MAGIKARP_MESH)  # the first run's single mesh
    log(f"Creature129 systems: {len(FISH_SYSTEMS)}")
    return systems


def niagara_name(actor):
    component = actor.get_component_by_class(unreal.NiagaraComponent)
    asset = component.get_asset() if component else None
    return (component, asset.get_name() if asset else "")


def sea_life(systems):
    """In the current level: fish effects draw Creature129, the crows go. Returns (swapped, dropped)."""
    swapped = dropped = 0
    for actor in actors_sub.get_all_level_actors():
        if not isinstance(actor, unreal.NiagaraActor):
            continue
        component, name = niagara_name(actor)
        if name in DROP_SYSTEMS:
            actors_sub.destroy_actor(actor)
            dropped += 1
        elif name in systems:
            component.set_asset(systems[name])
            swapped += 1
    return swapped, dropped


def place_mesh(path, label, where, yaw, size):
    """A pack mesh standing on the ground at where, scaled so its widest side across is size cm."""
    mesh = eal.load_asset(path)
    if mesh is None:
        raise StageFailed(f"no {path}")
    box = mesh.get_bounding_box()
    width = max(box.max.x - box.min.x, box.max.y - box.min.y, 1.0)
    scale = size / width
    actor = actors_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(where.x, where.y, where.z - box.min.z * scale), unreal.Rotator(0.0, 0.0, yaw))
    if actor is None:
        raise StageFailed(f"could not place {label}")
    actor.static_mesh_component.set_static_mesh(mesh)
    actor.set_actor_scale3d(unreal.Vector(scale, scale, scale))
    actor.set_actor_label(label)
    actor.set_folder_path(FOLDER)
    PLACED.append(actor)
    return actor


def in_skull_place(kind, radius, middle):
    """What stands where the skull stood: a ring of cliffs around a boulder top (crown) or ruins among palms (ruins)."""
    placed = 0
    if kind == "crown":
        cliffs = [f"{ROCKS}/SM_RockCliff_0{i}" for i in (1, 2, 3, 4)]
        for index in range(10):
            angle = index * 36.0
            x = middle.x + radius * math.cos(math.radians(angle))
            y = middle.y + radius * math.sin(math.radians(angle))
            z = ground(x, y)
            if z is None:
                continue
            place_mesh(cliffs[index % 4], f"Crown_Cliff_{index}", unreal.Vector(x, y, z - 300.0), angle + 90.0, 1800.0 + 300.0 * (index % 3))
            placed += 1
        z = ground(middle.x, middle.y)
        place_mesh(f"{ROCKS}/SM_Boulder_01a", "Crown_Top", unreal.Vector(middle.x, middle.y, (z or middle.z) - 200.0), 0.0, 2200.0)
        placed += 1
    else:
        pieces = (f"{STONE}/SM_BuildingStone_01", f"{STONE}/SM_BuildingStone_03")
        for index, piece in enumerate(pieces):
            x = middle.x + (index * 2 - 1) * 1300.0
            z = ground(x, middle.y)
            place_mesh(piece, f"Ruins_{index}", unreal.Vector(x, middle.y, (z or middle.z) - 50.0), index * 70.0, 1400.0)
            placed += 1
        for index in range(8):
            angle = index * 45.0 + 20.0
            x = middle.x + radius * math.cos(math.radians(angle))
            y = middle.y + radius * math.sin(math.radians(angle))
            z = ground(x, y)
            if z is None:
                continue
            place_mesh(f"{PALMS}/SM_PalmTree_0{index % 3 + 1}", f"Ruins_Palm_{index}", unreal.Vector(x, y, z - 20.0), angle * 3.0, 700.0 + 150.0 * (index % 3))
            placed += 1
        for index in range(6):
            angle = index * 60.0
            x = middle.x + radius * 0.55 * math.cos(math.radians(angle))
            y = middle.y + radius * 0.55 * math.sin(math.radians(angle))
            z = ground(x, y)
            if z is None:
                continue
            place_mesh(f"{ROCKS}/SM_RockStone_01{'abc'[index % 3]}", f"Ruins_Rock_{index}", unreal.Vector(x, y, z - 30.0), angle, 300.0)
            placed += 1
    return placed


def skull_place():
    """Where the skull stands in the pack map (the open level): the copies put other things there."""
    for actor in actors_sub.get_all_level_actors():
        if isinstance(actor, unreal.StaticMeshActor) and actor.static_mesh_component.static_mesh and actor.static_mesh_component.static_mesh.get_name() == SKULL:
            return actor.get_actor_location()
    raise StageFailed("no skull in the pack map")


def clear_village(reach):
    """The pirate village's middle emptied (blueprints, loose meshes, chimney smoke, painted plants): room for a town."""
    shacks = [a.get_actor_location() for a in actors_sub.get_all_level_actors() if VILLAGE_HINT in a.get_class().get_name()]
    if not shacks:
        return 0, 0
    vx = sum(p.x for p in shacks) / len(shacks)
    vy = sum(p.y for p in shacks) / len(shacks)
    removed = 0
    for actor in actors_sub.get_all_level_actors():
        where = actor.get_actor_location()
        if math.hypot(where.x - vx, where.y - vy) > reach:
            continue
        cls = actor.get_class().get_name()
        smoke = isinstance(actor, unreal.NiagaraActor) and "Chimney" in niagara_name(actor)[1]
        if cls.startswith("BP_") or isinstance(actor, unreal.StaticMeshActor) or smoke:
            actors_sub.destroy_actor(actor)
            removed += 1
    plants = unreal.PTEditorLevelLibrary.remove_foliage_near(world(), unreal.Vector(vx, vy, 0.0), reach)
    return removed, plants


def make_copy(name, kind, radius, middle, town_reach):
    """A copy made once (the editor does not delete a map from a script, so a copy is never made again: delete its file
    for a fresh one); on every run what this script placed in it is placed again and the pack's leftovers go."""
    path = f"{ISLANDS_DIR}/L_PirateIsland_{name}"
    fresh = not eal.does_asset_exist(path)
    if fresh and not eal.duplicate_asset(SOURCE, path):
        raise StageFailed(f"could not copy the pack map to {path}")
    if not level_sub.load_level(path):
        raise StageFailed(f"could not open {path}")
    if fresh and unreal.PTEditorLevelLibrary.renew_landscape_guids(world()) == 0:
        raise StageFailed(f"{name}: no landscape to renew")
    dropped = 0
    for actor in actors_sub.get_all_level_actors():
        cls = actor.get_class().get_name()
        mesh = actor.static_mesh_component.static_mesh if isinstance(actor, unreal.StaticMeshActor) else None
        if cls in COPY_DROP_CLASSES or str(actor.get_folder_path()).startswith(FOLDER) or (mesh and mesh.get_name() == SKULL):
            actors_sub.destroy_actor(actor)
            dropped += 1
    swapped, crows = sea_life(SYSTEMS)
    PLACED.clear()
    placed = in_skull_place(kind, radius, middle)
    if town_reach > 0.0:
        removed, plants = clear_village(town_reach)
        log(f"{name}: village cleared for the town ({removed} actors, {plants} plants)")
    log(f"{name}: {'made' if fresh else 'updated'}, {dropped} actors out (sky, lights, water zone, skull, older pieces), "
        f"{crows} crow flocks and jumping fish out, {swapped} fish effects, {placed} pieces where the skull stood")
    if not level_sub.save_current_level():
        raise StageFailed(f"could not save {path}")


SYSTEMS = {}


def main():
    result = "OK"
    try:
        if not level_sub.load_level(SOURCE):
            raise StageFailed(f"could not open {SOURCE}")
        SYSTEMS.update(magikarp_life())
        swapped, dropped = sea_life(SYSTEMS)
        log(f"pack map: {swapped} fish effects draw Creature129, {dropped} crow flocks and jumping fish out")
        middle = skull_place()
        if not level_sub.save_current_level():
            raise StageFailed(f"could not save {SOURCE}")
        for name, kind, radius, town_reach in COPIES:
            make_copy(name, kind, radius, middle, town_reach)
    except Exception as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
