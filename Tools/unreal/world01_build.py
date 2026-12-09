"""L_World01: the regional Blender map in Unreal, to walk it and judge its size (item 40 of the week's plan).

Reads what Tools/blender/world01_export.py wrote in Saved/World01/<Area>/ (the FBX files and placements.json), imports
it into /Game/_LocalWorld01/<Area> and builds the level /Game/_LocalWorld01/L_World01. Local only, like the bought
packs: the map's models and the level never go to git (.gitignore). It is a test slice: the textures, the paths and
the density still have to be refined (the owner, 19/10).

- Plain meshes (terrain, paths, structures, fences, water) are one actor each at the origin; the ground and the
  buildings collide with their own triangles (complex as simple), so one walks on them and into the buildings.
- Every model copied around the map is one actor of hierarchical instances (UPTEditorLevelLibrary::SpawnInstances),
  with three LODs; small plants are walked through.
- A sun, a sky light, fog, the forest mood, a town zone ("Aurora"), the player starts and the navigation.

Headless (with rendering, so the materials compile):
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/world01_build.py" -unattended -AllowCommandletRendering
Environment: PT_WORLD01_AREAS=Aurora (default; a comma list of Saved/World01 folders). Last line: "[PT] RESULT: OK".
"""
import json
import math
import os

import unreal

PROJECT_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SOURCE_ROOT = os.path.join(PROJECT_DIR, "Saved", "World01")
DEST_ROOT = "/Game/_LocalWorld01"
MAP = f"{DEST_ROOT}/L_World01"
MOOD = "/Game/TamerOnline/World/Moods/DA_PT_Mood_Forest"
AMBIENT_CUBEMAP = "/Engine/EngineResources/GrayLightTextureCube"
# Copies one walks through (no collision, they never cut the navigation).
WALK_THROUGH = ("ASSET_flowers", "ASSET_fern", "ASSET_bush", "ASSET_hibiscus", "ASSET_planter_round")
# Plain meshes drawn but not collided with (a roof hides when entering later; water is crossed by Surf later).
NO_COLLISION_PLAIN = ("Roofs", "Water")
# The map's ground materials are procedural in Blender (no texture reaches the FBX): the project's own materials
# stand in for them, by a word of the material's name (first match wins).
GROUND_MATERIALS = (("grass", "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Meadow"), ("water", "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Water"),
                    ("sea", "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Water"), ("cascade", "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Water"),
                    ("earth", "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Earth"), ("soil", "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Earth"),
                    ("granite", "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Cliff"), ("slate", "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Stone"),
                    ("dirt", "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Path"), ("sand", "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Sand"),
                    ("limestone", "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Stone"), ("stone", "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Stone"),
                    ("wood", "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Fence"))
# ADR-035 (the owner's walk of 20/10): where Tools/unreal/world01_look.py made the textured ground and water (local, the
# packs' textures), they come first, by the same words.
LOOK = "/Game/_LocalWorld01/Look"
LOOK_GROUND = (("grass", "MI_W01_Grass"), ("sand", "MI_W01_Sand"), ("earth", "MI_W01_Dirt"), ("soil", "MI_W01_Dirt"),
               ("dirt", "MI_W01_Dirt"), ("granite", "MI_W01_Cliff"), ("slate", "MI_W01_Stone"), ("limestone", "MI_W01_Stone"),
               ("stone", "MI_W01_Stone"))
# The map's plain wood (bridges, their rails, fences, the pier) is the project's matte wood (MI_PT_Starter_Fence, by
# GROUND_MATERIALS): the beach pack's planks looked orange and wet on the bridge (the owner, 2026-10-21).
# Copied models drawn in another material (the lamp posts looked strange, 20/10).
MATERIAL_OVERRIDES = (("lamp", "/Game/Beach_Environment/Materials/MI_Metal_Black"),
                      # The Tripo textures of these copies were blotchy: the look's world-projected materials fit any mesh.
                      # The bench and the boat keep their own (the owner, 26/10: the bench's wood and metal looked
                      # right, the projected wood over all of it looked horrible).
                      ("bridge", f"{LOOK}/MI_W01_Wall"), ("log", f"{LOOK}/MI_W01_Wood"),
                      ("cliff", f"{LOOK}/MI_W01_Cliff"), ("cave", f"{LOOK}/MI_W01_Cliff"),
                      ("city_wall", f"{LOOK}/MI_W01_Wall"), ("planter", f"{LOOK}/MI_W01_Wall"))
# Plain meshes that are walls, not streets: where their material would be the street stone, the look's stone wall
# (the owner, 26/10: the cobblestone on Verdélia's wall looked wrong).
WALL_PLAINS = ("City_walls", "City_gates", "Rock_terraces", "Street_furniture")
# Town props of the map drawn with the bought packs instead (local downloads; the owner, 26/10: Verdélia's wall was
# ugly). SkyTown's bench and boat stayed grey with the pack's own materials, so the map keeps its own bench and boat.
# Word of the model's name -> (pack meshes, collides, how it
# is fitted, material for the pack mesh's empty slots or None). "uniform" keeps the piece's proportions at the copy's
# footprint; "length" fills the copy's length and keeps the piece's own height and depth (a low stone fence where the
# map had a tall wall). The piece takes the copy's place and turn (fit_pack_copies), so paths and doors stay clear.
# SkyTown's meshes come without their materials: the pack's own instances are given here.
SKY = "/Game/Fab/SkyTown"
CANAL = "/Game/Singapore_Canal"
FITTED = (("log", ([f"{SKY}/Meshes/SM_WoodenLogs_Birch01", f"{SKY}/Meshes/SM_WoodenLogs_Birch02"], True, "uniform", f"{SKY}/Materials/MI_BirchLogs01")),
          ("city_wall", ([f"{CANAL}/Meshes/SM_StoneFence_01_Long"], True, "length", f"{CANAL}/Materials/MI_StoneMossy_01")))
# A "length" piece's own height and depth are kept, this much larger (the fence reads from the game camera).
FITTED_LENGTH_SIZE = 1.35


mel_lib = unreal.MaterialEditingLibrary


def fresh_instance(name, parent_path):
    """A material instance of the look, made again on every build."""
    path = f"{LOOK}/{name}"
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    instance = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, LOOK, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel_lib.set_material_instance_parent(instance, eal.load_asset(parent_path))
    return instance


def building_look(component):
    """The colour-atlas materials of the version-05 buildings and roofs: drawn by M_W01_Building (planks, tiles, plaster)."""
    # Off for now: it darkened the houses and is unfinished (the owner, 20/10: the night list first, the look later).
    if not BUILDING_LOOK or component is None or not eal.does_asset_exist(f"{LOOK}/M_W01_Building"):
        return
    for slot in range(component.get_num_materials()):
        current = component.get_material(slot)
        name = current.get_name().lower() if current else ""
        if not ("building" in name or "roof" in name) or not isinstance(current, unreal.MaterialInstance):
            continue
        atlas = mel_lib.get_material_instance_texture_parameter_value(current, "DiffuseColorMap")
        if not atlas:
            continue
        path = f"{LOOK}/MI_W01_{current.get_name()}"
        if eal.does_asset_exist(path) and path in BUILT_LOOKS:
            component.set_material(slot, eal.load_asset(path))
            continue
        instance = fresh_instance(f"MI_W01_{current.get_name()}", f"{LOOK}/M_W01_Building")
        mel_lib.set_material_instance_texture_parameter_value(instance, "AtlasTex", atlas)
        eal.save_loaded_asset(instance)
        BUILT_LOOKS.add(path)
        component.set_material(slot, instance)


BUILT_LOOKS = set()
BUILDING_LOOK = False


def is_grass_ground(world, x, y, top):
    """Grass ground: a grass material by name, or a baked ground whose picture is green there."""
    surface = unreal.PTEditorLevelLibrary.surface_at(world, x, y, top)
    lower = surface.lower()
    if "grass" in lower or "meadow" in lower:
        return True
    if "baked" not in lower:
        return False
    c = unreal.PTEditorLevelLibrary.ground_color_at(world, x, y, top)
    return c.a >= 0.0 and c.g > c.r * 1.08 and c.g > c.b * 1.2


def ground_stand_in(name):
    """The material that stands in for a Blender ground material: the textured look first, else the project's."""
    for word, look in LOOK_GROUND:
        if word in name and eal.does_asset_exist(f"{LOOK}/{look}"):
            return f"{LOOK}/{look}"
    return next((path for word, path in GROUND_MATERIALS if word in name), None)
# The map's own trees and plants lost too much in the reduction (the owner, 19/10): each copy of these models is drawn
# with the approved art test's pack instead (Tools/unreal/art_composed_map.py, SoStylized), at the copy's place and
# turn, a size of its own. Word of the model's name -> (pack meshes, collides, size range). First match wins. The trees are
# sized like the composed art test (the owner, 21/10: World01's trees were too large); the map's rocks and
# boulders are the pack's too (their own texture looked strange).
SO = "/Game/SoStylized/Environment"
BEACH = "/Game/Beach_Environment/Meshes"
# Native-mesh scale ranges copied from Tools/unreal/art_composed_map.py (TREE, BIG_TREE, BUSH, FERN, FLOWER,
# ROCK, MID_ROCK). Keep the same ruler for both maps. Palms are absent from that test: use its regular TREE range.
PACK_TREE, PACK_BIG_TREE = (0.30, 0.42), (0.20, 0.25)
PACK_BUSH, PACK_FERN, PACK_FLOWER = (0.45, 0.75), (0.5, 0.8), (0.45, 0.7)
PACK_ROCK, PACK_MID_ROCK = (0.35, 0.7), (0.25, 0.4)
REPLACEMENTS = (
    ("hero_tree", ([f"{SO}/Trees/Oak/SM_OakTreeLarge{i}" for i in (1, 2, 3)], True, PACK_BIG_TREE)),
    ("palm", ([f"{BEACH}/SM_Palm_01", f"{BEACH}/SM_palm_02", f"{BEACH}/SM_palm_03"], True, PACK_TREE)),
    ("pine", ([f"{SO}/Trees/Fir/SM_FirTree{i}" for i in (1, 2, 3, 4, 5)], True, PACK_TREE)),
    ("yellow", ([f"{SO}/Trees/Birch/SM_BirchTree{i}" for i in (1, 2, 3)], True, PACK_TREE)),
    ("umbrella", ([f"{SO}/Trees/Oak/SM_OakTreeLarge{i}" for i in (1, 2)], True, PACK_BIG_TREE)),
    ("rock_tall", ([f"{SO}/Rocks/Classic/SM_BoulderClassic{i}" for i in (1, 2, 3, 4, 5)], True, PACK_MID_ROCK)),
    ("rock", ([f"{SO}/Rocks/Classic/SM_RockClassic{i}" for i in (1, 2, 3, 4, 5, 6)], True, PACK_ROCK)),
    ("tree", ([f"{SO}/Trees/Oak/SM_OakTree{i}" for i in (1, 2, 3, 4)], True, PACK_TREE)),
    ("medium", ([f"{SO}/Trees/Oak/SM_OakTree{i}" for i in (1, 2, 3, 4)], True, PACK_TREE)),
    ("fern", ([f"{SO}/Foliage/SM_Fern{i}" for i in (1, 2, 3)], False, PACK_FERN)),
    ("bush", ([f"{SO}/Foliage/SM_Bush{i}" for i in (1, 2, 3)], False, PACK_BUSH)),
    ("hibiscus", ([f"{SO}/Foliage/SM_Flower_{n}" for n in ("TulipsRed", "TulipsPink", "TulipsYellow", "DaffodilsPink")], False, PACK_FLOWER)),
    ("flowers", ([f"{SO}/Foliage/SM_Flower_{n}" for n in ("Daisies1", "DaffodilsYellow", "Allium", "TulipsOrange", "Foxtails1")], False, PACK_FLOWER)),
)
# Grass over every ground that is grass (PM_PT_Grass), not only around the tall-grass patches (the owner, 20/10: very
# little grass): a jittered grid of this step (cm), this many tufts a point. The density still follows the quality.
GROUND_GRASS_STEP = 200.0
# The ground grass of every pack that is here (local downloads): (mesh, height range cm, family). A family leads in
# each GRASS_CELL; GRASS_MIXED_SHARE of the tufts are any family, GRASS_FLOWER_SHARE are flowers (26/10).
# Only the stylized pack's grass and flowers draw right from the game camera (26/10, by picture: the grass of
# Kobo_Nature, the mega kit, SkyTown, Wildlands and JustB came out red, blue or dark), so the variety is its two grass
# meshes in three tones (Tools/unreal/world01_look.py, GRASS_TONES) and its flowers. A fourth entry is a material for
# every slot.
GRASS_TONE_LUSH, GRASS_TONE_DRY = f"{LOOK}/MI_W01_GrassLush", f"{LOOK}/MI_W01_GrassDry"
GROUND_GRASS = ((f"{SO}/Foliage/SM_Grass1", (40.0, 60.0), "so"), (f"{SO}/Foliage/SM_Grass2", (40.0, 60.0), "so"),
                (f"{SO}/Foliage/SM_Grass1", (45.0, 70.0), "lush", GRASS_TONE_LUSH), (f"{SO}/Foliage/SM_Grass2", (45.0, 70.0), "lush", GRASS_TONE_LUSH),
                (f"{SO}/Foliage/SM_Grass1", (30.0, 50.0), "dry", GRASS_TONE_DRY), (f"{SO}/Foliage/SM_Grass2", (30.0, 50.0), "dry", GRASS_TONE_DRY),
                (f"{SO}/Foliage/SM_Flower_Daisies1", (25.0, 40.0), "flower"), (f"{SO}/Foliage/SM_Flower_DaffodilsYellow", (25.0, 40.0), "flower"),
                (f"{SO}/Foliage/SM_Flower_Allium", (30.0, 45.0), "flower"), (f"{SO}/Foliage/SM_Flower_TulipsOrange", (25.0, 40.0), "flower"))
