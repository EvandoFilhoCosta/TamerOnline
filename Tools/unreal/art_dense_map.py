"""The second art test (2026-10-09, ADR-025 §10): a small, FULL test map with three places, each with its mood.

Everything this script makes is LOCAL ONLY and git-ignored (/Content/_LocalArtTest/, /Content/SoStylized/): the pack
"Stylized Nature & Environment Vol. 1" is the user's purchase and never enters git. L_Dev and the battery are untouched.

Before: copy the pack's Environment, Effects, Materials and Textures folders to Content/SoStylized (its assets expect
/Game/SoStylized), run art_test_audit.py (Nanite off) and world_moods.py (the mood assets). Then, editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/art_dense_map.py" -unattended -nullrhi
Screenshots: art_dense_shots.py.

What the user rejected in the first test: an empty, too clean world seen from above, repeated ground, dark shadows,
ugly water. So here the rule is density: every place is 30 x 30 m and packed.
- Forest (daytime): oaks and birches around a clearing, bushes, ferns, hundreds of flowers and grass tufts, rocks,
  fallen trunks, and a dirt path that crosses it with nothing growing on it.
- Snow (overcast): firs close together, boulders, fallen firs, stumps, pale ground.
- Ghost (dark): a dead wood: stumps, fallen trunks, roots, bare saplings, dark boulders, dark ground.
Each place has its APTMoodVolume (Forest, Snow, Ghost). Idempotent: every run rebuilds the map.
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import math
import random

import unreal

PACK = "/Game/SoStylized/Environment"
LOCAL = "/Game/_LocalArtTest"
MAP = f"{LOCAL}/L_ArtTest_Dense"
PROP_MATERIAL = "/Game/TamerOnline/Materials/Props/M_PT_Prop"
MOODS = "/Game/TamerOnline/World/Moods"
AMBIENT_CUBEMAP = "/Engine/EngineResources/GrayLightTextureCube"
PLANE = "/Engine/BasicShapes/Plane"
SEED = 20261009
HALF = 1500.0  # each place is 30 x 30 m
# place: (center x, center y, mood, ground color, path color or None)
PLACES = {
    "Forest": (0.0, 0.0, "Forest", (0.13, 0.26, 0.07), (0.30, 0.20, 0.11)),
    "Snow": (4000.0, 0.0, "Snow", (0.78, 0.83, 0.90), (0.62, 0.68, 0.76)),
    "Ghost": (8000.0, 0.0, "Ghost", (0.07, 0.06, 0.09), (0.11, 0.09, 0.12)),
}
PATH_HALF_WIDTH = 170.0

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


def mesh(path):
    asset = eal.load_asset(f"{PACK}/{path}") if eal.does_asset_exist(f"{PACK}/{path}") else None
    if asset is None:
        raise StageFailed(f"{PACK}/{path} not found: copy the pack to Content/SoStylized first")
    return asset


def flat_material(name, rgb, roughness=0.95):
    path = f"{LOCAL}/Materials/{name}"
    instance = eal.load_asset(path) if eal.does_asset_exist(path) else asset_tools.create_asset(
        name, f"{LOCAL}/Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(instance, eal.load_asset(PROP_MATERIAL))
    mel.set_material_instance_vector_parameter_value(instance, "BaseColor", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    mel.set_material_instance_scalar_parameter_value(instance, "Roughness", roughness)
    mel.update_material_instance(instance)
    eal.save_asset(path, only_if_is_dirty=False)
    return instance


def place(static_mesh, x, y, z=0.0, yaw=0.0, scale=1.0, folder="Dense", material=None, pitch=0.0):
    actor = actors_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(x, y, z), unreal.Rotator(0.0, pitch, yaw))
    component = actor.static_mesh_component
    component.set_static_mesh(static_mesh)
    if material is not None:
        component.set_material(0, material)
    if isinstance(scale, tuple):
        actor.set_actor_scale3d(unreal.Vector(*scale))
    else:
        actor.set_actor_scale3d(unreal.Vector(scale, scale, scale))
    actor.set_folder_path(folder)
    counts[folder] = counts.get(folder, 0) + 1
    return actor


def on_path(dx, dy):
    """The path crosses each place along X with a soft S bend."""
    return abs(dy - 260.0 * math.sin(dx / 700.0)) < PATH_HALF_WIDTH


def scatter(meshes, center, count, folder, scale=(0.85, 1.25), inner=0.0, outer=HALF - 60.0, keep_path=True, min_gap=0.0, taken=None):
    """count meshes inside the place's square, never on the path; min_gap keeps big things apart (taken collects spots)."""
    placed, tries = 0, 0
    while placed < count and tries < count * 30:
        tries += 1
        dx, dy = rng.uniform(-outer, outer), rng.uniform(-outer, outer)
        if math.hypot(dx, dy) < inner or (keep_path and on_path(dx, dy)):
            continue
        if taken is not None and min_gap > 0.0 and any(math.hypot(dx - px, dy - py) < min_gap for px, py in taken):
            continue
        if taken is not None:
            taken.append((dx, dy))
        place(rng.choice(meshes), center[0] + dx, center[1] + dy, 0.0, rng.uniform(0.0, 360.0), rng.uniform(*scale), folder)
        placed += 1
    return placed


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


