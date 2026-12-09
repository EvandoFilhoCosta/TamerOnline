"""The stylized art test (2026-10-05): builds the LOCAL test map L_ArtTest_Stylized from the local art packs.

Everything this script makes is LOCAL ONLY and git-ignored (/Content/_LocalArtTest/, /Content/StylizedNatureMegaKit/):
the packs are purchased or third-party (docs/pipeline/external-art.md). L_Dev and the acceptance battery are untouched.

Idempotent (the map starts as a copy of L_Dev, for its light and exposure; every run empties and rebuilds it).
Run art_test_audit.py first (Nanite off), with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/art_test_map.py" -unattended -nullrhi

1. Imports a subset of the CC0 "Stylized Nature MegaKit" FBX into /Game/StylizedNatureMegaKit with two small local
   materials (opaque, masked) and one instance per material slot.
2. Builds /Game/_LocalArtTest/L_ArtTest_Stylized: a hub with the test healer and the PlayerStart, the three test
   biomes of L_Dev remade with pack assets (rock/forest, fire, ice), farther apart, and a small lake with a sand
   margin; one spawn zone per biome (the committed biome tables), navigation rebuilt.
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import math
import os
import random

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
MEGAKIT_SOURCE = os.path.join(PROJECT_DIR, "docs", "maps", "Stylized Nature MegaKit[Standard]")
MEGAKIT = "/Game/StylizedNatureMegaKit"
WILDLANDS = "/Game/Wildlands"
BEACH = "/Game/Beach_Environment"
LOCAL = "/Game/_LocalArtTest"
MAP = f"{LOCAL}/L_ArtTest_Stylized"
SOURCE_MAP = "/Game/TamerOnline/Maps/L_Dev"
NPC_BP = "/Game/TamerOnline/Interaction/BP_PT_Npc"
SPAWN_DIR = "/Game/TamerOnline/Data/Spawning"
PROP_DIR = "/Game/TamerOnline/Materials/Props"
PLANE = "/Engine/BasicShapes/Plane"
CYLINDER = "/Engine/BasicShapes/Cylinder"
CONE = "/Engine/BasicShapes/Cone"
TAG = "PT_ArtTest"
SEED = 20261005

# MegaKit: (fbx name, wanted height in cm). Its FBX units vary, so every mesh is scaled to a height at placement.
MEGAKIT_MESHES = {
    "CommonTree_1": 650, "CommonTree_2": 700, "CommonTree_3": 600, "TwistedTree_1": 620, "TwistedTree_2": 560,
    "DeadTree_1": 520, "DeadTree_2": 480, "DeadTree_3": 560, "DeadTree_4": 420, "DeadTree_5": 500,
    "Pine_1": 700, "Pine_2": 640, "Bush_Common": 110, "Bush_Common_Flowers": 110, "Fern_1": 60, "Plant_7": 55,
    "Grass_Common_Short": 28, "Grass_Common_Tall": 45, "Flower_3_Group": 40, "Flower_4_Group": 40,
    "Mushroom_Common": 30, "Rock_Medium_1": 130, "Rock_Medium_2": 110, "Rock_Medium_3": 150,
    "Pebble_Round_1": 25, "Pebble_Square_1": 25,
}
# Material slot name -> (color texture, normal texture or None, masked)
MEGAKIT_SLOTS = {
    "Bark_DeadTree": ("Bark_DeadTree", "Bark_DeadTree_Normal", False),
    "Bark_NormalTree": ("Bark_NormalTree", "Bark_NormalTree_Normal", False),
    "Bark_TwistedTree": ("Bark_TwistedTree", "Bark_TwistedTree_Normal", False),
    "Leaves_NormalTree": ("Leaves_NormalTree_C", None, True),
    "Leaves_TwistedTree": ("Leaves_TwistedTree_C", None, True),
    "Leaves_Pine": ("Leaf_Pine_C", None, True),
    "Leaves": ("Leaves", None, True),
    "Grass": ("Grass", None, True),
    "Flowers": ("Flowers", None, True),
    "Mushrooms": ("Mushrooms", None, False),
    "Rocks": ("Rocks_Diffuse", None, False),
    "PathRocks": ("PathRocks_Diffuse", None, False),
}
MEGAKIT_FALLBACK = "Rocks"

BIOME_DISTANCE = 5000.0
BIOME_RADIUS = 2000.0
ZONE_RADIUS = 450.0
HEAVY_TRIANGLES = 12000  # LOD0 above this: the placed mesh is forced to a lower LOD (far over docs/budgets.md)

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
registry = unreal.AssetRegistryHelpers.get_asset_registry()
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
rng = random.Random(SEED)
used_meshes = {}


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def load(path):
    return eal.load_asset(path) if eal.does_asset_exist(path) else None


def find(root, name, class_name="StaticMesh"):
    """An asset of a pack by its name, wherever it is under the pack's root."""
    for data in registry.get_assets_by_path(root, recursive=True):
        if str(data.asset_name) == name and str(data.asset_class_path.asset_name) == class_name:
            return data.get_asset()
    return None