GRASS_CELL = 1400.0
GRASS_MIXED_SHARE = 0.25
GRASS_FLOWER_SHARE = 0.05
# Copied models whose leaves fade near the trainer (the trees; not the bushes, ferns or flowers).
CANOPY_WORDS = ("hero_tree", "palm", "pine", "yellow", "umbrella", "tree", "medium")
GROUND_GRASS_PER_POINT = 3
# Grass tufts around every tall-grass patch of the map, with the pack's wind (the owner: grass that moves). The density
# follows the graphics quality (foliage density scaling of the instances).
GRASS = ([f"{SO}/Foliage/SM_Grass1", f"{SO}/Foliage/SM_Grass2"], f"{SO}/Foliage/Materials/MI_Grass_NoRVT")
GRASS_PER_PATCH = 36
GRASS_RADIUS = 520.0
WATER_MATERIAL = f"{SO}/Water/Materials/MI_Water"
OCEAN_MATERIAL = f"{SO}/Water/Materials/MI_Ocean"
# LODs of a copied model: (share of the triangles, screen size).
LODS = ((1.0, 1.0), (0.5, 0.35), (0.2, 0.12))

eal = unreal.EditorAssetLibrary
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


class StageFailed(Exception):
    pass


def log(message):
    unreal.log(f"[PT] {message}")


def import_fbx(path, dest_dir):
    """One FBX as one static mesh (its materials and textures beside it); returns the mesh."""
    name = os.path.splitext(os.path.basename(path))[0]
    asset_path = f"{dest_dir}/{name}"
    if eal.does_asset_exist(asset_path):
        return eal.load_asset(asset_path)
    options = unreal.FbxImportUI()
    options.set_editor_property("import_mesh", True)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("import_materials", True)
    options.set_editor_property("import_textures", True)
    options.set_editor_property("import_animations", False)
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    data = options.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes", True)
    data.set_editor_property("auto_generate_collision", False)
    data.set_editor_property("generate_lightmap_u_vs", False)
    data.set_editor_property("convert_scene", True)
    data.set_editor_property("force_front_x_axis", False)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", dest_dir)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", options)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = eal.load_asset(asset_path)
    if mesh is None:
        raise StageFailed(f"could not import {path}")
    return mesh


def collide_with_triangles(mesh):
    body = mesh.get_editor_property("body_setup")
    if body is not None:
        body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    eal.save_loaded_asset(mesh, only_if_is_dirty=False)


def give_lods(mesh):
    mesh_sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.EditorStaticMeshLibrary
    if mesh_sub.get_lod_count(mesh) >= len(LODS):
        return
    options = unreal.StaticMeshReductionOptions()
    settings = []
    for share, screen in LODS:
        step = unreal.StaticMeshReductionSettings()
        step.set_editor_property("percent_triangles", share)
        step.set_editor_property("screen_size", screen)
        settings.append(step)
    options.set_editor_property("reduction_settings", settings)
    options.set_editor_property("auto_compute_lod_screen_size", False)
    mesh_sub.set_lods(mesh, options)
    eal.save_loaded_asset(mesh, only_if_is_dirty=False)


def stable_pick(transform, count, salt=0):
    """The same choice for the same place on every build (a hash of the place, never a random roll)."""
    t = transform.translation
    return (int(abs(t.x) * 7 + abs(t.y) * 13 + salt * 31)) % max(count, 1)


def pack_size(transform, size_range):
    """A stable native-mesh scale inside the composed test's range; independent of Blender's copy scale."""
    return size_range[0] + (size_range[1] - size_range[0]) * stable_pick(transform, 100, 7) / 99.0


def place_pack_copies(world, area, name, transforms, replacement, folder):
    """The copies of a model drawn with pack meshes: each copy keeps its place and turn, takes one of the meshes and a
    uniform scale within the composed test's range, relative to the pack mesh's native size."""
    paths, solid, size_range = replacement
    meshes = [eal.load_asset(p) for p in paths if eal.does_asset_exist(p)]
    if not meshes:
        log(f"{area}: no pack mesh for {name}; the copies are left out")
        return
    groups = {}
    for transform in transforms:
        index = stable_pick(transform, len(meshes))
        # The matrix's scale belongs to the Blender model, not this replacement. Start from the pack's native
        # size on every axis, with deterministic variation inside the test area's range (no extra multiplier).
        size = pack_size(transform, size_range)
        yaw = transform.rotation.rotator().yaw
        groups.setdefault(index, []).append(unreal.Transform(transform.translation, unreal.Rotator(0.0, 0.0, yaw), unreal.Vector(size, size, size)))
    canopy = any(word in name.lower() for word in CANOPY_WORDS)
    for index, group in groups.items():
        actor = unreal.PTEditorLevelLibrary.spawn_instances(world, meshes[index], group, f"{area}_{name}_{meshes[index].get_name()}", solid)
        if actor:
            actor.set_folder_path(folder)
            component = actor.get_component_by_class(unreal.HierarchicalInstancedStaticMeshComponent)
            if canopy and component:
                # The leaves of a tree near the trainer fade (UPTViewOcclusionSubsystem writes custom data 0).
                component.set_num_custom_data_floats(1)
                component.component_tags = list(component.component_tags) + ["PTCanopy"]


def box_of(mesh):
    """A mesh's local box: (centre x, y, z), (half x, y, z)."""
    box = mesh.get_bounding_box()
    low, high = box.min, box.max
    return ((low.x + high.x) * 0.5, (low.y + high.y) * 0.5, (low.z + high.z) * 0.5), ((high.x - low.x) * 0.5, (high.y - low.y) * 0.5, (high.z - low.z) * 0.5)


def fit_pack_copies(world, area, name, source, transforms, fitted, folder):
    """The copies of a map model drawn with pack pieces that fill the same box: the piece's long side lies along the
    copy's long side, its bottom on the copy's bottom, its middle on the copy's middle."""
    paths, solid, mode, fill = fitted
    meshes = [eal.load_asset(p) for p in paths if eal.does_asset_exist(p)]
    if not meshes:
        return False
    fill = eal.load_asset(fill) if fill and eal.does_asset_exist(fill) else None
    (scx, scy, scz), (sex, sey, sez) = box_of(source)
    groups = {}
    for transform in transforms:
        index = stable_pick(transform, len(meshes))
        (pcx, pcy, pcz), (pex, pey, pez) = box_of(meshes[index])
        scale = transform.scale3d
        tx, ty, tz = sex * abs(scale.x), sey * abs(scale.y), sez * abs(scale.z)
        yaw = transform.rotation.rotator().yaw
        turn = 0.0
        if (tx >= ty) != (pex >= pey):
            turn, pcx, pcy, pex, pey = 90.0, -pcy, pcx, pey, pex  # the piece turned a quarter, in the copy's frame
        if mode == "length":
            along = (tx if tx >= ty else ty) / max(pex if tx >= ty else pey, 1.0)
            k = (along, FITTED_LENGTH_SIZE, FITTED_LENGTH_SIZE) if tx >= ty else (FITTED_LENGTH_SIZE, along, FITTED_LENGTH_SIZE)
        else:
            ratio = (tx / max(pex, 1.0) + ty / max(pey, 1.0)) * 0.5
            k = (ratio, ratio, ratio)
        centre = transform.transform_location(unreal.Vector(scx, scy, scz))
        bottom = centre.z - tz
        rad = math.radians(yaw)
        ox, oy = pcx * k[0], pcy * k[1]
        place = unreal.Vector(centre.x - (ox * math.cos(rad) - oy * math.sin(rad)), centre.y - (ox * math.sin(rad) + oy * math.cos(rad)),
                              bottom - (pcz - pez) * k[2])
        # The quarter turn is applied to the piece before its scale: the scale axes are the piece's own.
        piece_scale = unreal.Vector(k[1], k[0], k[2]) if turn else unreal.Vector(*k)
        groups.setdefault(index, []).append(unreal.Transform(place, unreal.Rotator(0.0, 0.0, yaw + turn), piece_scale))
    for index, group in groups.items():
        if solid:
            collide_with_triangles(meshes[index])
        actor = unreal.PTEditorLevelLibrary.spawn_instances(world, meshes[index], group, f"{area}_{name}_{meshes[index].get_name()}", solid)
        if actor:
            actor.set_folder_path(folder)
            component = actor.get_component_by_class(unreal.HierarchicalInstancedStaticMeshComponent)
            for slot, entry in enumerate(meshes[index].static_materials):
                if component and fill and entry.material_interface is None:
                    component.set_material(slot, fill)
    log(f"{area}: {name} drawn with {', '.join(m.get_name() for m in meshes)} ({len(transforms)} copies, {mode})")
    return True


def place_grass(world, reports):
    """Tufts of the pack's grass around each tall-grass patch, on the ground (no collision, density by quality)."""
    meshes = [eal.load_asset(p) for p in GRASS[0] if eal.does_asset_exist(p)]
    material = eal.load_asset(GRASS[1]) if eal.does_asset_exist(GRASS[1]) else None
    if not meshes:
        log("grass: the pack's grass is not here")
        return
    groups = [[] for _ in meshes]
    for report in reports:
        for x, y, z in report.get("grass_spots", []):
            for n in range(GRASS_PER_PATCH):
                angle = (n * 137.5 + x * 0.01) % 360.0
                reach = GRASS_RADIUS * ((n * 0.618) % 1.0) ** 0.5
                gx, gy = x + reach * math.cos(math.radians(angle)), y + reach * math.sin(math.radians(angle))
                floor = ground_height(world, gx, gy, z + 1500.0)
                if floor is None:
                    continue
                size = 0.8 + 0.4 * ((n * 0.37) % 1.0)
                groups[n % len(meshes)].append(unreal.Transform(unreal.Vector(gx, gy, floor), unreal.Rotator(0.0, 0.0, angle), unreal.Vector(size, size, size)))
    placed = 0
    for mesh, group in zip(meshes, groups):
        if not group:
            continue
        actor = unreal.PTEditorLevelLibrary.spawn_instances(world, mesh, group, f"World01_Grass_{mesh.get_name()}", False, True)
        if actor:
            actor.set_folder_path("World01/Grass")
            component = actor.get_component_by_class(unreal.HierarchicalInstancedStaticMeshComponent)
            if component and material:
                set_every_slot(component, material)
            placed += len(group)
    log(f"grass: {placed} tufts")