# The pack is built for a third-person camera: oaks of 15 m, large oaks of 33 m, boulders of 9 m. Our camera looks
# down from 12.6 m (arm 1600, pitch -52), so at that size it sits inside the canopies. Everything is scaled to a
# top-down world: trees of 5 to 7 m, boulders of 2 m, and the low things (flowers, ferns, grass) a little smaller.
TREE, BIG_TREE, SAPLING, BUSH, FERN, FLOWER, GRASS = (0.30, 0.42), (0.20, 0.26), (0.35, 0.55), (0.45, 0.75), (0.5, 0.8), (0.45, 0.7), (0.7, 1.2)
ROCK, MID_ROCK, BOULDER, CLUMP, LOG, STUMP, ROOTS, BRANCH = (0.7, 1.4), (0.35, 0.6), (0.18, 0.3), (0.08, 0.12), (0.4, 0.6), (0.4, 0.7), (0.3, 0.45), (0.6, 1.0)


def ground_and_path(center, ground, path, folder, bend=True):
    plane = eal.load_asset(PLANE)
    place(plane, center[0], center[1], 0.0, 0.0, (HALF / 50.0, HALF / 50.0, 1.0), f"{folder}/Ground", ground)
    for step in range(-15, 16):
        dx = step * 100.0
        yaw = math.degrees(math.atan(260.0 / 700.0 * math.cos(dx / 700.0))) if bend else 0.0
        place(plane, center[0] + dx, center[1] + 260.0 * math.sin(dx / 700.0), 1.5, yaw, (1.25, PATH_HALF_WIDTH / 50.0, 1.0), f"{folder}/Path", path)


def build_forest(center, ground, path):
    ground_and_path(center, ground, path, "Forest")
    trees = [mesh(f"Trees/Oak/SM_OakTree{i}") for i in (1, 2, 3, 4)] + [mesh(f"Trees/Birch/SM_BirchTree{i}") for i in (1, 2, 3)]
    big = [mesh(f"Trees/Oak/SM_OakTreeLarge{i}") for i in (1, 2)]
    taken = []
    scatter(big, center, 6, "Forest/Trees", BIG_TREE, min_gap=600.0, taken=taken)
    scatter(trees, center, 60, "Forest/Trees", TREE, min_gap=300.0, taken=taken)
    scatter([mesh(f"Trees/Oak/SM_OakSapling{i}") for i in (1, 2)] + [mesh(f"Trees/Birch/SM_BirchSapling{i}") for i in (1, 2)], center, 45, "Forest/Trees", SAPLING)
    scatter([mesh(f"Foliage/SM_Bush{i}") for i in (1, 2, 3)], center, 130, "Forest/Bushes", BUSH)
    scatter([mesh(f"Foliage/SM_Fern{i}") for i in (1, 2, 3)], center, 220, "Forest/Bushes", FERN)
    flowers = [mesh(f"Foliage/SM_Flower_{n}") for n in ("Allium", "DaffodilsOrange", "DaffodilsPink", "DaffodilsYellow", "Daisies1", "Foxtails1",
                                                         "TulipsOrange", "TulipsPink", "TulipsRed", "TulipsYellow", "Sunflower1")]
    scatter(flowers, center, 520, "Forest/Flowers", FLOWER)
    # The pack's grass tufts take their color from the landscape's virtual texture, which a plain ground doesn't have:
    # they render black. Ferns and small bushes carry the undergrowth instead, until the map is a real landscape.
    scatter([mesh(f"Foliage/SM_Fern{i}") for i in (1, 2, 3)], center, 420, "Forest/Undergrowth", (0.3, 0.5))
    scatter([mesh(f"Rocks/Classic/SM_RockClassic{i}") for i in (1, 3, 5, 7, 9)], center, 70, "Forest/Rocks", ROCK)
    scatter([mesh("Rocks/Classic/SM_BoulderClassic1"), mesh("Rocks/Classic/SM_BoulderClassic3")], center, 10, "Forest/Rocks", BOULDER)
    scatter([mesh("Trees/Oak/SM_OakFallen1"), mesh("Trees/Oak/SM_OakFallen2")], center, 10, "Forest/Rocks", LOG)
    scatter([mesh("Trees/Oak/SM_OakStump1"), mesh("Trees/Birch/SM_BirchStump1")], center, 14, "Forest/Rocks", STUMP)