# --- 1. MegaKit (CC0) -----------------------------------------------------------------------------------------------
def build_master(name, masked):
    path = f"{MEGAKIT}/Materials/{name}"
    material = load(path)
    if material is None:
        material = asset_tools.create_asset(name, f"{MEGAKIT}/Materials", unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(material)
    color = mel.create_material_expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -500, 0)
    color.set_editor_property("parameter_name", "BaseColor")
    tint = mel.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -500, -250)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    tinted = mel.create_material_expression(material, unreal.MaterialExpressionMultiply, -250, -100)
    mel.connect_material_expressions(color, "RGB", tinted, "A")
    mel.connect_material_expressions(tint, "", tinted, "B")
    mel.connect_material_property(tinted, "", unreal.MaterialProperty.MP_BASE_COLOR)
    normal = mel.create_material_expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -500, 300)
    normal.set_editor_property("parameter_name", "Normal")
    normal.set_editor_property("texture", unreal.load_asset("/Engine/EngineMaterials/DefaultNormal"))
    normal.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    mel.connect_material_property(normal, "RGB", unreal.MaterialProperty.MP_NORMAL)
    rough = mel.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -250, 200)
    rough.set_editor_property("parameter_name", "Roughness")
    rough.set_editor_property("default_value", 0.85)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    if masked:
        material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        material.set_editor_property("two_sided", True)
        mel.connect_material_property(color, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
    mel.recompile_material(material)
    eal.save_asset(path, only_if_is_dirty=False)
    return material


def import_file(source, dest_dir, name, options=None):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", source)
    task.set_editor_property("destination_path", dest_dir)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    if options is not None:
        task.set_editor_property("options", options)
    asset_tools.import_asset_tasks([task])
    return load(f"{dest_dir}/{name}")


def import_megakit():
    if not os.path.isdir(MEGAKIT_SOURCE):
        raise StageFailed(f"{MEGAKIT_SOURCE} not found")
    eal.make_directory(f"{MEGAKIT}/Materials")
    masters = {False: build_master("M_MegaKit_Opaque", False), True: build_master("M_MegaKit_Masked", True)}
    instances = {}
    for slot, (color_name, normal_name, masked) in MEGAKIT_SLOTS.items():
        color = import_file(os.path.join(MEGAKIT_SOURCE, "Textures", f"{color_name}.png"), f"{MEGAKIT}/Textures", f"T_{color_name}")
        if color is None:
            raise StageFailed(f"MegaKit texture {color_name} did not import")
        path = f"{MEGAKIT}/Materials/MI_{slot}"
        instance = load(path) or asset_tools.create_asset(f"MI_{slot}", f"{MEGAKIT}/Materials", unreal.MaterialInstanceConstant,
                                                           unreal.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(instance, masters[masked])
        mel.set_material_instance_texture_parameter_value(instance, "BaseColor", color)
        if normal_name:
            normal = import_file(os.path.join(MEGAKIT_SOURCE, "Textures", f"{normal_name}.png"), f"{MEGAKIT}/Textures", f"T_{normal_name}")
            if normal is not None:
                normal.set_editor_property("srgb", False)
                normal.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
                eal.save_loaded_asset(normal, only_if_is_dirty=False)
                mel.set_material_instance_texture_parameter_value(instance, "Normal", normal)
        mel.update_material_instance(instance)
        eal.save_asset(path, only_if_is_dirty=False)
        instances[slot] = instance
    imported = 0
    for name in MEGAKIT_MESHES:
        ui = unreal.FbxImportUI()
        ui.set_editor_property("import_mesh", True)
        ui.set_editor_property("import_as_skeletal", False)
        ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
        ui.set_editor_property("import_materials", False)
        ui.set_editor_property("import_textures", False)
        ui.set_editor_property("import_animations", False)
        data = ui.get_editor_property("static_mesh_import_data")
        data.set_editor_property("combine_meshes", True)
        data.set_editor_property("auto_generate_collision", True)
        mesh = import_file(os.path.join(MEGAKIT_SOURCE, "FBX", f"{name}.fbx"), f"{MEGAKIT}/Meshes", f"SM_{name}", ui)
        if not isinstance(mesh, unreal.StaticMesh):
            raise StageFailed(f"MegaKit mesh {name} did not import as a static mesh")
        for index, slot in enumerate(mesh.get_editor_property("static_materials")):
            slot_name = str(slot.get_editor_property("material_slot_name"))
            mesh.set_material(index, instances.get(slot_name, instances[MEGAKIT_FALLBACK]))
        eal.save_loaded_asset(mesh, only_if_is_dirty=False)
        imported += 1
    log(f"MegaKit (CC0): {imported} meshes, {len(instances)} material instances in {MEGAKIT}")


# --- 2. The map -----------------------------------------------------------------------------------------------------
def build_ground_material():
    eal.make_directory(f"{LOCAL}/Materials")
    path = f"{LOCAL}/Materials/M_ArtTest_Ground"
    material = load(path) or asset_tools.create_asset("M_ArtTest_Ground", f"{LOCAL}/Materials", unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(material)
    uv = mel.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -900, 0)
    tiling = mel.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -900, 150)
    tiling.set_editor_property("parameter_name", "Tiling")
    tiling.set_editor_property("default_value", 20.0)
    scaled = mel.create_material_expression(material, unreal.MaterialExpressionMultiply, -700, 50)
    mel.connect_material_expressions(uv, "", scaled, "A")
    mel.connect_material_expressions(tiling, "", scaled, "B")
    color = mel.create_material_expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -500, 0)
    color.set_editor_property("parameter_name", "BaseColor")
    color.set_editor_property("texture", unreal.load_asset("/Engine/EngineResources/WhiteSquareTexture"))  # no texture = the tint alone
    mel.connect_material_expressions(scaled, "", color, "UVs")
    tint = mel.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -500, -250)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    tinted = mel.create_material_expression(material, unreal.MaterialExpressionMultiply, -250, -100)
    mel.connect_material_expressions(color, "RGB", tinted, "A")
    mel.connect_material_expressions(tint, "", tinted, "B")
    mel.connect_material_property(tinted, "", unreal.MaterialProperty.MP_BASE_COLOR)
    normal = mel.create_material_expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -500, 300)
    normal.set_editor_property("parameter_name", "Normal")
    normal.set_editor_property("texture", unreal.load_asset("/Engine/EngineMaterials/DefaultNormal"))
    normal.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    mel.connect_material_expressions(scaled, "", normal, "UVs")
    mel.connect_material_property(normal, "RGB", unreal.MaterialProperty.MP_NORMAL)
    rough = mel.create_material_expression(material, unreal.MaterialExpressionConstant, -250, 200)
    rough.set_editor_property("r", 0.92)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(material)
    eal.save_asset(path, only_if_is_dirty=False)
    return material