def set_every_slot(component, material):
    """The pack grass's far LODs have their own materials that read a virtual texture this map has none of (they
    drew black, 26/10): every slot takes the given one."""
    for slot in range(component.get_num_materials()):
        component.set_material(slot, material)


def ground_grass_kinds():
    """The ground grass that is here: (mesh, its native height cm, height range cm, material or None, family)."""
    kinds = []
    no_rvt = eal.load_asset(GRASS[1]) if eal.does_asset_exist(GRASS[1]) else None
    for path, heights, family, *own in GROUND_GRASS:
        if not eal.does_asset_exist(path):
            continue
        mesh = eal.load_asset(path)
        native = max(box_of(mesh)[1][2] * 2.0, 1.0)
        material = eal.load_asset(own[0]) if own and eal.does_asset_exist(own[0]) else (no_rvt if "/SM_Grass" in path else None)
        kinds.append((mesh, native, heights, material, family))
    return kinds


def place_ground_grass(world, low, high):
    """Tufts over every ground that is grass (its physical material is PM_PT_Grass), on a jittered grid. The ground is
    split in cells of GRASS_CELL; each cell has a leading grass family (most of its tufts) and a few of the others, and
    flowers here and there (the owner, 26/10: few kinds of grass, the routes looked stiff)."""
    grass_kinds = ground_grass_kinds()
    if not grass_kinds:
        return
    families = sorted({k[4] for k in grass_kinds if k[4] != "flower"})
    groups = [[] for _ in grass_kinds]
    top = high[2] + 3000.0
    # Never under water: the water meshes' boxes and tops (they have no collision, the trace finds the bed below).
    waters = []
    for actor in actors_sub.get_all_level_actors():
        if actor.get_actor_label().endswith("_Water"):
            origin, extent = actor.get_actor_bounds(False)
            waters.append((origin.x - extent.x, origin.x + extent.x, origin.y - extent.y, origin.y + extent.y, origin.z + extent.z))
    step = GROUND_GRASS_STEP
    count = 0
    kinds = {}
    y = low[1]
    row = 0
    while y < high[1]:
        x = low[0] + (row % 2) * step * 0.5
        while x < high[0]:
            for n in range(GROUND_GRASS_PER_POINT):
                jx = x + ((count * 0.618 + n * 0.37) % 1.0 - 0.5) * step
                jy = y + ((count * 0.414 + n * 0.73) % 1.0 - 0.5) * step
                count += 1
                grassy = is_grass_ground(world, jx, jy, top)
                kinds[grassy] = kinds.get(grassy, 0) + 1
                if not grassy:
                    continue
                floor = ground_height(world, jx, jy, top)
                if floor is None or any(x0 <= jx <= x1 and y0 <= jy <= y1 and floor < z + 15.0 for x0, x1, y0, y1, z in waters):
                    continue
                roll = (count * 0.7548 + n * 0.5698) % 1.0
                cell = (int(math.floor(jx / GRASS_CELL)) * 73856093) ^ (int(math.floor(jy / GRASS_CELL)) * 19349663)
                if roll < GRASS_FLOWER_SHARE:
                    family = "flower"
                elif roll < GRASS_FLOWER_SHARE + GRASS_MIXED_SHARE:
                    family = families[int(roll * 997) % len(families)]
                else:
                    family = families[abs(cell) % len(families)]
                choices = [i for i, k in enumerate(grass_kinds) if k[4] == family] or list(range(len(grass_kinds)))
                index = choices[count % len(choices)]
                mesh, native, (short, tall), _, _ = grass_kinds[index]
                size = (short + (tall - short) * ((count * 0.29) % 1.0)) / native
                groups[index].append(unreal.Transform(unreal.Vector(jx, jy, floor), unreal.Rotator(0.0, 0.0, (count * 47.0) % 360.0), unreal.Vector(size, size, size)))
            x += step
        y += step
        row += 1
    placed = 0
    for (mesh, _, _, material, family), group in zip(grass_kinds, groups):
        # A few large batches, so far ones are culled as a whole.
        for start in range(0, len(group), 8000):
            part = group[start:start + 8000]
            actor = unreal.PTEditorLevelLibrary.spawn_instances(world, mesh, part, f"World01_GroundGrass_{family}_{mesh.get_name()}_{start // 8000}", False, True)
            if actor:
                actor.set_folder_path("World01/Grass")
                component = actor.get_component_by_class(unreal.HierarchicalInstancedStaticMeshComponent)
                if component and material:
                    set_every_slot(component, material)
                placed += len(part)
        log(f"ground grass: {family} {mesh.get_name()} {len(group)}")
    log(f"ground grass: {placed} tufts on grass ground (surfaces: {sorted(kinds.items(), key=lambda k: -k[1])[:6]})")


def to_transform(rows):
    matrix = unreal.Matrix(unreal.Plane(*rows[0]), unreal.Plane(*rows[1]), unreal.Plane(*rows[2]), unreal.Plane(*rows[3]))
    return matrix.transform()


def cap_textures(dest):
    """The map's textures at 2048 at most (the Tripo and baked ones come at 4096; docs/budgets.md)."""
    capped = 0
    for path in eal.list_assets(dest, recursive=True, include_folder=False):
        texture = eal.load_asset(path)
        if isinstance(texture, unreal.Texture2D) and texture.get_editor_property("max_texture_size") != TEXTURE_CAP:
            texture.set_editor_property("max_texture_size", TEXTURE_CAP)
            eal.save_loaded_asset(texture, only_if_is_dirty=False)
            capped += 1
    return capped


# A water surface whose top and bottom differ more than this (cm) is a stream or a cascade running downhill: it gets
# no swim volume (a flat box at its top would cover its banks).
WATER_FLAT = 30.0
WATER_DEPTH = 1200.0


def place_water_volumes(area, folder, report, water_actor):
    """One swim volume per flat water surface of the area (its top on the surface). The largest keeps the name
    "<Area>_WaterVolume" (the fishing spots use it); the others are "<Area>_<n>_WaterVolume"."""
    boxes = [b for b in report.get("water", []) if b["max"][2] - b["min"][2] <= WATER_FLAT]
    if not report.get("water"):
        # An older export without per-surface boxes: the whole actor's box, as before.
        origin, extent = water_actor.get_actor_bounds(False)
        boxes = [{"min": [origin.x - extent.x, origin.y - extent.y, origin.z - extent.z],
                  "max": [origin.x + extent.x, origin.y + extent.y, origin.z + extent.z]}]
    boxes.sort(key=lambda b: -(b["max"][0] - b["min"][0]) * (b["max"][1] - b["min"][1]))
    for index, box in enumerate(boxes):
        low, high = box["min"], box["max"]
        middle = unreal.Vector((low[0] + high[0]) / 2.0, (low[1] + high[1]) / 2.0, high[2] - WATER_DEPTH / 2.0)
        volume = actors_sub.spawn_actor_from_class(unreal.PTWaterVolume, middle)
        if volume:
            volume.set_actor_scale3d(unreal.Vector((high[0] - low[0]) / 200.0, (high[1] - low[1]) / 200.0, WATER_DEPTH / 200.0))
            volume.set_actor_label(f"{area}_WaterVolume" if index == 0 else f"{area}_{index}_WaterVolume")
            volume.set_folder_path(folder)
    log(f"{area}: {len(boxes)} water volumes ({len(report.get('water', [])) - len(boxes) if report.get('water') else 0} running water left without one)")


def build_area(area, world):
    source = os.path.join(SOURCE_ROOT, area)
    report_path = os.path.join(source, "placements.json")
    if not os.path.exists(report_path):
        raise StageFailed(f"{report_path} not found: run Tools/blender/world01_export.py for {area} first")
    with open(report_path, encoding="utf-8") as handle:
        report = json.load(handle)
    dest = f"{DEST_ROOT}/{area}"
    folder = f"World01/{area}"
    for plain in report["plain"]:
        mesh = import_fbx(os.path.join(source, plain["file"]), dest)
        collides = plain["name"] not in NO_COLLISION_PLAIN
        if collides:
            collide_with_triangles(mesh)
        actor = actors_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0.0, 0.0, 0.0))
        if actor is None:
            raise StageFailed(f"could not place {plain['name']}")
        actor.set_actor_label(f"{area}_{plain['name']}")
        actor.set_folder_path(folder)
        component = actor.static_mesh_component
        component.set_static_mesh(mesh)
        component.set_mobility(unreal.ComponentMobility.STATIC)
        component.set_collision_profile_name("BlockAll" if collides else "NoCollision")
        if plain["name"] == "Water":
            # Deep water asks for Surf (night item 1): a water volume whose top is the surface (the body swims once its
            # middle goes under it, so the shallows are walked).
            place_water_volumes(area, folder, report, actor)
            # Water that moves (the pack's): the open sea around the map, fresh water elsewhere.
            look = f"{LOOK}/M_W01_Ocean" if area == "Regional" else f"{LOOK}/M_W01_Water"
            water = eal.load_asset(look) if eal.does_asset_exist(look) else eal.load_asset(OCEAN_MATERIAL if area == "Regional" else WATER_MATERIAL)
            for slot in range(component.get_num_materials()):
                if water:
                    component.set_material(slot, water)
            continue
        for slot in range(component.get_num_materials()):
            current = component.get_material(slot)
            name = current.get_name().lower() if current else ""
            if "baked" in name and current and eal.does_asset_exist(f"{LOOK}/M_W01_Blend"):
                # A ground Blender baked into one picture: the picture says where grass, dirt and stone are, the packs'
                # textures are drawn there (ADR-035; the bake itself looked flat and blurry).
                baked = mel_lib.get_material_instance_texture_parameter_value(current, "DiffuseColorMap")
                if baked:
                    blend = fresh_instance(f"MI_W01_{current.get_name()}", f"{LOOK}/M_W01_Blend")
                    mel_lib.set_material_instance_texture_parameter_value(blend, "BakedTex", baked)
                    eal.save_loaded_asset(blend)
                    component.set_material(slot, blend)
                    continue
            stand_in = ground_stand_in(name)
            if stand_in == f"{LOOK}/MI_W01_Stone" and plain["name"] in WALL_PLAINS and eal.does_asset_exist(f"{LOOK}/MI_W01_Wall"):
                stand_in = f"{LOOK}/MI_W01_Wall"
            if stand_in and eal.does_asset_exist(stand_in):
                component.set_material(slot, eal.load_asset(stand_in))
        building_look(component)
    # The roofs of plain buildings, one by one (hidden while their player is inside).
    roofs = report.get("roofs", [])
    for roof_info in roofs:
        # A thin piece (an eave, a collar) hides with the biggest roof whose footprint holds its middle.
        x, y = roof_info["at"][0], roof_info["at"][1]
        holders = [r for r in roofs if abs(x - r["at"][0]) <= r["half"][0] and abs(y - r["at"][1]) <= r["half"][1]]
        big = max(holders, key=lambda r: r["half"][0] * r["half"][1]) if holders else roof_info
        roof_info["half"] = [max(roof_info["half"][0], big["half"][0] + abs(x - big["at"][0])), max(roof_info["half"][1], big["half"][1] + abs(y - big["at"][1]))]
        mesh = import_fbx(os.path.join(source, roof_info["file"]), dest)
        roof = actors_sub.spawn_actor_from_class(unreal.PTRoofActor, unreal.Vector(*roof_info["at"]), unreal.Rotator(0.0, 0.0, 0.0))
        roof.set_actor_label(f"{area}_{os.path.splitext(roof_info['file'])[0]}")
        roof.set_folder_path(folder)
        roof_mesh = roof.get_editor_property("mesh")
        roof_mesh.set_static_mesh(mesh)
        roof_mesh.set_collision_profile_name("NoCollision")
        building_look(roof_mesh)
        roof.set_editor_property("inside_extent", unreal.Vector2D(*roof_info["half"]))
    by_asset = {}
    for copy in report["instances"]:
        by_asset.setdefault(copy["asset"], []).append(to_transform(copy["matrix"]))
    for name, transforms in sorted(by_asset.items()):
        info = report["assets"].get(name)
        if not info:
            continue
        fitted = next((choice for word, choice in FITTED if word in name[len("ASSET_"):].lower()), None)
        if fitted and fit_pack_copies(world, area, name, import_fbx(os.path.join(source, info["file"]), dest), transforms, fitted, folder):
            continue
        replacement = next((choice for word, choice in REPLACEMENTS if word in name[len("ASSET_"):].lower()), None)
        if replacement:
            place_pack_copies(world, area, name, transforms, replacement, folder)
            continue
        mesh = import_fbx(os.path.join(source, info["file"]), dest)
        give_lods(mesh)
        if "roof" in name:
            # A roof is hidden on a machine while its player stands inside the building (no collision: the camera
            # and the player go under it).
            for index, transform in enumerate(transforms):
                roof = actors_sub.spawn_actor_from_class(unreal.PTRoofActor, transform.translation, transform.rotation.rotator())
                roof.set_actor_scale3d(transform.scale3d)
                roof.set_actor_label(f"{area}_{name}_{index}")
                roof.set_folder_path(folder)
                roof_mesh = roof.get_editor_property("mesh")
                roof_mesh.set_static_mesh(mesh)
                roof_mesh.set_collision_profile_name("NoCollision")
                building_look(roof_mesh)
                origin, extent = roof.get_actor_bounds(False)
                roof.set_editor_property("inside_extent", unreal.Vector2D(extent.x, extent.y))
            continue
        solid = name not in WALK_THROUGH
        if solid:
            collide_with_triangles(mesh)
        actor = unreal.PTEditorLevelLibrary.spawn_instances(world, mesh, transforms, f"{area}_{name}", solid)
        if actor is None:
            raise StageFailed(f"could not place the copies of {name}")
        actor.set_folder_path(folder)
        override = next((path for word, path in MATERIAL_OVERRIDES if word in name.lower()), None)
        component = actor.get_component_by_class(unreal.HierarchicalInstancedStaticMeshComponent)
        if override and eal.does_asset_exist(override):
            for slot in range(component.get_num_materials() if component else 0):
                component.set_material(slot, eal.load_asset(override))
        else:
            building_look(component)
    log(f"{area}: {cap_textures(dest)} textures capped at {TEXTURE_CAP}")
    log(f"{area}: {len(report['plain'])} meshes, {len(by_asset)} models, {len(report['instances'])} copies")
    return report


