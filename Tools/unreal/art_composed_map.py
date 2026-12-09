"""The third art test (2026-10-10, ADR-025 section 14): the same three places, composed instead of filled.

What the user said about the second test (art_dense_map.py): the lighting is good and the problem is not density. The
ground was a flat colour, there was no grass, and everything was spread evenly. A place reads as a place when things
sit together and differ from their neighbours. So this map follows a small grammar, the same for every place:
- the ground is a tiled texture (the pack's grass and dirt), never a flat colour, with a slow second layer on top so
  the tiling doesn't show; the path is dirt, uneven in width;
- grass tufts cover what is green (the pack's own "NoRVT" grass material: its default one needs the pack's landscape);
- trees stand in groves (four to six together) with open ground between them, and one tree in some groves has
  another colour (dry leaves, a birch among oaks): contrast;
- small things come in groups too: a patch of one kind of flower, a pile of rocks (some against a grove, some alone),
  bushes at a grove's edge, ferns under it, leafy branches on the dirt near the trees;
- the middle stays open: creatures and players need room.
Every plant of the pack already sways (its foliage material has the wind).

Local only (/Content/_LocalArtTest/, /Content/SoStylized/ are git-ignored). Before: art_test_audit.py and world_moods.py.
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/art_composed_map.py" -unattended -nullrhi
Screenshots: art_dense_shots.py with PT_ART_MAP=L_ArtTest_Composed and PT_ART_OUT=arte_composta.
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import math
import random

import unreal

PACK = "/Game/SoStylized/Environment"
LOCAL = "/Game/_LocalArtTest"
MAP = f"{LOCAL}/L_ArtTest_Composed"
MOODS = "/Game/TamerOnline/World/Moods"
AMBIENT_CUBEMAP = "/Engine/EngineResources/GrayLightTextureCube"
PLANE = "/Engine/BasicShapes/Plane"
GROUND_MATERIAL = f"{LOCAL}/Materials/M_ArtTest_Ground"
SEED = 20261010
HALF = 1500.0  # each place is 30 x 30 m
PATH_HALF_WIDTH = 150.0
CLEARING = 380.0  # the open middle

# Scales for a top-down camera (the pack is built for a third-person one: oaks of 15 m, boulders of 9 m).
TREE, BIG_TREE, SAPLING, BUSH, FERN, FLOWER, GRASS = (0.30, 0.42), (0.20, 0.25), (0.35, 0.55), (0.45, 0.75), (0.5, 0.8), (0.45, 0.7), (0.75, 1.25)
ROCK, MID_ROCK, LOG, STUMP, ROOTS, BRANCH = (0.35, 0.7), (0.25, 0.4), (0.4, 0.6), (0.4, 0.7), (0.3, 0.45), (0.5, 0.9)

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
rng = random.Random(SEED)
counts = {}


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def asset(path):
    loaded = eal.load_asset(f"{PACK}/{path}") if eal.does_asset_exist(f"{PACK}/{path}") else None
    if loaded is None:
        raise StageFailed(f"{PACK}/{path} not found: copy the pack to Content/SoStylized first")
    return loaded


def meshes(folder, *names):
    return [asset(f"{folder}/SM_{name}") for name in names]


# --- The ground material: a tiled texture, a slow copy of it on top, a tint -----------------------------------------------
def ground_master():
    if eal.does_asset_exist(GROUND_MATERIAL):
        eal.delete_asset(GROUND_MATERIAL)
    material = asset_tools.create_asset("M_ArtTest_Ground", f"{LOCAL}/Materials", unreal.Material, unreal.MaterialFactoryNew())
    expr = lambda cls, x, y: mel.create_material_expression(material, cls, x, y)
    coords = expr(unreal.MaterialExpressionTextureCoordinate, -1400, 0)
    tiling = expr(unreal.MaterialExpressionScalarParameter, -1400, 150)
    tiling.set_editor_property("parameter_name", "Tiling")
    tiling.set_editor_property("default_value", 10.0)
    near_uv = expr(unreal.MaterialExpressionMultiply, -1150, 0)
    mel.connect_material_expressions(coords, "", near_uv, "A")
    mel.connect_material_expressions(tiling, "", near_uv, "B")
    far_scale = expr(unreal.MaterialExpressionConstant, -1400, 300)
    far_scale.set_editor_property("r", 0.137)  # not a divisor of the near tiling: the two never line up
    far_uv = expr(unreal.MaterialExpressionMultiply, -1150, 250)
    mel.connect_material_expressions(near_uv, "", far_uv, "A")
    mel.connect_material_expressions(far_scale, "", far_uv, "B")
    near = expr(unreal.MaterialExpressionTextureSampleParameter2D, -900, 0)
    near.set_editor_property("parameter_name", "BaseColorTex")
    near.set_editor_property("texture", asset("Landscape/Textures/T_Grass1_BC"))
    mel.connect_material_expressions(near_uv, "", near, "UVs")
    far = expr(unreal.MaterialExpressionTextureSampleParameter2D, -900, 300)
    far.set_editor_property("parameter_name", "MacroTex")
    far.set_editor_property("texture", asset("Landscape/Textures/T_Grass1_BC"))
    mel.connect_material_expressions(far_uv, "", far, "UVs")
    # The slow layer only changes brightness: 0.7 to 1.3 around the texture's own value.
    far_gray = expr(unreal.MaterialExpressionDesaturation, -650, 300)
    mel.connect_material_expressions(far, "RGB", far_gray, "")
    boost = expr(unreal.MaterialExpressionConstant, -650, 450)
    boost.set_editor_property("r", 3.0)
    far_light = expr(unreal.MaterialExpressionMultiply, -450, 300)
    mel.connect_material_expressions(far_gray, "", far_light, "A")
    mel.connect_material_expressions(boost, "", far_light, "B")
    low = expr(unreal.MaterialExpressionConstant, -450, 450)
    low.set_editor_property("r", 0.7)
    high = expr(unreal.MaterialExpressionConstant, -450, 520)
    high.set_editor_property("r", 1.3)
    variation = expr(unreal.MaterialExpressionLinearInterpolate, -250, 380)
    mel.connect_material_expressions(low, "", variation, "A")
    mel.connect_material_expressions(high, "", variation, "B")
    mel.connect_material_expressions(far_light, "", variation, "Alpha")
    fraction = expr(unreal.MaterialExpressionScalarParameter, -650, 120)
    fraction.set_editor_property("parameter_name", "Desaturate")
    fraction.set_editor_property("default_value", 0.0)
    gray = expr(unreal.MaterialExpressionDesaturation, -450, 0)
    mel.connect_material_expressions(near, "RGB", gray, "")
    mel.connect_material_expressions(fraction, "", gray, "Fraction")
    tint = expr(unreal.MaterialExpressionVectorParameter, -450, 160)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    tinted = expr(unreal.MaterialExpressionMultiply, -250, 60)
    mel.connect_material_expressions(gray, "", tinted, "A")
    mel.connect_material_expressions(tint, "", tinted, "B")
    color = expr(unreal.MaterialExpressionMultiply, -50, 150)
    mel.connect_material_expressions(tinted, "", color, "A")
    mel.connect_material_expressions(variation, "", color, "B")
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = expr(unreal.MaterialExpressionConstant, -50, 350)
    rough.set_editor_property("r", 0.95)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(material)
    eal.save_asset(GROUND_MATERIAL, only_if_is_dirty=False)
    return material


def ground_instance(name, texture, tint, tiling, desaturate=0.0):
    path = f"{LOCAL}/Materials/{name}"
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    instance = asset_tools.create_asset(name, f"{LOCAL}/Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(instance, eal.load_asset(GROUND_MATERIAL))
    mel.set_material_instance_texture_parameter_value(instance, "BaseColorTex", asset(texture))
    mel.set_material_instance_texture_parameter_value(instance, "MacroTex", asset(texture))
    mel.set_material_instance_vector_parameter_value(instance, "Tint", unreal.LinearColor(tint[0], tint[1], tint[2], 1.0))
    mel.set_material_instance_scalar_parameter_value(instance, "Tiling", tiling)
    mel.set_material_instance_scalar_parameter_value(instance, "Desaturate", desaturate)
    mel.update_material_instance(instance)
    eal.save_asset(path, only_if_is_dirty=False)
    return instance


# --- Placing ----------------------------------------------------------------------------------------------------------------
def place(static_mesh, x, y, z=0.0, yaw=0.0, scale=1.0, folder="Composed", material=None, leaves=None):
    actor = actors_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(x, y, z), unreal.Rotator(0.0, 0.0, yaw))
    component = actor.static_mesh_component
    component.set_static_mesh(static_mesh)
    if material is not None:
        for index in range(component.get_num_materials()):
            component.set_material(index, material)
    if leaves is not None:
        # Another colour of leaves on this one tree: only the slots whose material is a leaf material.
        for index in range(component.get_num_materials()):
            current = component.get_material(index)
            if current is not None and "Leaves" in current.get_name():
                component.set_material(index, leaves)
    if isinstance(scale, tuple):
        actor.set_actor_scale3d(unreal.Vector(*scale))
    else:
        actor.set_actor_scale3d(unreal.Vector(scale, scale, scale))
    actor.set_folder_path(folder)
    counts[folder] = counts.get(folder, 0) + 1
    return actor


def path_offset(dx):
    return 260.0 * math.sin(dx / 700.0)


def on_path(dx, dy, margin=0.0):
    return abs(dy - path_offset(dx)) < PATH_HALF_WIDTH + margin


def free(dx, dy, margin=0.0):
    return abs(dx) < HALF - 60.0 and abs(dy) < HALF - 60.0 and not on_path(dx, dy, margin)


def around(spot, radius):
    angle, distance = rng.uniform(0.0, math.tau), radius * math.sqrt(rng.random())
    return spot[0] + math.cos(angle) * distance, spot[1] + math.sin(angle) * distance


def spots(count, min_gap, margin, avoid=(), avoid_gap=0.0, keep_clearing=True):
    """count spots inside the place, apart from each other, off the path and (by default) out of the open middle."""
    found, tries = [], 0
    while len(found) < count and tries < 4000:
        tries += 1
        dx, dy = rng.uniform(-HALF + margin, HALF - margin), rng.uniform(-HALF + margin, HALF - margin)
        if not free(dx, dy, margin * 0.5) or (keep_clearing and math.hypot(dx, dy) < CLEARING + margin * 0.5):
            continue
        if any(math.hypot(dx - x, dy - y) < min_gap for x, y in found) or any(math.hypot(dx - x, dy - y) < avoid_gap for x, y in avoid):
            continue
        found.append((dx, dy))
    return found


def group(center, kinds, spot, count, radius, scale, folder, min_gap=0.0, material=None, leaves_for=None):
    """count meshes of kinds around spot (a grove, a pile, a patch). leaves_for: index -> another leaf material."""
    placed = []
    tries = 0
    while len(placed) < count and tries < count * 40:
        tries += 1
        dx, dy = around(spot, radius)
        if not free(dx, dy) or any(math.hypot(dx - x, dy - y) < min_gap for x, y in placed):
            continue
        leaves = leaves_for(len(placed)) if leaves_for else None
        place(rng.choice(kinds), center[0] + dx, center[1] + dy, 0.0, rng.uniform(0.0, 360.0), rng.uniform(*scale), folder, material, leaves)
        placed.append((dx, dy))
    return placed


def ground_and_path(center, name, ground, path):
    plane = eal.load_asset(PLANE)
    place(plane, center[0], center[1], 0.0, 0.0, (HALF / 50.0, HALF / 50.0, 1.0), f"{name}/Ground", ground)
    # The path: overlapping dirt pieces of uneven width along the bend, so its edge is not a ruler line.
    for step in range(-16, 17):
        dx = step * 95.0
        yaw = math.degrees(math.atan(260.0 / 700.0 * math.cos(dx / 700.0))) + rng.uniform(-6.0, 6.0)
        width = PATH_HALF_WIDTH * rng.uniform(0.8, 1.2)
        place(plane, center[0] + dx, center[1] + path_offset(dx) + rng.uniform(-18.0, 18.0), 1.5 + step * 0.01, yaw, (1.5, width / 50.0, 1.0), f"{name}/Path", path)


def build(name, center, cfg):
    ground_and_path(center, name, cfg["ground"], cfg["path"])
    # Groves: trees together, open ground between them.
    groves = spots(cfg["groves"], 620.0, 330.0)
    for index, grove in enumerate(groves):
        kinds = cfg["grove_kinds"][index % len(cfg["grove_kinds"])]
        accent_at = rng.randrange(4) if index % 2 == 0 and cfg.get("accent") else -1
        trees = group(center, kinds, grove, rng.randint(4, 6), 250.0, TREE, f"{name}/Trees", min_gap=150.0,
                      leaves_for=lambda i, at=accent_at: cfg["accent"] if i == at else None)
        if cfg.get("understory"):
            group(center, cfg["understory"], grove, rng.randint(7, 11), 330.0, FERN, f"{name}/Undergrowth")
        if cfg.get("bushes"):
            for tree in rng.sample(trees, min(3, len(trees))):
                group(center, cfg["bushes"], (tree[0] * 1.08, tree[1] * 1.08), 1, 150.0, BUSH, f"{name}/Undergrowth")
        if cfg.get("saplings"):
            group(center, cfg["saplings"], grove, 2, 380.0, SAPLING, f"{name}/Trees")
        if cfg.get("litter"):
            group(center, cfg["litter"], grove, rng.randint(2, 4), 360.0, BRANCH, f"{name}/Litter")
        if cfg.get("dead") and index % 2 == 1:
            group(center, cfg["dead"], grove, rng.randint(1, 2), 330.0, LOG, f"{name}/Litter")
    if cfg.get("big"):
        for spot in spots(1, 0.0, 420.0, avoid=groves, avoid_gap=560.0):
            place(rng.choice(cfg["big"]), center[0] + spot[0], center[1] + spot[1], 0.0, rng.uniform(0.0, 360.0), rng.uniform(*BIG_TREE), f"{name}/Trees")
    # Rock piles: half of them against a grove, half in the open.
    piles = [around(grove, 330.0) for grove in rng.sample(groves, min(cfg["piles"] // 2, len(groves)))]
    piles += spots(cfg["piles"] - len(piles), 500.0, 200.0, avoid=groves, avoid_gap=380.0)
    for pile in piles:
        group(center, cfg["mid_rocks"], pile, 1, 20.0, MID_ROCK, f"{name}/Rocks")
        group(center, cfg["rocks"], pile, rng.randint(3, 5), 120.0, ROCK, f"{name}/Rocks", min_gap=45.0)
    # Patches of one kind of flower, some around a rock pile.
    if cfg.get("flowers"):
        patches = [around(pile, 160.0) for pile in piles[-2:]] + spots(cfg["patches"], 380.0, 160.0, keep_clearing=False)
        for patch in patches:
            group(center, [rng.choice(cfg["flowers"])], patch, rng.randint(12, 22), 170.0, FLOWER, f"{name}/Flowers", min_gap=28.0)
    # Stumps and trunks alone on the open ground (the dead wood of the Ghost island; a few elsewhere).
    for spot in spots(cfg.get("lone_dead", 0), 300.0, 200.0, avoid=groves, avoid_gap=300.0, keep_clearing=False):
        group(center, cfg["dead"], spot, rng.randint(1, 3), 130.0, STUMP, f"{name}/Litter", min_gap=70.0)
    # Leafy branches on the dirt, where the path passes a grove: the trees shed on it.
    if cfg.get("litter"):
        for grove in groves:
            dx = max(-HALF + 100.0, min(HALF - 100.0, grove[0]))
            if abs(grove[1] - path_offset(dx)) < 620.0:
                for _ in range(rng.randint(2, 3)):
                    x = dx + rng.uniform(-220.0, 220.0)
                    place(rng.choice(cfg["litter"]), center[0] + x, center[1] + path_offset(x) + rng.uniform(-110.0, 110.0), 2.0,
                          rng.uniform(0.0, 360.0), rng.uniform(*BRANCH) * 0.8, f"{name}/Litter")
    # Grass over everything that is not path: thick by default, a second colour in a few patches.
    dry_patches = spots(cfg.get("dry_patches", 0), 500.0, 150.0, keep_clearing=False)
    placed = 0
    while placed < cfg["grass"]:
        dx, dy = rng.uniform(-HALF + 30.0, HALF - 30.0), rng.uniform(-HALF + 30.0, HALF - 30.0)
        if on_path(dx, dy, -25.0):  # the tufts lean a little over the path's edge
            continue
        dry = any(math.hypot(dx - x, dy - y) < 230.0 for x, y in dry_patches)
        place(rng.choice(cfg["grass_kinds"]), center[0] + dx, center[1] + dy, 0.0, rng.uniform(0.0, 360.0), rng.uniform(*GRASS), f"{name}/Grass",
              cfg["grass_dry"] if dry else cfg["grass_material"])
        placed += 1


def lights():
    sun = actors_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1500), unreal.Rotator(0.0, -58.0, -35.0))
    sun.set_actor_label("Sun")
    sun_component = sun.get_component_by_class(unreal.DirectionalLightComponent)
    sun_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sun_component.set_editor_property("intensity", 11.0)
    sky = actors_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 800))
    sky.set_actor_label("SkyLight")
    sky_component = sky.get_component_by_class(unreal.SkyLightComponent)
    sky_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky_component.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
    sky_component.set_editor_property("cubemap", unreal.load_asset(AMBIENT_CUBEMAP))
    sky_component.set_editor_property("real_time_capture", False)
    sky_component.set_editor_property("intensity", 1.7)
    fog = actors_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0))
    fog.set_actor_label("Mood_HeightFog")
    fog_component = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fog_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    fog_component.set_editor_property("fog_density", 0.006)
    fog_component.set_editor_property("fog_height_falloff", 0.2)
    volume = actors_sub.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 300))
    volume.set_actor_label("Mood_Grade")
    volume.set_editor_property("unbound", True)
    settings = volume.get_editor_property("settings")
    settings.set_editor_property("override_auto_exposure_method", True)
    settings.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
    settings.set_editor_property("override_auto_exposure_apply_physical_camera_exposure", True)
    settings.set_editor_property("auto_exposure_apply_physical_camera_exposure", False)
    settings.set_editor_property("override_auto_exposure_bias", True)
    settings.set_editor_property("auto_exposure_bias", -2.0)
    volume.set_editor_property("settings", settings)
    for actor in (sun, sky, fog, volume):
        actor.set_folder_path("Lighting")


def mood_volume(name, center, mood):
    mood_asset = eal.load_asset(f"{MOODS}/DA_PT_Mood_{mood}") if eal.does_asset_exist(f"{MOODS}/DA_PT_Mood_{mood}") else None
    if mood_asset is None:
        raise StageFailed(f"DA_PT_Mood_{mood} not found: run world_moods.py first")
    volume = actors_sub.spawn_actor_from_class(unreal.PTMoodVolume, unreal.Vector(center[0], center[1], 300.0))
    volume.set_actor_label(f"Mood_{name}")
    volume.set_folder_path("Lighting")
    volume.set_actor_scale3d(unreal.Vector((HALF + 400.0) / 500.0, (HALF + 400.0) / 500.0, 3.0))
    volume.set_editor_property("mood", mood_asset)
    volume.set_editor_property("priority", 10)


def main():
    result = "OK"
    try:
        eal.make_directory(f"{LOCAL}/Materials")
        if eal.does_asset_exist(MAP):
            if not level_sub.load_level(MAP):
                raise StageFailed(f"could not open {MAP}")
            for actor in actors_sub.get_all_level_actors():
                if not isinstance(actor, (unreal.WorldSettings, unreal.Brush)):
                    actors_sub.destroy_actor(actor)
        elif not level_sub.new_level(MAP):
            raise StageFailed(f"could not create {MAP}")
        ground_master()
        lights()
        grass, dirt = "Landscape/Textures/T_Grass1_BC", "Landscape/Textures/T_Dirt1_BC"
        green, autumn = asset("Foliage/Materials/MI_Grass_NoRVT"), asset("Foliage/Materials/MI_GrassAutumn_NoRVT")
        oaks, birches = meshes("Trees/Oak", "OakTree1", "OakTree2", "OakTree3", "OakTree4"), meshes("Trees/Birch", "BirchTree1", "BirchTree2", "BirchTree3")
        firs = meshes("Trees/Fir", "FirTree1", "FirTree2", "FirTree3", "FirTree4", "FirTree5")
        small_rocks = meshes("Rocks/Classic", "RockClassic1", "RockClassic3", "RockClassic5", "RockClassic7", "RockClassic9")
        mid_rocks = meshes("Rocks/Classic", "RockClassic11", "RockClassic12")
        grass_kinds = meshes("Foliage", "Grass1", "Grass2")
        places = {
            "Forest": ((0.0, 0.0), "Forest", {
                "ground": ground_instance("MI_Composed_Forest_Ground", grass, (0.7, 0.85, 0.6), 11.0),
                "path": ground_instance("MI_Composed_Forest_Path", dirt, (0.62, 0.5, 0.38), 1.6),
                "groves": 6, "grove_kinds": [oaks, oaks, birches], "accent": asset("Trees/Materials/MI_OakLeaves_Dry"),
                "big": meshes("Trees/Oak", "OakTreeLarge1", "OakTreeLarge2"),
                "understory": meshes("Foliage", "Fern1", "Fern2", "Fern3"), "bushes": meshes("Foliage", "Bush1", "Bush2", "Bush3"),
                "saplings": meshes("Trees/Oak", "OakSapling1", "OakSapling2") + meshes("Trees/Birch", "BirchSapling1"),
                "litter": meshes("Trees/Oak", "OakBranch1", "OakBranch2"),
                "dead": meshes("Trees/Oak", "OakFallen1", "OakStump1") + meshes("Trees/Birch", "BirchStump1"), "lone_dead": 2,
                "piles": 5, "rocks": small_rocks, "mid_rocks": mid_rocks,
                "flowers": meshes("Foliage", "Flower_Allium", "Flower_DaffodilsYellow", "Flower_DaffodilsPink", "Flower_Daisies1", "Flower_Foxtails1",
                                  "Flower_TulipsRed", "Flower_TulipsYellow", "Flower_TulipsPink", "Flower_Sunflower1"),
                "patches": 9, "grass": 2600, "grass_kinds": grass_kinds, "grass_material": green, "grass_dry": autumn, "dry_patches": 3,
            }),
            "Snow": ((4000.0, 0.0), "Snow", {
                "ground": ground_instance("MI_Composed_Snow_Ground", dirt, (1.75, 1.85, 2.05), 7.0, desaturate=0.9),
                "path": ground_instance("MI_Composed_Snow_Path", dirt, (1.0, 1.02, 1.12), 1.6, desaturate=0.55),
                "groves": 6, "grove_kinds": [firs], "accent": asset("Trees/Materials/MI_FirLeaves_Dry"),
                "saplings": meshes("Trees/Fir", "FirSapling1", "FirSapling2"),
                "litter": meshes("Trees/Fir", "FirBranch1", "FirBranch2"),
                "dead": meshes("Trees/Fir", "FirFallen1", "FirFallen2", "FirStump1"), "lone_dead": 3,
                "piles": 7, "rocks": small_rocks, "mid_rocks": mid_rocks + meshes("Rocks/Classic", "RockClassic13"),
                "grass": 700, "grass_kinds": grass_kinds, "grass_material": autumn, "grass_dry": autumn, "dry_patches": 0,
            }),
            "Ghost": ((8000.0, 0.0), "Ghost", {
                "ground": ground_instance("MI_Composed_Ghost_Ground", dirt, (0.30, 0.25, 0.36), 7.0, desaturate=0.6),
                "path": ground_instance("MI_Composed_Ghost_Path", dirt, (0.42, 0.34, 0.44), 1.6, desaturate=0.5),
                "groves": 4, "grove_kinds": [meshes("Trees/Fir", "FirTree1", "FirTree2"), meshes("Trees/Oak", "OakTree2", "OakTree4")],
                "accent": asset("Trees/Materials/MI_FirLeaves_Dry"),
                "understory": meshes("Trees/Oak", "OakRoots1", "OakRoots2"),
                "litter": meshes("Trees/Oak", "OakBranch1", "OakBranch2") + meshes("Trees/Fir", "FirBranch1"),
                "dead": meshes("Trees/Oak", "OakFallen1", "OakFallen2", "OakStump1") + meshes("Trees/Fir", "FirFallen1", "FirStump1") + meshes("Trees/Birch", "BirchStump1"),
                "lone_dead": 9,
                "piles": 6, "rocks": small_rocks, "mid_rocks": meshes("Rocks/Classic", "RockClassic13", "RockClassic14"),
                "grass": 900, "grass_kinds": grass_kinds, "grass_material": autumn, "grass_dry": autumn, "dry_patches": 0,
            }),
        }
        for name, (center, mood, cfg) in places.items():
            build(name, center, cfg)
            mood_volume(name, center, mood)
        start = actors_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-200.0, 0.0, 100.0))
        start.set_folder_path("Gameplay")
        if not level_sub.save_current_level():
            raise StageFailed(f"could not save {MAP}")
        total = sum(counts.values())
        log(f"{MAP}: {total} props ({', '.join(f'{k} {v}' for k, v in sorted(counts.items()))})")
    except StageFailed as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