def ground_instance(master, name, color_tex, normal_tex, tiling, tint=(1.0, 1.0, 1.0)):
    path = f"{LOCAL}/Materials/MI_Ground_{name}"
    instance = load(path) or asset_tools.create_asset(f"MI_Ground_{name}", f"{LOCAL}/Materials", unreal.MaterialInstanceConstant,
                                                       unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(instance, master)
    if color_tex is not None:
        mel.set_material_instance_texture_parameter_value(instance, "BaseColor", color_tex)
    if normal_tex is not None:
        mel.set_material_instance_texture_parameter_value(instance, "Normal", normal_tex)
    mel.set_material_instance_scalar_parameter_value(instance, "Tiling", tiling)
    mel.set_material_instance_vector_parameter_value(instance, "Tint", unreal.LinearColor(tint[0], tint[1], tint[2], 1.0))
    mel.update_material_instance(instance)
    eal.save_asset(path, only_if_is_dirty=False)
    return instance


def place(mesh, location, yaw=0.0, scale=1.0, label="Prop", folder="ArtTest", collides=False, material=None):
    if mesh is None:
        return None
    actor = actors_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*location), unreal.Rotator(0.0, 0.0, yaw))
    if actor is None:
        return None
    component = actor.static_mesh_component
    component.set_static_mesh(mesh)
    if material is not None:
        component.set_material(0, material)
    component.set_mobility(unreal.ComponentMobility.STATIC)
    scale3d = scale if isinstance(scale, tuple) else (scale, scale, scale)
    actor.set_actor_scale3d(unreal.Vector(*scale3d))
    component.set_collision_profile_name("BlockAll" if collides else "NoCollision")
    # Never the navmesh (as in L_Dev's test area): spawn points and AI paths stay valid whatever is scattered.
    component.set_editor_property("can_ever_affect_navigation", False)
    triangles = mesh.get_num_triangles(0)
    if triangles > HEAVY_TRIANGLES and mesh.get_num_lods() > 2:
        component.set_forced_lod_model(3)  # 1-based: LOD 2
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    actor.tags = list(actor.tags) + [TAG]
    used_meshes[mesh.get_path_name().split(".")[0]] = triangles
    return actor