NPC_BP = "/Game/TamerOnline/Interaction/BP_PT_Npc"
SIGN_BP = "/Game/TamerOnline/Interaction/BP_PT_Sign"
CHEST_BP = "/Game/TamerOnline/Interaction/BP_PT_Chest"
PROP_DIR = "/Game/TamerOnline/Materials/Props"
# People inside the buildings, by the copied model they stand in: (model, label, offset x, y from its place in cm, yaw,
# flags, dialogue). The Center has the healer and, beside her, the creature computer (placed by the same table).
INSIDE = (("ASSET_v_center", "Npc_World01_Healer", 330.0, 0.0, 180.0, ("heals_team",), "Healer"),
          ("ASSET_v_center", "Computer_World01_Center", 300.0, 450.0, 180.0, ("computer",), None),
          ("ASSET_v_mart", "Npc_World01_Mart", 280.0, 0.0, 180.0, (), "Mart"),
          # Aurora's lab is a plain building: its people stand by its roof (the professor offers the first creature).
          ("Laboratory_roof", "Npc_World01_Professor", 280.0, 0.0, 180.0, ("offers_starter",), "Professor"),
          ("Laboratory_roof", "Npc_World01_Healer_Pallet", 280.0, -350.0, 180.0, ("heals_team",), "Healer"),
          ("Laboratory_roof", "Npc_World01_Citizen_Pallet", 280.0, 350.0, 180.0, (), "Citizen"),
          ("ASSET_house_pallet", "Npc_World01_Mom", 100.0, 0.0, 180.0, ("heals_team",), "Mom"))

# Doors (night item 11): every building of version 05 has a 1.6 x 2.4 m opening in the middle of its front wall
# (Tools/blender/world01_v05_05_buildings.py); its depth in metres says how far the wall is from the copy's place.
# A copied building opens along its local +Y (the copy matrix's second row); the lab is a plain building, found by its
# roof, whose front is the map's -X (the export's turn). Walls are 0.25 m.
DOOR_DEPTHS = {"ASSET_house_pallet": 6.4, "ASSET_v_center": 16.8, "ASSET_v_mart": 14.0,
               "ASSET_v05_house_1": 10.6, "ASSET_v05_house_2": 10.6, "ASSET_v05_house_3": 10.6}
LAB_ROOF, LAB_DEPTH, LAB_WALL_HEIGHT = "Laboratory_roof", 16.0, 640.0
DOOR_WIDTH, DOOR_HEIGHT, WALL = 160.0, 240.0, 25.0
# The basic furniture, in a building's own frame: (model, label, across the wall cm, inward from its middle cm,
# size x (across), y (inward), z in cm, fallback look, optional mesh, mesh turn).
FURNITURE_DIR = f"{DEST_ROOT}/Furniture"
FURNITURE = (("ASSET_v_center", "Counter", 0.0, 230.0, 420.0, 60.0, 100.0, "Trunk", "SM_W01_CenterCounter", 0.0),
             ("ASSET_v_mart", "Counter", 0.0, 180.0, 300.0, 60.0, 100.0, "Trunk", "SM_W01_CenterCounter", 0.0),
             ("ASSET_v_mart", "Shelf_Left", -480.0, -150.0, 60.0, 500.0, 180.0, "Trunk", "SM_W01_Shelf", 90.0),
             ("ASSET_v_mart", "Shelf_Right", 480.0, -150.0, 60.0, 500.0, 180.0, "Trunk", "SM_W01_Shelf", -90.0),
             (LAB_ROOF, "Table", 0.0, 150.0, 220.0, 100.0, 80.0, "Trunk", None, 0.0),
             (LAB_ROOF, "Bench", -600.0, 0.0, 60.0, 400.0, 90.0, "Stone", None, 0.0))


def fit_furniture(mesh, middle, base, size, yaw, turn):
    """Uniformly fit the wanted box (including height), centre XY and put the bounds' bottom on the floor."""
    bounds = mesh.get_bounds()
    extent, origin = bounds.box_extent, bounds.origin
    wanted_x, wanted_y, wanted_z = size
    if abs(turn) == 90.0:
        wanted_x, wanted_y = wanted_y, wanted_x
    if min(extent.x, extent.y, extent.z) <= 0.0:
        raise StageFailed(f"invalid furniture bounds: {mesh.get_name()}")
    factor = min(wanted_x / (2.0 * extent.x), wanted_y / (2.0 * extent.y),
                 wanted_z / (2.0 * extent.z))
    angle = math.radians(yaw + turn)
    offset_x = factor * (origin.x * math.cos(angle) - origin.y * math.sin(angle))
    offset_y = factor * (origin.x * math.sin(angle) + origin.y * math.cos(angle))
    return (unreal.Vector(middle.x - offset_x, middle.y - offset_y, base - (origin.z - extent.z) * factor),
            unreal.Vector(factor, factor, factor), unreal.Rotator(0.0, 0.0, yaw + turn))


def building_frames(reports):
    """Every building's front-door frame: (model, label, door centre (x, y, floor z), across axis, inward axis, depth cm)."""
    frames = []
    for report in reports:
        for index, copy in enumerate(c for c in report["instances"] if c["asset"] in DOOR_DEPTHS):
            rows, depth = copy["matrix"], DOOR_DEPTHS[copy["asset"]] * 100.0
            across = unreal.Vector(rows[0][0], rows[0][1], 0.0).normal()
            front = unreal.Vector(rows[1][0], rows[1][1], 0.0).normal()
            at = unreal.Vector(rows[3][0], rows[3][1], rows[3][2])
            door = at + front * (depth * 0.5 - WALL * 0.5)
            frames.append((copy["asset"], f"{copy['asset'][len('ASSET_'):]}_{index}", door, across, front * -1.0, depth))
        for roof in report.get("roofs", []):
            if LAB_ROOF in roof["file"]:
                depth = LAB_DEPTH * 100.0
                at = unreal.Vector(roof["at"][0], roof["at"][1], roof["at"][2] - LAB_WALL_HEIGHT)
                door = at + unreal.Vector(-1.0, 0.0, 0.0) * (depth * 0.5 - WALL * 0.5)
                frames.append((LAB_ROOF, "Laboratory", door, unreal.Vector(0.0, 1.0, 0.0), unreal.Vector(1.0, 0.0, 0.0), depth))
    return frames


def place_doors_and_rooms(world, reports):
    """An auto door in every building's doorway and the basic furniture inside the Center, the Mart and the lab."""
    cube = eal.load_asset("/Engine/BasicShapes/Cube")
    doors = furniture = 0
    for model, label, door, across, inward, depth in building_frames(reports):
        yaw = math.degrees(math.atan2(across.y, across.x))
        # The floor under the doorway (traced from below the lintel; a roof has no collision).
        floor = ground_height(world, door.x, door.y, door.z + 200.0)
        door = unreal.Vector(door.x, door.y, floor if floor is not None else door.z)
        actor = actors_sub.spawn_actor_from_class(unreal.PTAutoDoor, door - across * (DOOR_WIDTH * 0.5), unreal.Rotator(0.0, 0.0, yaw))
        if actor is None:
            continue
        actor.set_actor_label(f"Door_{label}")
        actor.set_folder_path("World01/Doors")
        actor.set_editor_property("width", DOOR_WIDTH)
        actor.set_editor_property("height", DOOR_HEIGHT)
        material = eal.load_asset(f"{PROP_DIR}/MI_PT_Starter_Trunk")
        if material is not None:
            actor.get_editor_property("panel").set_material(0, material)
        doors += 1
        for where_model, piece, side, ahead, sx, sy, sz, look, mesh_name, turn in FURNITURE:
            if where_model != model:
                continue
            middle = door + inward * (depth * 0.5 - WALL * 0.5 + ahead) + across * side
            under = ground_height(world, middle.x, middle.y, door.z + 200.0)
            base = under if under is not None else door.z
            path = f"{FURNITURE_DIR}/{mesh_name}" if mesh_name else None
            local_mesh = eal.load_asset(path) if path and eal.does_asset_exist(path) else None
            if local_mesh is not None:
                location, scale, rotation = fit_furniture(local_mesh, middle, base, (sx, sy, sz), yaw, turn)
            else:
                if cube is None:
                    continue
                location = unreal.Vector(middle.x, middle.y, base + sz * 0.5)
                scale = unreal.Vector(sx / 100.0, sy / 100.0, sz / 100.0)
                rotation = unreal.Rotator(0.0, 0.0, yaw)
            prop = actors_sub.spawn_actor_from_class(unreal.StaticMeshActor, location, rotation)
            mesh = prop.get_editor_property("static_mesh_component")
            mesh.set_static_mesh(local_mesh if local_mesh is not None else cube)
            prop.set_actor_scale3d(scale)
            if local_mesh is None:
                prop_material = eal.load_asset(f"{PROP_DIR}/MI_PT_Starter_{look}")
                if prop_material is not None:
                    mesh.set_material(0, prop_material)
            prop.set_actor_label(f"{label}_{piece}")
            prop.set_folder_path("World01/Rooms")
            furniture += 1
    log(f"doors: {doors} auto doors, {furniture} pieces of furniture")


SPAWN_DIR = "/Game/TamerOnline/Data/Spawning"
CREATURE_CLASS = "/Game/TamerOnline/Core/BP_Creature_Base.BP_Creature_Base_C"
# Fixed spawn points (the owner, 19/10, mundo.md section 20): each species always at its own places, in the tall grass
# of the area; a table of spawn_tables.csv per species. Route 1 has first forms only.
FIXED_SPAWNS = {"Route1": ("World01_Route1_Creature016", "World01_Route1_Creature013", "World01_Route1_Creature069", "World01_Route1_Creature025")}
SPAWN_POINTS_PER_TABLE = 6
SPAWN_RADIUS = 300.0