def build_snow(center, ground, path):
    ground_and_path(center, ground, path, "Snow", bend=False)
    taken = []
    # Firs are tall and narrow: fewer and smaller than the oaks, or the camera sees only their tops.
    scatter([mesh(f"Trees/Fir/SM_FirTree{i}") for i in (1, 2, 3, 4, 5)], center, 46, "Snow/Trees", (0.2, 0.28), min_gap=330.0, taken=taken)
    scatter([mesh("Trees/Fir/SM_FirSapling1"), mesh("Trees/Fir/SM_FirSapling2")], center, 150, "Snow/Trees", (0.3, 0.5))
    scatter([mesh(f"Rocks/Classic/SM_BoulderClassic{i}") for i in (1, 2, 3, 4, 5)], center, 45, "Snow/Rocks", BOULDER)
    scatter([mesh("Rocks/Classic/SM_BoulderClumpClassic1")], center, 6, "Snow/Rocks", CLUMP)
    scatter([mesh(f"Rocks/Classic/SM_RockClassic{i}") for i in (2, 4, 6, 8, 10)], center, 220, "Snow/Rocks", ROCK)
    scatter([mesh("Rocks/Classic/SM_RockClassic12")], center, 40, "Snow/Rocks", MID_ROCK)
    scatter([mesh(f"Trees/Fir/SM_FirFallen{i}") for i in (1, 2, 3)], center, 22, "Snow/Rocks", LOG)
    scatter([mesh("Trees/Fir/SM_FirStump1")], center, 26, "Snow/Rocks", STUMP)
    scatter([mesh("Trees/Fir/SM_FirBranch1"), mesh("Trees/Fir/SM_FirBranch2")], center, 140, "Snow/Rocks", BRANCH)


def build_ghost(center, ground, path):
    ground_and_path(center, ground, path, "Ghost", bend=False)
    taken = []
    stumps = [mesh("Trees/Oak/SM_OakStump1"), mesh("Trees/Birch/SM_BirchStump1"), mesh("Trees/Fir/SM_FirStump1")]
    scatter(stumps, center, 110, "Ghost/Dead", STUMP, min_gap=150.0, taken=taken)
    scatter([mesh("Trees/Oak/SM_OakFallen1"), mesh("Trees/Oak/SM_OakFallen2")] + [mesh(f"Trees/Fir/SM_FirFallen{i}") for i in (1, 2, 3)], center, 60, "Ghost/Dead", LOG)
    scatter([mesh("Trees/Oak/SM_OakRoots1"), mesh("Trees/Oak/SM_OakRoots2")], center, 70, "Ghost/Dead", ROOTS)
    scatter([mesh("Trees/Oak/SM_OakBranch1"), mesh("Trees/Oak/SM_OakBranch2"), mesh("Trees/Fir/SM_FirBranch1")], center, 240, "Ghost/Dead", BRANCH)
    scatter([mesh(f"Rocks/Classic/SM_BoulderClassic{i}") for i in (2, 3, 4)], center, 12, "Ghost/Rocks", (0.12, 0.2))
    # RockClassic 13 to 16 are big rocks, not pebbles: few and small, or the dead wood disappears under a sea of stone.
    scatter([mesh(f"Rocks/Classic/SM_RockClassic{i}") for i in (13, 14, 15, 16)], center, 45, "Ghost/Rocks", (0.2, 0.4))
    scatter([mesh(f"Rocks/Classic/SM_RockClassic{i}") for i in (1, 3, 5, 7, 9)], center, 60, "Ghost/Rocks", (0.35, 0.7))
    scatter([mesh("Rocks/Classic/SM_RockClassic11")], center, 14, "Ghost/Rocks", (0.25, 0.4))
    # A few trees left standing, far apart: silhouettes in the fog.
    scatter([mesh("Trees/Fir/SM_FirTree1"), mesh("Trees/Oak/SM_OakTree2")], center, 14, "Ghost/Trees", TREE, min_gap=500.0, taken=taken)


def mood_volumes():
    for name, (x, y, mood, _, _) in PLACES.items():
        asset = eal.load_asset(f"{MOODS}/DA_PT_Mood_{mood}") if eal.does_asset_exist(f"{MOODS}/DA_PT_Mood_{mood}") else None
        if asset is None:
            raise StageFailed(f"DA_PT_Mood_{mood} not found: run world_moods.py first")
        volume = actors_sub.spawn_actor_from_class(unreal.PTMoodVolume, unreal.Vector(x, y, 300.0))
        volume.set_actor_label(f"Mood_{name}")
        volume.set_folder_path("Lighting")
        volume.set_actor_scale3d(unreal.Vector((HALF + 400.0) / 500.0, (HALF + 400.0) / 500.0, 3.0))
        volume.set_editor_property("mood", asset)
        volume.set_editor_property("priority", 10)


def main():
    result = "OK"
    try:
        eal.make_directory(f"{LOCAL}/Materials")
        if eal.does_asset_exist(MAP):
            # Every run rebuilds it: open the map and empty it.
            if not level_sub.load_level(MAP):
                raise StageFailed(f"could not open {MAP}")
            for actor in actors_sub.get_all_level_actors():
                if not isinstance(actor, (unreal.WorldSettings, unreal.Brush)):
                    actors_sub.destroy_actor(actor)
        elif not level_sub.new_level(MAP):
            raise StageFailed(f"could not create {MAP}")
        lights()
        builders = {"Forest": build_forest, "Snow": build_snow, "Ghost": build_ghost}
        for name, (x, y, _, ground_rgb, path_rgb) in PLACES.items():
            ground = flat_material(f"MI_Dense_{name}_Ground", ground_rgb)
            path = flat_material(f"MI_Dense_{name}_Path", path_rgb)
            builders[name]((x, y), ground, path)
        mood_volumes()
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