def scatter(meshes, center, count, inner, outer, scale=(0.9, 1.2), folder="ArtTest", collides=False, heights=None):
    """count meshes on a ring around center (inner..outer cm), random yaw and scale. heights: mesh -> wanted cm."""
    meshes = [mesh for mesh in meshes if mesh is not None]
    placed = 0
    for index in range(count if meshes else 0):
        mesh = meshes[index % len(meshes)]
        angle = rng.uniform(0.0, 2.0 * math.pi)
        radius = math.sqrt(rng.uniform(inner * inner, outer * outer))
        size = rng.uniform(*scale)
        if heights and mesh in heights:
            extent = mesh.get_bounds().box_extent
            size *= heights[mesh] / max(2.0 * extent.z, 1.0)
        location = (center[0] + radius * math.cos(angle), center[1] + radius * math.sin(angle), 0.0)
        if place(mesh, location, rng.uniform(0.0, 360.0), size, f"{folder}_{mesh.get_name()}_{index}", f"ArtTest/{folder}", collides):
            placed += 1
    return placed


def disk(label, material, center, radius, z, folder):
    """A flat round patch (an engine cylinder 100 cm wide, 100 tall, squashed)."""
    return place(unreal.load_asset(CYLINDER), (center[0], center[1], z - 1.0), 0.0, (radius / 50.0, radius / 50.0, 0.02), label,
                 f"ArtTest/{folder}", False, material)


def start_map():
    eal.make_directory(LOCAL)
    # The first run copies L_Dev (its light and exposure); later runs empty the same map again (deleting a map asset
    # from a commandlet fails, and nothing needs deleting: everything but the lights is removed below).
    if not eal.does_asset_exist(MAP) and not eal.duplicate_asset(SOURCE_MAP, MAP):
        raise StageFailed(f"could not copy {SOURCE_MAP} to {MAP}")
    if not level_sub.load_level(MAP):
        raise StageFailed(f"could not load {MAP}")
    keep = (unreal.DirectionalLight, unreal.SkyLight, unreal.SkyAtmosphere, unreal.ExponentialHeightFog, unreal.PostProcessVolume,
            unreal.VolumetricCloud, unreal.WorldSettings)
    removed, starts = 0, 0
    for actor in actors_sub.get_all_level_actors():
        if isinstance(actor, unreal.PlayerStart):
            starts += 1
            if starts == 1:
                actor.set_actor_location(unreal.Vector(0.0, 0.0, 100.0), False, False)
                continue
        elif isinstance(actor, keep):
            continue
        if actors_sub.destroy_actor(actor):
            removed += 1
    log(f"{MAP}: L_Dev's light and exposure kept, {removed} actors removed")