def place_spawns(world, reports):
    creature_class = unreal.load_class(None, CREATURE_CLASS)
    placed = 0
    for report in reports:
        area = os.path.basename(report.get("area", "")).replace("_Reference", "")
        tables = FIXED_SPAWNS.get(area, ())
        spots = report.get("grass_spots", [])
        if not tables or not spots or creature_class is None:
            continue
        # Spread over the grass: every n-th patch, one species per point, round-robin.
        wanted = len(tables) * SPAWN_POINTS_PER_TABLE
        step = max(len(spots) // wanted, 1)
        for index in range(min(wanted, len(spots))):
            x, y, z = spots[(index * step) % len(spots)]
            name = tables[index % len(tables)]
            table = eal.load_asset(f"{SPAWN_DIR}/DA_PT_Spawn_{name}")
            if table is None:
                raise StageFailed(f"DA_PT_Spawn_{name} not found: run Tools/unreal/spawn_tables.py first")
            floor = ground_height(world, x, y, z + 2000.0)
            zone = actors_sub.spawn_actor_from_class(unreal.PTSpawnZone, unreal.Vector(x, y, (floor if floor is not None else z) + 50.0))
            zone.set_actor_label(f"Spawn_{name}_{index}")
            zone.set_folder_path("World01/Gameplay")
            zone.set_editor_property("table", table)
            zone.set_editor_property("creature_class", creature_class)
            zone.set_editor_property("radius", SPAWN_RADIUS)
            placed += 1
    log(f"spawns: {placed} fixed points")


# The other pieces of the game in the map (night item 14), by an anchor: a copied model ("asset", name), or a
# tall-grass patch of an area ("grass", area, index). (label, anchor, dx, dy, yaw, kind, settings).
PIECES = (
    ("Npc_World01_Rival", ("asset", "ASSET_hero_tree"), -650.0, -400.0, 0.0, "npc", {"dialogue_id": "Rival", "look_key": "Rival"}),
    ("Npc_World01_VillageHelperLia", ("asset", "ASSET_hero_tree"), -650.0, 400.0, 0.0, "npc", {"dialogue_id": "VillageHelperLia", "look_key": "Mom"}),
    ("Npc_World01_DepotGuard", ("asset", "ASSET_v_center"), 900.0, 600.0, 180.0, "npc", {"opens_depot": True, "dialogue_id": "Depot", "look_key": "Guard"}),
    # The dungeon keeper and its three stages are placed by place_dungeon_area.
    ("Npc_World01_RouteScoutBen", ("grass", "Route1", 40), 700.0, 0.0, -90.0, "npc", {"dialogue_id": "RouteScoutBen", "look_key": "Rival"}),
    ("Npc_World01_BugCatcherMilo", ("grass", "Route1", 140), 700.0, 0.0, 90.0, "npc", {"dialogue_id": "BugCatcherMilo", "look_key": "Mart"}),
    ("Npc_World01_PicnickerJune", ("grass", "Route1", 240), 700.0, 0.0, -90.0, "npc", {"dialogue_id": "PicnickerJune", "look_key": "Mom"}),
    ("Npc_World01_YoungsterTheo", ("grass", "Route1", 340), 700.0, 0.0, 90.0, "npc", {"dialogue_id": "YoungsterTheo", "look_key": "Rival"}),
    ("Mirror_World01_Pallet", ("asset", "ASSET_hero_tree"), 0.0, -900.0, 90.0, "mirror", {}),
    # Field obstacles (night item 30): a small tree to Cut beside Aurora's plaza, a cracked rock beside Route 1's grass.
    ("Obstacle_World01_PalletCut", ("asset", "ASSET_hero_tree"), 0.0, 900.0, 0.0, "obstacle",
     {"capability": "Capability.Cut", "mesh": "/Engine/BasicShapes/Cylinder", "scale": (0.5, 0.5, 1.8), "look": "Trunk"}),
    ("Obstacle_World01_Route1Rock", ("grass", "Route1", 190), 700.0, 0.0, 0.0, "obstacle",
     {"capability": "Capability.RockSmash", "mesh": "/Engine/BasicShapes/Sphere", "scale": (1.6, 1.6, 1.3), "look": "Stone"}),
    # Signs (PTDialogue "Sign.*") and a chest once per character on Route 1 (night item 14).
    ("Sign_World01_Pallet", ("asset", "ASSET_hero_tree"), -900.0, 600.0, 0.0, "sign", {"key": "Sign.World01.Aurora"}),
    ("Sign_World01_Lab", ("roof", "Laboratory_roof"), -1050.0, 300.0, 0.0, "sign", {"key": "Sign.Lab"}),
    ("Sign_World01_Route1", ("grass", "Route1", 0), 700.0, 300.0, 0.0, "sign", {"key": "Sign.World01.Route1"}),
    ("Sign_World01_Viridian", ("asset", "ASSET_v_center"), -1500.0, 600.0, 0.0, "sign", {"key": "Sign.World01.Verdélia"}),
    ("Chest_World01_Route1", ("grass", "Route1", 100), 0.0, 900.0, 0.0, "chest", {}),
)


def anchor_at(reports, anchor):
    """Where an anchor is (cm), or None."""
    if anchor[0] == "roof":
        found = [r["at"] for report in reports for r in report.get("roofs", []) if anchor[1] in r["file"]]
        return found[0] if found else None
    if anchor[0] == "asset":
        found = [c["matrix"][3] for report in reports for c in report["instances"] if c["asset"] == anchor[1]]
        return found[0] if found else None
    for report in reports:
        if report.get("area", "").startswith(anchor[1]):
            spots = report.get("grass_spots", [])
            return spots[anchor[2] % len(spots)] if spots else None
    return None


def place_pieces(world, reports):
    npc_bp = eal.load_asset(NPC_BP) if eal.does_asset_exist(NPC_BP) else None
    placed = 0
    for label, anchor, dx, dy, yaw, kind, settings in PIECES:
        at = anchor_at(reports, anchor)
        if at is None:
            log(f"pieces: no anchor for {label}")
            continue
        x, y = at[0] + dx, at[1] + dy
        floor = ground_height(world, x, y, at[2] + 1500.0)
        where = unreal.Vector(x, y, (floor if floor is not None else at[2]) + 5.0)
        if kind in ("sign", "chest"):
            blueprint = eal.load_asset(SIGN_BP if kind == "sign" else CHEST_BP)
            if blueprint is None:
                continue
            actor = actors_sub.spawn_actor_from_class(blueprint.generated_class(), where, unreal.Rotator(0.0, 0.0, yaw))
            if kind == "sign":
                actor.set_editor_property("sign_key", settings["key"])
        elif kind == "obstacle":
            actor = actors_sub.spawn_actor_from_class(unreal.PTFieldObstacle, where, unreal.Rotator(0.0, 0.0, yaw))
            tag = unreal.GameplayTag()
            tag.import_text(f'(TagName="{settings["capability"]}")')
            actor.set_editor_property("required_capability", tag)
            body = actor.get_editor_property("body")
            body.set_static_mesh(eal.load_asset(settings["mesh"]))
            body.set_relative_scale3d(unreal.Vector(*settings["scale"]))
            body.set_relative_location(unreal.Vector(0.0, 0.0, 50.0 * settings["scale"][2]), False, False)
            material = eal.load_asset(f"{PROP_DIR}/MI_PT_Starter_{settings['look']}")
            if material is not None:
                body.set_material(0, material)
        elif kind == "mirror":
            actor = actors_sub.spawn_actor_from_class(unreal.PTMirrorActor, where, unreal.Rotator(0.0, 0.0, yaw))
            for component, look in ((actor.get_editor_property("frame"), "Trunk"), (actor.get_editor_property("glass"), "Water")):
                material = eal.load_asset(f"{PROP_DIR}/MI_PT_Starter_{look}")
                if material is not None:
                    component.set_material(0, material)
        elif npc_bp is not None:
            actor = actors_sub.spawn_actor_from_class(npc_bp.generated_class(), where, unreal.Rotator(0.0, 0.0, yaw))
            for key, value in settings.items():
                if key == "room":
                    actor.set_editor_property("dungeon_room", unreal.Vector(value[0], value[1], 0.0))
                else:
                    actor.set_editor_property(key, value)
        else:
            continue
        actor.set_actor_label(label)
        actor.set_folder_path("World01/Gameplay")
        if label in ("Npc_World01_Rival", "Npc_World01_VillageHelperLia"):
            log(f"{label}: {(where.x, where.y, where.z)} cm; yaw {yaw:.1f}; dialogue {settings['dialogue_id']}; look {settings['look_key']}")
        placed += 1
    log(f"pieces: {placed} placed (depot guard, route trainers, mirror, field obstacles, signs, a chest)")


def place_people(world, reports):
    """People inside Aurora's lab and one house, and Verdélia's Center and Mart."""
    npc_bp = eal.load_asset(NPC_BP) if eal.does_asset_exist(NPC_BP) else None
    placed = 0
    for model, label, dx, dy, yaw, flags, dialogue in INSIDE:
        spots = [c["matrix"][3] for report in reports for c in report["instances"] if c["asset"] == model]
        spots += [r["at"] for report in reports for r in report.get("roofs", []) if model in r["file"]]
        if not spots:
            continue
        if dialogue == "Mom":
            # Deterministic house: minimum XY distance to Aurora's plaza tree;
            # coordinates break ties independently of the export's instance order.
            pallet = [r for r in reports if os.path.basename(r.get("area", "")).replace("_Reference", "") == "Aurora"]
            plaza = anchor_at(pallet, ("asset", "ASSET_hero_tree"))
            houses = [f for f in building_frames(pallet) if f[0] == model]
            if plaza is None or not houses:
                raise StageFailed("Aurora: Mom needs the plaza tree and a house")
            def house_key(frame):
                middle = frame[2] + frame[4] * (frame[5] * 0.5 - WALL * 0.5)
                return (math.hypot(middle.x - plaza[0], middle.y - plaza[1]), middle.x, middle.y)
            _, house, door, across, inward, depth = min(houses, key=house_key)
            middle = door + inward * (depth * 0.5 - WALL * 0.5)
            spots = [(middle.x, middle.y, middle.z)]
            yaw = math.degrees(math.atan2(-inward.y, -inward.x))
            log(f"Aurora: Mom's nearest-plaza house = {house}; centre {(middle.x, middle.y, middle.z)}")
        x, y, z = spots[0][0] + dx, spots[0][1] + dy, spots[0][2]
        floor = ground_height(world, x, y, z + 300.0)
        where = unreal.Vector(x, y, (floor if floor is not None else z) + 5.0)
        if "computer" in flags:
            actor = actors_sub.spawn_actor_from_class(unreal.PTCreatureComputerActor, where, unreal.Rotator(0.0, 0.0, yaw))
            for component, look in ((actor.get_editor_property("body"), "Trunk"), (actor.get_editor_property("screen"), "Water")):
                material = eal.load_asset(f"{PROP_DIR}/MI_PT_Starter_{look}")
                if material is not None:
                    component.set_material(0, material)
        elif npc_bp is not None:
            actor = actors_sub.spawn_actor_from_class(npc_bp.generated_class(), where, unreal.Rotator(0.0, 0.0, yaw))
            for flag in flags:
                actor.set_editor_property(flag, True)
            actor.set_editor_property("dialogue_id", dialogue)
            if label in ("Npc_World01_Mom", "Npc_World01_Healer_Pallet", "Npc_World01_Citizen_Pallet"):
                actor.set_editor_property("look_key", "Mart" if dialogue == "Citizen" else dialogue)
            if dialogue == "Mart":
                actor.set_editor_property("shop_id", "Mart_Starter")
        else:
            continue
        actor.set_actor_label(label)
        actor.set_folder_path("World01/Gameplay")
        if label in ("Npc_World01_Mom", "Npc_World01_Healer_Pallet", "Npc_World01_Citizen_Pallet"):
            log(f"{label}: {(where.x, where.y, where.z)} cm; yaw {yaw:.1f}; dialogue {dialogue}; building {model}")
        placed += 1
    log(f"people: {placed} placed inside the buildings")


def place_registrars(world, reports):
    """Aurora uses its lab healer; Verdélia uses its existing Center healer."""
    pallet = [r for r in reports if os.path.basename(r.get("area", "")).replace("_Reference", "") == "Aurora"]
    if pallet:
        labs = [f for f in building_frames(pallet) if f[0] == LAB_ROOF]
        if len(labs) != 1:
            raise StageFailed("citizenship: expected one Aurora lab")
        _, _, door, _, inward, depth = labs[0]
        center = door + inward * (depth * 0.5 - WALL * 0.5)
        people = {}
        for role, dy in (("Healer", -350.0), ("Citizen", 350.0)):
            label = f"Npc_World01_{role}_Pallet"
            found = [a for a in actors_sub.get_all_level_actors() if a.get_actor_label() == label]
            if len(found) != 1:
                raise StageFailed(f"citizenship: Aurora's {label} was not placed uniquely")
            position = found[0].get_actor_location()
            if math.hypot(position.x - (center.x + 280.0), position.y - (center.y + dy)) > 1.0:
                raise StageFailed(f"citizenship: {label} is not in Aurora's lab")
            people[role] = found[0]
        healer, actor = people["Healer"], people["Citizen"]
        if not healer.get_editor_property("heals_team"):
            raise StageFailed("citizenship: Aurora lab healer cannot heal")
        actor.set_editor_property("citizenship_city", "Aurora")
        actor.set_editor_property("citizenship_center", healer)
        position = actor.get_actor_location()
        log(f"Npc_World01_Citizen_Pallet: {(position.x, position.y, position.z)} cm; city Aurora; Center = {healer.get_actor_label()}")
    viridian = [report for report in reports
                if os.path.basename(report.get("area", "")).replace("_Reference", "") == "Verdélia"]
    centers = [frame for frame in building_frames(viridian) if frame[0] == "ASSET_v_center"]
    if not centers:
        log("citizenship: no Verdélia Center in this build; registrar skipped")
        return
    if len(centers) != 1:
        raise StageFailed("citizenship: expected one Verdélia Center")
    healers = [actor for actor in actors_sub.get_all_level_actors()
               if actor.get_actor_label() == "Npc_World01_Healer"]
    if len(healers) != 1:
        raise StageFailed("citizenship: Verdélia's Npc_World01_Healer was not placed uniquely")
    healer = healers[0]
    _, _, door, across, inward, depth = centers[0]
    center = door + inward * (depth * 0.5 - WALL * 0.5)
    nurse = healer.get_actor_location()
    # place_people uses the Center's exported anchor + (330, 0). Verify the actor
    # belongs to this city's Center before assigning its reference.
    if math.hypot(nurse.x - (center.x + 330.0), nurse.y - center.y) > 1.0:
        raise StageFailed("citizenship: existing healer is not in Verdélia's Center")
    # Opposite the computer (+450 across), outside the counter's 210 cm half-width.
    position = nurse - across * 350.0
    floor = ground_height(world, position.x, position.y, center.z + 300.0)
    if floor is None:
        raise StageFailed("citizenship: no floor under Verdélia's registrar")
    where = unreal.Vector(position.x, position.y, floor + 5.0)
    yaw = math.degrees(math.atan2(-inward.y, -inward.x))
    npc_bp = eal.load_asset(NPC_BP)
    if npc_bp is None:
        raise StageFailed(f"citizenship: missing {NPC_BP}")
    actor = actors_sub.spawn_actor_from_class(npc_bp.generated_class(), where, unreal.Rotator(0.0, 0.0, yaw))
    if actor is None:
        raise StageFailed("citizenship: could not spawn Verdélia's registrar")
    actor.set_actor_label("Npc_World01_Citizen_Viridian")
    actor.set_folder_path("World01/Gameplay")
    for key, value in (("dialogue_id", "Citizen"), ("look_key", "Mart"),
                       ("citizenship_city", "Verdélia"), ("citizenship_center", healer)):
        actor.set_editor_property(key, value)
    log(f"Npc_World01_Citizen_Viridian: {(where.x, where.y, where.z)} cm; "
        f"yaw {yaw:.1f}; Center = {healer.get_actor_label()}")


def validate_pallet_people(world, reports):
    """Check the five additions after doors/furniture and the final navigation build."""
    pallet = [r for r in reports if os.path.basename(r.get("area", "")).replace("_Reference", "") == "Aurora"]
    if not pallet:
        return
    if not unreal.PTEditorLevelLibrary.build_navigation_now(world):
        raise StageFailed("Aurora people: could not rebuild navigation after furniture")
    frames = building_frames(pallet)
    actors = list(actors_sub.get_all_level_actors())
    for role in ("Healer_Pallet", "Citizen_Pallet", "Mom", "Rival", "VillageHelperLia"):
        label = f"Npc_World01_{role}"
        found = [a for a in actors if a.get_actor_label() == label]
        if len(found) != 1:
            raise StageFailed(f"Aurora people: {label} was not placed uniquely")
        at = found[0].get_actor_location()
        for model, _, door, across, inward, depth in frames:
            delta = at - door
            side, ahead = delta.dot(across), delta.dot(inward)
            if abs(side) < DOOR_WIDTH * 0.5 + 60.0 and abs(ahead) < 180.0:
                raise StageFailed(f"Aurora people: {label} blocks a doorway")
            for room, _, x, y, sx, sy, *_ in FURNITURE:
                if room == model and abs(side - x) < sx * 0.5 + 60.0 and abs(ahead - (depth * 0.5 - WALL * 0.5 + y)) < sy * 0.5 + 60.0:
                    raise StageFailed(f"Aurora people: {label} overlaps furniture")
        # NPC collision carves its own footprint out of navigation. Reach the
        # interaction point in front, and check its floor against the NPC's feet.
        angle = math.radians(found[0].get_actor_rotation().yaw)
        front = unreal.Vector(math.cos(angle), math.sin(angle), 0.0)
        target, start = at + front * 130.0, at + front * 260.0
        hit = unreal.SystemLibrary.line_trace_single(world, at + unreal.Vector(0.0, 0.0, 50.0),
                                                     at - unreal.Vector(0.0, 0.0, 100.0),
                                                     unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, found,
                                                     unreal.DrawDebugTrace.NONE, True)
        floor = hit.to_tuple()[4].z if hit and hit.to_tuple()[0] else None
        if floor is None or abs(at.z - floor - 5.0) > 2.0:
            raise StageFailed(f"Aurora people: {label} is not standing on the floor")
        path = unreal.NavigationSystemV1.find_path_to_location_synchronously(world, start, target)
        if path is None or not path.is_valid() or path.is_partial():
            raise StageFailed(f"Aurora people: no complete navigation path to {label}")
        points = path.get_editor_property("path_points")
        if not points or math.hypot(points[-1].x - target.x, points[-1].y - target.y) > 75.0 or abs(points[-1].z - at.z) > 100.0:
            raise StageFailed(f"Aurora people: {label} is off the floor/navigation")
        log(f"Aurora people: {label} floor/navigation, furniture and doorway checks OK")


TEXTURE_CAP = 2048
# How far from the boat toward the plaza a new character starts (0 = on the boat, 1 = at the plaza).
BEACH_START_SHARE = 0.3

# Towns are safe areas; every area is a region (the party's experience is shared inside one).
TOWNS = ("Aurora", "Verdélia")


def area_bounds(world, prefix="World01/"):
    """The box (cm) around every actor placed from the map (or from one area: prefix "World01/<Area>")."""
    low, high = [1e12, 1e12, 1e12], [-1e12, -1e12, -1e12]
    for actor in actors_sub.get_all_level_actors():
        if not actor.get_folder_path() or not str(actor.get_folder_path()).startswith(prefix):
            continue
        origin, extent = actor.get_actor_bounds(False)
        for axis, value in enumerate((origin.x, origin.y, origin.z)):
            size = (extent.x, extent.y, extent.z)[axis]
            low[axis] = min(low[axis], value - size)
            high[axis] = max(high[axis], value + size)
    return low, high


def ground_height(world, x, y, top):
    hit = unreal.SystemLibrary.line_trace_single(world, unreal.Vector(x, y, top), unreal.Vector(x, y, -100000.0),
                                                 unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True)
    return hit.to_tuple()[4].z if hit and hit.to_tuple()[0] else None


def build_world(low, high, world, start_xy, areas):
    middle = unreal.Vector((low[0] + high[0]) / 2.0, (low[1] + high[1]) / 2.0, (low[2] + high[2]) / 2.0)
    size = unreal.Vector(high[0] - low[0] + 2000.0, high[1] - low[1] + 2000.0, high[2] - low[2] + 3000.0)
    sun = actors_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(middle.x, middle.y, high[2] + 1500.0), unreal.Rotator(0.0, -58.0, -35.0))
    sun.set_actor_label("Sun")
    sun_light = sun.get_component_by_class(unreal.DirectionalLightComponent)
    sun_light.set_mobility(unreal.ComponentMobility.MOVABLE)
    sun_light.set_editor_property("intensity", 11.0)
    sky = actors_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(middle.x, middle.y, high[2] + 800.0))
    sky.set_actor_label("SkyLight")
    sky_light = sky.get_component_by_class(unreal.SkyLightComponent)
    sky_light.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky_light.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
    sky_light.set_editor_property("cubemap", unreal.load_asset(AMBIENT_CUBEMAP))
    sky_light.set_editor_property("real_time_capture", False)
    sky_light.set_editor_property("intensity", 1.7)
    fog = actors_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, middle)
    fog.set_actor_label("Mood_HeightFog")
    fog.get_component_by_class(unreal.ExponentialHeightFogComponent).set_editor_property("fog_density", 0.004)
    grade = actors_sub.spawn_actor_from_class(unreal.PostProcessVolume, middle)
    grade.set_actor_label("Mood_Grade")
    grade.set_editor_property("unbound", True)
    settings = grade.get_editor_property("settings")
    settings.set_editor_property("override_auto_exposure_method", True)
    settings.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
    settings.set_editor_property("override_auto_exposure_apply_physical_camera_exposure", True)
    settings.set_editor_property("auto_exposure_apply_physical_camera_exposure", False)
    settings.set_editor_property("override_auto_exposure_bias", True)
    settings.set_editor_property("auto_exposure_bias", -2.0)
    grade.set_editor_property("settings", settings)
    mood = eal.load_asset(MOOD) if eal.does_asset_exist(MOOD) else None
    volume = actors_sub.spawn_actor_from_class(unreal.PTMoodVolume, middle)
    volume.set_actor_label("Mood_World01")
    volume.set_actor_scale3d(unreal.Vector(size.x / 1000.0, size.y / 1000.0, size.z / 1000.0))
    if mood:
        volume.set_editor_property("mood", mood)
    for actor in (sun, sky, fog, grade, volume):
        actor.set_folder_path("World01/Lighting")
    # One zone per area: its region, and a safe area for a town.
    for area in [a for a in areas if a != "Regional"]:
        area_low, area_high = area_bounds(world, f"World01/{area}")
        zone = actors_sub.spawn_actor_from_class(unreal.PTZoneRulesVolume, unreal.Vector((area_low[0] + area_high[0]) / 2.0,
            (area_low[1] + area_high[1]) / 2.0, (area_low[2] + area_high[2]) / 2.0))
        zone.set_actor_label(f"Zone_{area}")
        zone.set_folder_path("World01/Gameplay")
        zone.set_actor_scale3d(unreal.Vector((area_high[0] - area_low[0]) / 200.0, (area_high[1] - area_low[1]) / 200.0, (area_high[2] - area_low[2] + 2000.0) / 200.0))
        rules = unreal.PTZoneRules()
        rules.set_editor_property("sanctuary", area in TOWNS)
        rules.set_editor_property("region", area)
        zone.set_editor_property("rules", rules)
        if area == "Aurora":
            # Aurora's way north (to Route 1) lets only a trainer with a creature through (night item 12): a gate
            # across the whole north edge of the town; a trainer without one is turned back south.
            gate = actors_sub.spawn_actor_from_class(unreal.PTGateVolume, unreal.Vector(area_high[0] - 150.0, (area_low[1] + area_high[1]) / 2.0, (area_low[2] + area_high[2]) / 2.0))
            gate.set_actor_label("Gate_Pallet_NeedsPartner")
            gate.set_folder_path("World01/Gameplay")
            gate.set_actor_scale3d(unreal.Vector(0.5, (area_high[1] - area_low[1]) / 600.0, (area_high[2] - area_low[2] + 2000.0) / 400.0))
            gate.set_editor_property("return_offset", unreal.Vector(-400.0, 0.0, 0.0))
    # The starts: where the plaza is (the beach start comes with the refined map).
    floor = ground_height(world, start_xy[0], start_xy[1], high[2] + 1000.0)
    if floor is None:
        raise StageFailed(f"no ground under the start {start_xy}")
    for index, (dx, dy) in enumerate(((0.0, 0.0), (250.0, 0.0), (0.0, 250.0), (-250.0, 0.0))):
        start = actors_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(start_xy[0] + dx, start_xy[1] + dy, floor + 120.0))
        start.set_actor_label(f"PlayerStart_{index}")
        start.set_folder_path("World01/Gameplay")
    nav = actors_sub.spawn_actor_from_class(unreal.NavMeshBoundsVolume, middle)
    nav.set_actor_label("NavMeshBounds_World01")
    nav.set_folder_path("World01/Gameplay")
    nav.set_actor_scale3d(unreal.Vector(size.x / 200.0, size.y / 200.0, size.z / 200.0))
    nav_sys = unreal.NavigationSystemV1.get_navigation_system(world)
    if nav_sys:
        nav_sys.on_navigation_bounds_updated(nav)
    if not unreal.PTEditorLevelLibrary.build_navigation_now(world):
        log("navigation: not built (no navigation system)")
    return floor


# Field encounters (night items 3 and 4). The folder follows the existing gameplay pieces;
# the tag also permits rerunning this step alone without duplicating actors.
FIELD_TAG = "PT_World01FieldEncounters"
FISHING_MARKER = "/Game/TamerOnline/World/Fishing/SM_PT_FishingSpotMarker"
# Beside the Main path controls in route1_common.py, after v05 compaction and export's
# quarter turn: X = (-88 + (source_y + 88) * 150 / 259) * 100; Y = source_x * 100.
# Trunks stand 600 cm to either side of the path; Z is always traced, never assumed.
HEADBUTT_SEEDS = ((-6715.06, -14200.0), (-3703.47, -12100.0),
                  (-923.55, -15000.0), (3535.91, -12600.0))


def field_actor(cls, label, where, tag=FIELD_TAG):
    actor = actors_sub.spawn_actor_from_class(cls, unreal.Vector(*where))
    if actor is None:
        raise StageFailed(f"could not place {label}")
    actor.tags = list(actor.tags) + [tag]
    actor.set_actor_label(label)
    actor.set_folder_path("World01/Gameplay")
    return actor


def water_box(actor):
    origin, extent = actor.get_actor_bounds(False)
    return (origin.x - extent.x, origin.x + extent.x,
            origin.y - extent.y, origin.y + extent.y, origin.z + extent.z)