def build_map():
    start_map()
    master = build_ground_material()
    wl = lambda name: find(WILDLANDS, name)
    be = lambda name: find(BEACH, name)
    mk = lambda name: load(f"{MEGAKIT}/Meshes/SM_{name}")
    mk_heights = {mk(name): height for name, height in MEGAKIT_MESHES.items() if mk(name) is not None}
    tex = lambda root, name: find(root, name, "Texture2D")
    grounds = {
        "Hub": ground_instance(master, "Grass", tex(BEACH, "T_Ground_Grass_basecolor"), tex(BEACH, "T_Ground_Grass_normal"), 60.0),
        # The forest floor: the same grass, darker; the pack's bare earth only in the clearing where the creatures stand.
        "Rock": ground_instance(master, "Forest", tex(BEACH, "T_Ground_Grass_basecolor"), tex(BEACH, "T_Ground_Grass_normal"), 8.0, (0.62, 0.72, 0.55)),
        "Earth": ground_instance(master, "Earth", tex(WILDLANDS, "T_Ground_BaseColor"), tex(WILDLANDS, "T_Ground_Normal"), 4.0, (0.75, 0.7, 0.62)),
        "Water": ground_instance(master, "Water", tex(BEACH, "T_water_stylized_basecolor"), tex(BEACH, "T_water_stylized_normal"), 5.0),
        "Fire": ground_instance(master, "Scorched", tex(BEACH, "T_Rocks_small_ground_stylized_basecolor"),
                                tex(BEACH, "T_Rocks_small_ground_stylized_normal"), 8.0, (0.32, 0.2, 0.17)),
        # Snow: a cool white with the sand's ripples as drifts (the pack's snow texture is a landscape mask, not a color).
        "Ice": ground_instance(master, "Snow", None, tex(BEACH, "T_Sand_octo_normal"), 6.0, (0.86, 0.92, 0.98)),
        "Sand": ground_instance(master, "Sand", tex(BEACH, "T_Sand_octo_basecolor"), tex(BEACH, "T_Sand_octo_normal"), 10.0),
    }
    # The base floor: grass everywhere, with a blocking surface to walk on.
    floor = place(unreal.load_asset(PLANE), (0.0, 0.0, 0.0), 0.0, (160.0, 160.0, 1.0), "Floor", "ArtTest", True, grounds["Hub"])
    if floor is None:
        raise StageFailed("could not place the floor")
    centers = {"Rock": (BIOME_DISTANCE, 0.0), "Fire": (0.0, BIOME_DISTANCE), "Ice": (-BIOME_DISTANCE, 0.0), "Lake": (0.0, -BIOME_DISTANCE)}
    for biome in ("Rock", "Fire", "Ice"):
        disk(f"Ground_{biome}", grounds[biome], centers[biome], BIOME_RADIUS, 2.0, biome)
    disk("Ground_Lake", grounds["Sand"], centers["Lake"], BIOME_RADIUS * 0.8, 2.0, "Lake")
    disk("Ground_Rock_Clearing", grounds["Earth"], centers["Rock"], 650.0, 3.0, "Rock")

    counts = {}
    # Hub: meadow with MegaKit trees and flowers, a fence and a sign from Wildlands.
    counts["Hub"] = (
        scatter([mk("CommonTree_1"), mk("CommonTree_2"), mk("CommonTree_3"), mk("TwistedTree_1")], (0, 0), 14, 900, 2200, heights=mk_heights, folder="Hub", collides=True)
        + scatter([mk("Bush_Common"), mk("Bush_Common_Flowers"), mk("Fern_1"), mk("Plant_7")], (0, 0), 30, 500, 2400, heights=mk_heights, folder="Hub")
        + scatter([mk("Grass_Common_Short"), mk("Grass_Common_Tall"), mk("Flower_3_Group"), mk("Flower_4_Group")], (0, 0), 160, 250, 2400, heights=mk_heights, folder="Hub")
        + scatter([wl("SM_fence_1"), wl("SM_fence_2"), wl("SM_sign")], (0, 0), 6, 600, 900, folder="Hub", collides=True))
    # Rock / forest: Wildlands pines and rocks.
    c = centers["Rock"]
    counts["Rock"] = (
        scatter([wl("SM_ROCK_BIG_1"), wl("SM_ROCK_BIG_2"), wl("SM_ROCK_BIG_3")], c, 10, 900, 1900, folder="Rock", collides=True)
        + scatter([wl("SM_Medium_Rock_1"), wl("SM_Medium_Rock_2"), wl("SM_Medium_Rock_3"), wl("SM_Medium_Rock_4")], c, 22, 600, 1900, folder="Rock", collides=True)
        + scatter([wl(f"SM_Small_Rock_{i}") for i in range(1, 7)], c, 50, 200, 1950, folder="Rock")
        + scatter([wl("SM_Pine_Small_3_"), wl("SM_Pine_ExtraSmall_"), wl("SM_Pine_Medium_1_"), wl("SM_Pine_Small_2_")], c, 16, 1000, 1950, folder="Rock", collides=True)
        + scatter([wl("SM_grass_simple"), wl("SM_Mushrooms_Brown_Tall"), wl("SM_Mushrooms_White"), wl("SM_earn_1")], c, 90, 200, 1950, folder="Rock")
        + scatter([wl("SM_Cutted_Trunk_Base"), wl("SM_wood_pile_cutted"), wl("SM_Branch_big1")], c, 8, 700, 1700, folder="Rock", collides=True))
    # Fire: dead trees and dark rocks; lava pools in the project's own emissive material.
    c = centers["Fire"]
    lava = load(f"{PROP_DIR}/MI_PT_Biome_Lava")
    counts["Fire"] = (
        scatter([mk(f"DeadTree_{i}") for i in range(1, 6)], c, 22, 800, 1900, heights=mk_heights, folder="Fire", collides=True)
        + scatter([wl("SM_DEAD_Tree_1"), wl("SM_Pine_big_dead")], c, 6, 1000, 1900, folder="Fire", collides=True)
        + scatter([mk("Rock_Medium_1"), mk("Rock_Medium_2"), mk("Rock_Medium_3")], c, 26, 600, 1950, heights=mk_heights, folder="Fire", collides=True)
        + scatter([mk("Pebble_Round_1"), mk("Pebble_Square_1"), wl("SM_Branch_big2"), wl("SM_Branch_medium1")], c, 60, 200, 1950, heights=mk_heights, folder="Fire"))
    for index in range(7):
        angle = 2.0 * math.pi * index / 7.0 + 0.3
        radius = 900.0 + 500.0 * (index % 2)
        disk(f"Lava_{index}", lava, (c[0] + radius * math.cos(angle), c[1] + radius * math.sin(angle)), 150.0 + 60.0 * (index % 3), 4.0, "Fire")
    # Ice: snow pines, snow mounds, rocks; crystals in the project's own emissive material.
    c = centers["Ice"]
    crystal = load(f"{PROP_DIR}/MI_PT_Biome_Crystal")
    counts["Ice"] = (
        scatter([wl("SM_Pine_Small_3_Snow"), wl("SM_Pine_Extra_Small_Snow"), wl("SM_Pine_Medium_1_Snow"), wl("SM_Pine_Small_2_Snow")], c, 20, 900, 1950, folder="Ice", collides=True)
        + scatter([wl("SM_Snow_Mesh_2"), wl("SM_Snow_Mesh_3"), wl("SM_Snow_Mesh_4")], c, 22, 600, 1900, scale=(0.25, 0.5), folder="Ice")
        + scatter([wl("SM_Medium_Rock_1"), wl("SM_Medium_Rock_3")], c, 8, 700, 1900, folder="Ice", collides=True))
    for index in range(10):
        angle = 2.0 * math.pi * index / 10.0
        radius = 800.0 + 450.0 * (index % 3)
        place(unreal.load_asset(CONE), (c[0] + radius * math.cos(angle), c[1] + radius * math.sin(angle), 60.0 + 20.0 * (index % 2)), rng.uniform(0, 360),
              (0.5, 0.5, 1.4 + 0.5 * (index % 2)), f"Crystal_{index}", "ArtTest/Ice", True, crystal)
    # Lake: a round water surface, a sand margin, palms, rocks and a dock from the beach pack.
    c = centers["Lake"]
    # The pack's water material is translucent and reads the scene depth: seen from above on a flat disk it came out
    # plain white. Its water textures on the local opaque ground material read as stylized water.
    disk("Lake_Water", grounds["Water"], c, 900.0, 6.0, "Lake")
    counts["Lake"] = (
        scatter([be("SM_Palm_01"), be("SM_palm_02"), be("SM_palm_03")], c, 12, 1050, 1550, folder="Lake", collides=True)
        + scatter([be("SM_Rock_water_01"), be("SM_Rock_water_02"), be("SM_CliffRock_04")], c, 10, 850, 1500, scale=(0.3, 0.5), folder="Lake", collides=True)
        + scatter([be("SM_Rock_pebble_A"), be("SM_Rock_pebble_B"), be("SM_grasspatch_01"), be("SM_grasspatch_02"), be("SM_plant_01")], c, 60, 950, 1600, folder="Lake")
        + scatter([be("SM_Barrel"), be("SM_Crate_01"), be("SM_BoatSmall")], c, 4, 1000, 1200, folder="Lake", collides=True))

    # Creatures: one zone per biome with the committed biome tables; the healer and the PlayerStart at the hub.
    for biome in ("Rock", "Fire", "Ice"):
        zone = actors_sub.spawn_actor_from_class(unreal.PTSpawnZone, unreal.Vector(centers[biome][0], centers[biome][1], 0.0))
        table = load(f"{SPAWN_DIR}/DA_PT_Spawn_Biome_{biome}")
        if zone is None or table is None:
            raise StageFailed(f"could not place the spawn zone of {biome}")
        zone.set_editor_property("table", table)
        zone.set_editor_property("radius", ZONE_RADIUS)
        zone.set_actor_label(f"SpawnZone_{biome}")
        zone.set_folder_path(f"ArtTest/{biome}")
    npc_bp = load(NPC_BP)
    healer = actors_sub.spawn_actor_from_class(npc_bp.generated_class(), unreal.Vector(350.0, 350.0, 0.0), unreal.Rotator(0.0, 0.0, 225.0)) if npc_bp else None
    if healer is not None:
        healer.set_editor_property("heals_team", True)
        healer.set_actor_label("Npc_TestHealer")
        healer.set_folder_path("ArtTest/Hub")

    # Navigation over everything that can be walked.
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    nav = actors_sub.spawn_actor_from_class(unreal.NavMeshBoundsVolume, unreal.Vector(0.0, 0.0, 300.0))
    span = 2.0 * (BIOME_DISTANCE + BIOME_RADIUS) + 400.0
    nav.set_actor_scale3d(unreal.Vector(span / 200.0, span / 200.0, 1000.0 / 200.0))
    nav.set_actor_label("NavMeshBounds_ArtTest")
    nav_sys = unreal.NavigationSystemV1.get_navigation_system(world)
    if nav_sys is None:
        raise StageFailed("no navigation system in the editor world")
    nav_sys.on_navigation_bounds_updated(nav)
    if not unreal.PTEditorLevelLibrary.build_navigation_now(world):
        raise StageFailed("could not build the navigation")
    if not level_sub.save_current_level():
        raise StageFailed(f"could not save {MAP}")
    log(f"{MAP}: placed " + ", ".join(f"{biome} {count}" for biome, count in counts.items()))
    out = os.path.join(PROJECT_DIR, "Saved", "ArtTest")
    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, "used_meshes.csv"), "w", encoding="utf-8") as report:
        report.write("mesh,triangles_lod0\n" + "\n".join(f"{path},{tris}" for path, tris in sorted(used_meshes.items())) + "\n")
    log(f"{len(used_meshes)} different meshes used (Saved/ArtTest/used_meshes.csv)")


def main():
    result = "OK"
    try:
        for root in (WILDLANDS, BEACH):
            if not eal.does_directory_exist(root):
                raise StageFailed(f"{root} is not on this machine (the local art packs, docs/pipeline/external-art.md)")
        import_megakit()
        build_map()
    except StageFailed as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