def fishing_bank(world, box, share, used):
    """Search all four bounds edges for a submerged point and nearby dry, reachable bank.

    Origins stay 50 cm inside the water box to leave room for the sloped shore. Ground traces reject dry parts of a
    combined water box, missing banks, steep banks and points outside interaction reach.
    """
    x0, x1, y0, y1, surface = box
    if min(x1 - x0, y1 - y0) <= 100.0:
        raise StageFailed("water bounds are too narrow for a fishing spot")
    shares = sorted(set([share] + [i / 20.0 for i in range(2, 19)]), key=lambda n: abs(n - share))
    for fraction in shares:
        for x, y, dx, dy in ((x1 - 50.0, y0 + (y1 - y0) * fraction, 1.0, 0.0),
                              (x0 + 50.0, y0 + (y1 - y0) * fraction, -1.0, 0.0),
                              (x0 + (x1 - x0) * fraction, y1 - 50.0, 0.0, 1.0),
                              (x0 + (x1 - x0) * fraction, y0 + 50.0, 0.0, -1.0)):
            if any(math.hypot(x - old[0], y - old[1]) < 600.0 for old in used):
                continue
            bed = ground_height(world, x, y, surface + 100.0)
            if bed is None or bed > surface - 20.0:
                continue
            for reach in (250.0, 275.0, 300.0, 325.0):
                lx, ly = x + dx * reach, y + dy * reach
                floor = ground_height(world, lx, ly, surface + 300.0)
                if floor is None or not surface <= floor <= surface + 150.0:
                    continue
                if math.sqrt(reach ** 2 + (floor - surface) ** 2) > 350.0:
                    continue
                # A standing patch, not merely a narrow rock hit at one point.
                heights = [ground_height(world, lx + ox, ly + oy, floor + 100.0)
                           for ox, oy in ((60.0, 0.0), (-60.0, 0.0), (0.0, 60.0), (0.0, -60.0))]
                if any(z is None or z < surface or abs(z - floor) > 35.0 for z in heights):
                    continue
                return (x, y, surface), (lx, ly, floor)
    raise StageFailed(f"no reachable fishing bank at water bounds {box}; inspect shoreline")


def place_field_encounters(world, reports, top):
    areas = {os.path.basename(r.get("area", "")).replace("_Reference", "") for r in reports}
    active = areas.intersection(("Aurora", "Route1"))
    if not active:
        return
    # Resolve dependencies before removing any existing tagged pieces.
    fishing_table = eal.load_asset(f"{SPAWN_DIR}/DA_PT_Spawn_Fishing_Calm")
    tree_table = eal.load_asset(f"{SPAWN_DIR}/DA_PT_Spawn_Headbutt_Route") if "Route1" in active else None
    marker = eal.load_asset(FISHING_MARKER)
    if fishing_table is None or marker is None or ("Route1" in active and tree_table is None):
        raise StageFailed("field encounters: run spawn_tables.py and fishing_assets.py first")
    tree_paths, _, tree_size_range = next(choice for word, choice in REPLACEMENTS if word == "tree")
    trees = [eal.load_asset(path) for path in tree_paths if eal.does_asset_exist(path)]
    if "Route1" in active and not trees:
        raise StageFailed("field encounters: the Route 1 pack tree meshes are missing")
    for actor in list(actors_sub.get_all_level_actors()):
        if FIELD_TAG in [str(tag) for tag in actor.tags]:
            actors_sub.destroy_actor(actor)
    actors = list(actors_sub.get_all_level_actors())
    waters = {a.get_actor_label(): water_box(a) for a in actors if a.get_actor_label().endswith("_WaterVolume")}
    plans = []
    for area, shares in (("Aurora", (0.5,)), ("Route1", (0.25, 0.75))):
        if area not in active:
            continue
        label = f"{area}_WaterVolume"
        if label not in waters:
            raise StageFailed(f"field encounters: missing {label}")
        used = []
        for index, share in enumerate(shares):
            where, land = fishing_bank(world, waters[label], share, used)
            used.append(where)
            plans.append((f"FishingSpot_World01_{area}_{index}", where, land))
    spawns = [a for a in actors if isinstance(a, unreal.PTSpawnZone)]
    tree_plans = []
    if "Route1" in active:
        for index, (sx, sy) in enumerate(HEADBUTT_SEEDS):
            found = None
            for offset in (0.0, 200.0, -200.0, 400.0, -400.0):
                x, y = sx + offset, sy
                if any(math.hypot(x - a.get_actor_location().x, y - a.get_actor_location().y)
                       < float(a.get_editor_property("radius")) + 500.0 for a in spawns):
                    continue
                floor = ground_height(world, x, y, top)
                if floor is None or not is_grass_ground(world, x, y, top):
                    continue
                if any(x0 <= x <= x1 and y0 <= y <= y1 and floor < z
                       for x0, x1, y0, y1, z in waters.values()):
                    continue
                found = (x, y, floor)
                break
            if found is None:
                raise StageFailed(f"no dry, clear ground beside Route 1 path near {(sx, sy)}")
            tree_plans.append((f"HeadbuttTree_World01_Route1_{index}", found))
    for label, where, land in plans:
        actor = field_actor(unreal.PTFishingSpot, label, where)
        actor.set_editor_property("table", fishing_table)
        actor.set_editor_property("marker_mesh", marker)
        float_mesh = eal.load_asset("/Game/TamerOnline/World/Fishing/SM_PT_FishingFloat")
        if float_mesh is not None:
            actor.set_editor_property("float_mesh", float_mesh)
        actor.set_editor_property("land_offset", unreal.Vector(*(b - a for a, b in zip(where, land))))
        log(f"{label}: water {tuple(round(v, 2) for v in where)}; land {tuple(round(v, 2) for v in land)}")
    for index, (label, where) in enumerate(tree_plans):
        actor = field_actor(unreal.PTHeadbuttTree, label, where)
        actor.set_editor_property("table", tree_table)
        actor.set_editor_property("tree_mesh", trees[index % len(trees)])
        tree_scale = pack_size(unreal.Transform(location=unreal.Vector(*where)), tree_size_range)
        actor.set_editor_property("tree_scale", tree_scale)
        log(f"{label}: {tuple(round(v, 2) for v in where)}; scale {tree_scale}")
    # Trees are added after the original navigation build: update their obstacles before saving.
    if tree_plans and not unreal.PTEditorLevelLibrary.build_navigation_now(world):
        raise StageFailed("field encounters: could not rebuild navigation after placing trees")
    log(f"field encounters: {len(plans)} fishing spots, {len(tree_plans)} headbutt trees")


DUNGEON_TAG = "PT_World01Dungeon"


def place_dungeon_area(world, reports, top):
    """Three stages on Verdélia's western island; all distances are centimetres.

    The export turns north to +X and west to -Y. The cave and the saved
    v05_Viridian_top view identify the island; traces validate its usable ground.
    RoomMiddle advances from the first room, not from the keeper. DungeonRoom
    is local to the keeper, whereas the runtime spawn ring uses world XY.
    """
    if not any(os.path.basename(r.get("area", "")).startswith("Verdélia") for r in reports):
        return
    import configparser
    import re
    config = configparser.ConfigParser(interpolation=None, strict=False)
    config.read(os.path.join(PROJECT_DIR, "Config", "DefaultGame.ini"), encoding="utf-8-sig")
    settings = config["/Script/PTGameplay.PTDungeonSettings"]
    spacing, radius, spawn, leash = (settings.getfloat(key) for key in
                                     ("RoomSpacing", "RoomEnterRadius", "SpawnRadius", "LeashDistance"))
    with open(os.path.join(PROJECT_DIR, "Config", "DefaultGame.ini"), encoding="utf-8-sig") as handle:
        definition = next((line for line in handle if line.startswith('+Dungeons=(Id="Test",')), "")
    counts = [len(group.split(",")) for group in re.findall(r"\(Species=\(([^)]+)\)\)", definition)]
    if len(counts) != 3 or min(spacing, radius, spawn, leash) <= 0.0:
        raise StageFailed("dungeon: expected Test's three waves and positive layout settings")
    cave = anchor_at(reports, ("asset", "ASSET_v_cave"))
    city = anchor_at(reports, ("asset", "ASSET_v_center"))
    if cave is None or city is None or cave[1] >= city[1]:
        raise StageFailed("dungeon: cannot identify the exported island west of Verdélia")
    paths, _, _ = next(choice for word, choice in REPLACEMENTS if word == "rock_tall")
    rocks = [eal.load_asset(path) for path in paths if eal.does_asset_exist(path)]
    cube = eal.load_asset("/Engine/BasicShapes/Cube")
    npc = eal.load_asset(NPC_BP)
    if not rocks or cube is None or npc is None:
        raise StageFailed("dungeon: missing pack boulders, collision cube or keeper Blueprint")
    for actor in list(actors_sub.get_all_level_actors()):
        if DUNGEON_TAG in [str(tag) for tag in actor.tags] or actor.get_actor_label() == "Npc_World01_DungeonKeeper":
            actors_sub.destroy_actor(actor)
    waters = [water_box(a) for a in actors_sub.get_all_level_actors()
              if a.get_actor_label().endswith("_WaterVolume")]

    def dry(x, y):
        z = ground_height(world, x, y, top)
        if z is None or any(x0 <= x <= x1 and y0 <= y <= y1 and z < surface
                            for x0, x1, y0, y1, surface in waters):
            raise StageFailed(f"dungeon: no dry ground at {(round(x, 1), round(y, 1))}")
        return z

    # Leave the cave mesh itself behind the rear wall. No new floor or bridge:
    # use the island's existing northern approach, clear of its southern pond.
    mouth_x, mouth_y = cave[0] - 5200.0, cave[1]
    first = 1800.0
    centers = [first + i * spacing for i in range(3)]
    end = centers[-1] + max(radius, spawn) + 200.0
    if end > 4500.0 or centers[-1] - centers[0] + spawn + 200.0 >= leash:
        raise StageFailed("dungeon: changed settings exceed the cave approach or leash")
    # Nominal clearings are 2*RoomEnterRadius across. Separate recesses keep
    # SpawnRadius's ring out of the walls without widening the whole 6 m path.
    bays = []
    for wave, (distance, count) in enumerate(zip(centers, counts)):
        for index in range(count):
            angle = math.radians(37.0 * wave + 360.0 * index / count)
            bays.append((distance + math.cos(angle) * spawn, math.sin(angle) * spawn))

    def edge(distance, side):
        width = 300.0
        for center in centers:
            delta = abs(distance - center)
            if delta < radius:
                width = max(width, math.sqrt(radius * radius - delta * delta))
        for bx, by in bays:
            delta = abs(distance - bx)
            if delta < 350.0:
                width = max(width, side * by + math.sqrt(350.0 ** 2 - delta ** 2))
        return side * width

    # Sample the full walking footprint before any wall traces can hit new rocks.
    samples = max(1, math.ceil(end / 100.0))
    distances = [end * i / samples for i in range(samples + 1)]
    floors = []
    for distance in distances:
        left, right = edge(distance, -1), edge(distance, 1)
        across = max(1, math.ceil((right - left) / 100.0))
        for i in range(across + 1):
            floors.append(dry(mouth_x + distance, mouth_y + left + (right - left) * i / across))
    mouth_floor = dry(mouth_x, mouth_y)
    stages = [(mouth_x + distance, mouth_y, dry(mouth_x + distance, mouth_y)) for distance in centers]
    # Runtime room centres retain the first room's Z; reject a sloped/obstructed
    # site rather than spawning a later wave above or below its floor.
    log(f"dungeon: walkway floor from {min(floors):.0f} to {max(floors):.0f} cm (mouth {mouth_floor:.0f}; stages {[round(z) for _, _, z in stages]})")
    # The stages must sit level with one another (a wave spawns at the first room's height); the walkway between
    # them may climb (the mouth is a ramp up): that is only reported.
    stage_floors = [z for _, _, z in stages]
    if max(stage_floors) - min(stage_floors) > 150.0:
        raise StageFailed("dungeon: the three stages are not level enough (more than 150 cm apart)")
    if max(floors) - min(floors) > 100.0:
        unreal.log_warning(f"[PT] dungeon: the walkway climbs {max(floors) - min(floors):.0f} cm (a ramp or a bump): look at it")
    wall_plans = []
    for side in (-1, 1):
        points = [(mouth_x + d, mouth_y + edge(d, side)) for d in distances]
        wall_plans.extend(zip(points, points[1:]))
    # Cap only the far end. The mouth and every passage between stages stay open.
    wall_plans.append(((mouth_x + end, mouth_y + edge(end, -1)),
                       (mouth_x + end, mouth_y + edge(end, 1))))
    wall_floor = min(floors) - 100.0
    wall_height, thickness = 800.0, 240.0
    for index, (a, b) in enumerate(wall_plans):
        dx, dy = b[0] - a[0], b[1] - a[1]
        length = math.hypot(dx, dy)
        # Side normals point outside the walking footprint; the cap faces +X.
        side = -1 if index < samples else 1
        nx, ny = ((0.0, float(side)) if index < samples * 2 else (1.0, 0.0))
        cx, cy = (a[0] + b[0]) * 0.5 + nx * thickness, (a[1] + b[1]) * 0.5 + ny * thickness
        yaw = math.degrees(math.atan2(dy, dx))
        mesh = rocks[index % len(rocks)]
        bounds = mesh.get_bounds()
        extent, origin = bounds.box_extent, bounds.origin
        if min(extent.x, extent.y, extent.z) <= 0.0:
            raise StageFailed(f"dungeon: invalid rock bounds {mesh.get_name()}")
        # Bounds-fit overlapping rock faces. Hidden solid cores seal irregular
        # mesh silhouettes, including at corners, without editing pack assets.
        sizes = (length + 160.0, thickness * 2.0, wall_height)
        scale = unreal.Vector(sizes[0] / (2 * extent.x), sizes[1] / (2 * extent.y), sizes[2] / (2 * extent.z))
        angle = math.radians(yaw)
        ox = origin.x * scale.x * math.cos(angle) - origin.y * scale.y * math.sin(angle)
        oy = origin.x * scale.x * math.sin(angle) + origin.y * scale.y * math.cos(angle)
        rock = field_actor(unreal.StaticMeshActor, f"Dungeon_Wall_{index:03d}",
                           (cx - ox, cy - oy, wall_floor - (origin.z - extent.z) * scale.z), DUNGEON_TAG)
        rock.set_actor_rotation(unreal.Rotator(0.0, 0.0, yaw), False)
        rock.set_actor_scale3d(scale)
        rock.static_mesh_component.set_static_mesh(mesh)
        rock.static_mesh_component.set_collision_profile_name("NoCollision")
        core = field_actor(unreal.StaticMeshActor, f"Dungeon_WallCore_{index:03d}",
                           (cx, cy, wall_floor + wall_height * 0.5), DUNGEON_TAG)
        core.set_actor_rotation(unreal.Rotator(0.0, 0.0, yaw), False)
        core.set_actor_scale3d(unreal.Vector(*(value / 100.0 for value in sizes)))
        core.static_mesh_component.set_static_mesh(cube)
        core.static_mesh_component.set_collision_profile_name("BlockAll")
        core.static_mesh_component.set_visibility(False)
    keeper = field_actor(npc.generated_class(), "Npc_World01_DungeonKeeper",
                         (mouth_x, mouth_y, mouth_floor + 5.0), DUNGEON_TAG)
    keeper.set_actor_rotation(unreal.Rotator(0.0, 0.0, 180.0), False)
    for key, value in (("dialogue_id", "DungeonKeeper"), ("dungeon_id", "Test"), ("look_key", "Guard")):
        keeper.set_editor_property(key, value)
    keeper.set_editor_property("dungeon_room", unreal.Vector(-first, 0.0, stages[0][2] - mouth_floor))
    # Include the mouth's exterior and all wall height in the navigation bounds.
    low = (mouth_x - 600.0, mouth_y + min(edge(d, -1) for d in distances) - 600.0, wall_floor - 200.0)
    high = (mouth_x + end + 600.0, mouth_y + max(edge(d, 1) for d in distances) + 600.0, wall_floor + wall_height + 200.0)
    covered = False
    for actor in actors_sub.get_all_level_actors():
        if isinstance(actor, unreal.NavMeshBoundsVolume):
            origin, extent = actor.get_actor_bounds(False)
            if all(o - e <= lo and o + e >= hi for o, e, lo, hi in
                   zip((origin.x, origin.y, origin.z), (extent.x, extent.y, extent.z), low, high)):
                covered = True
                break
    if not covered:
        nav = field_actor(unreal.NavMeshBoundsVolume, "NavMeshBounds_World01_Dungeon",
                          tuple((a + b) * 0.5 for a, b in zip(low, high)), DUNGEON_TAG)
        nav.set_actor_scale3d(unreal.Vector(*((b - a) / 200.0 for a, b in zip(low, high))))
        nav_sys = unreal.NavigationSystemV1.get_navigation_system(world)
        if nav_sys is None:
            raise StageFailed("dungeon: no navigation system")
        nav_sys.on_navigation_bounds_updated(nav)
    if not unreal.PTEditorLevelLibrary.build_navigation_now(world):
        raise StageFailed("dungeon: could not rebuild navigation")
    # Same full-path check as m7_starter_map, extended to spawn recesses too.
    start = unreal.Vector(mouth_x - 200.0, mouth_y, dry(mouth_x - 200.0, mouth_y))
    targets = [(f"stage {i + 1}", point) for i, point in enumerate(stages)]
    targets += [(f"spawn recess {i + 1}", (mouth_x + x, mouth_y + y, stages[0][2]))
                for i, (x, y) in enumerate(bays)]
    for label, point in targets:
        path = unreal.NavigationSystemV1.find_path_to_location_synchronously(world, start, unreal.Vector(*point))
        if path is None or not path.is_valid() or path.is_partial():
            raise StageFailed(f"dungeon: no complete path from mouth to {label} at {point}")
        points = path.get_editor_property("path_points")
        if not points or math.hypot(points[-1].x - point[0], points[-1].y - point[1]) > 100.0:
            raise StageFailed(f"dungeon: navigation projected {label} outside its clearing")
    log(f"dungeon: western island; mouth {(mouth_x, mouth_y, mouth_floor)}; "
        f"stages {stages}; walls {len(wall_plans)}; additional nav volume {not covered}")


def main():
    result = "OK"
    try:
        areas = [a.strip() for a in os.environ.get("PT_WORLD01_AREAS", "Aurora,Route1,Verdélia,Regional").split(",") if a.strip()]
        if eal.does_asset_exist(MAP):
            if not level_sub.load_level(MAP):
                raise StageFailed(f"could not open {MAP}")
            unreal.PTEditorLevelLibrary.finish_compilation()
            for actor in actors_sub.get_all_level_actors():
                # Everything but the world settings and the builder brush (volumes are brushes too: they go).
                if isinstance(actor, unreal.WorldSettings) or (isinstance(actor, unreal.Brush) and not isinstance(actor, unreal.Volume)):
                    continue
                actors_sub.destroy_actor(actor)
        elif not level_sub.new_level(MAP):
            raise StageFailed(f"could not create {MAP}")
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        start_xy = None
        reports = []
        for area in areas:
            report = build_area(area, world)
            reports.append(report)
            # The start: beside the plaza's big tree when the area has one, else its middle.
            hero = [c for c in report["instances"] if c["asset"] == "ASSET_hero_tree"]
            boat = [c for c in report["instances"] if "skiff" in c["asset"]]
            if hero and boat and start_xy is None:
                # A new character starts on Aurora's beach (night item 12): from the moored boat a third of the way to the plaza.
                bx, by = boat[0]["matrix"][3][0], boat[0]["matrix"][3][1]
                start_xy = (bx + (hero[0]["matrix"][3][0] - bx) * BEACH_START_SHARE, by + (hero[0]["matrix"][3][1] - by) * BEACH_START_SHARE)
            elif hero and start_xy is None:
                start_xy = (hero[0]["matrix"][3][0] + 2200.0, hero[0]["matrix"][3][1])
        # Bounds and ground traces in a commandlet need the meshes' compilation to have finished.
        unreal.PTEditorLevelLibrary.finish_compilation()
        low, high = area_bounds(world, "World01/")
        # PT_WORLD01_START=x,y (cm): another start, e.g. to photograph a place far from the plaza.
        if os.environ.get("PT_WORLD01_START"):
            start_xy = tuple(float(v) for v in os.environ["PT_WORLD01_START"].split(","))
        if start_xy is None:
            start_xy = ((low[0] + high[0]) / 2.0, (low[1] + high[1]) / 2.0)
        floor = build_world(low, high, world, start_xy, areas)
        place_people(world, reports)
        place_registrars(world, reports)
        place_pieces(world, reports)
        place_doors_and_rooms(world, reports)
        place_spawns(world, reports)
        place_grass(world, reports)
        place_ground_grass(world, low, high)
        place_field_encounters(world, reports, high[2] + 1000.0)
        place_dungeon_area(world, reports, high[2] + 1000.0)
        validate_pallet_people(world, reports)
        if not level_sub.save_current_level():
            raise StageFailed(f"could not save {MAP}")
        log(f"{MAP}: {', '.join(areas)}; box {[round(v) for v in low]} to {[round(v) for v in high]} cm; start {[round(v) for v in start_xy]} at {floor:.0f}")
    except Exception as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
