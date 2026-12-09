"""The pirate islands' plants in the game's stylized look (the owner, 27/10: trees and the rest looking more like the
creatures' world). Local only, like the pack.

Run headless, editor closed, after pirate_islands.py:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/pirate_look.py" -unattended -AllowCommandletRendering
What it does (again on every run):
- every painted plant type of the pack (its foliage types, SMF_*) draws a stylized plant of about its size from the
  packs we have (SoStylized firs, bushes, ferns, flowers and grass; StylizedNatureMegaKit and SkyTown bushes): the
  pack's real-looking firs and beeches (whose material does not compile here) go. The pack's own meshes are written
  down in Saved/Backups/PirateIsland/foliage_types.json the first time (to undo: set them back from there);
- every palm of the three islands' maps is one of Kobo_Nature's stylized palms, its leaves green (MI_PT_PirateLeaves);
- the grass is MI_PT_PirateGrass (SoStylized's, a deeper green), in /Game/_LocalPirate/Look.
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import json
import os

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
BACKUP = os.path.join(PROJECT_DIR, "Saved", "Backups", "PirateIsland", "foliage_types.json")
VEG = "/Game/PIrateIsland/StaticMeshes/Vegetation/Foliage"
SO = "/Game/SoStylized/Environment"
MEGA = "/Game/StylizedNatureMegaKit/Meshes"
SKY = "/Game/Fab/SkyTown/Meshes"
KOBO = "/Game/Kobo_Nature/Meshes/SM-Palm"
LOOK_DIR = "/Game/_LocalPirate/Look"
# Our own looks (children of the packs' materials, less saturated as the art direction asks): the grass a deeper
# green than SoStylized's lime, the Kobo palms' leaves green instead of their yellow-to-pink gradient.
GRASS_MATERIAL = f"{LOOK_DIR}/MI_PT_PirateGrass"
PALM_LEAVES = f"{LOOK_DIR}/MI_PT_PirateLeaves"
LOOKS = ((GRASS_MATERIAL, f"{SO}/Foliage/Materials/MI_Grass_NoRVT",
          {"Base Color": (0.10, 0.19, 0.055), "Offgrass Color": (0.13, 0.20, 0.07)}),
         (PALM_LEAVES, "/Game/Kobo_Nature/Materials/M-Instances/MI-Leaves/MI-PalmLeaves-03",
          {"Gradient Top": (0.42, 0.62, 0.20), "Gradient Bottom": (0.10, 0.30, 0.10)}))
PALM_LEAF_SLOT = "Material_02"
# Pack foliage type -> (stylized mesh, material for every slot or None). Picked by size: a painted instance keeps its
# scale, so each replacement is about as big as what it replaces (the firs a little lower: the camera sees more).
FOLIAGE = {
    "SilverFir/Meshes/SMF_SilverFir_01": (f"{SO}/Trees/Fir/SM_FirTree4", None),
    "SilverFir/Meshes/SMF_SilverFir_02": (f"{SO}/Trees/Fir/SM_FirTree1", None),
    "SilverFir/Meshes/SMF_SilverFir_03": (f"{SO}/Trees/Fir/SM_FirTree5", None),
    "SilverFir/Meshes/SMF_SilverFir_04": (f"{SO}/Trees/Fir/SM_FirTree2", None),
    "SilverFir/Meshes/SMF_SilverFir_05": (f"{SO}/Trees/Fir/SM_FirTree3", None),
    "SilverFir/Meshes/SMF_SilverFir_06": (f"{SO}/Foliage/SM_Bush3", None),
    "EuropeanBeech/Meshes/SMF_EuropeanBeech_01": (f"{SO}/Foliage/SM_Bush2", None),
    "EuropeanBeech/Meshes/SMF_EuropeanBeech_02": (f"{MEGA}/SM_Bush_Common", None),
    "EuropeanBeech/Meshes/SMF_EuropeanBeech_03": (f"{MEGA}/SM_Bush_Common_Flowers", None),
    "EuropeanBeech/Meshes/SMF_EuropeanBeech_04": (f"{SKY}/SM_ForestShrub01", None),
    "EuropeanBeech/Meshes/SMF_EuropeanBeech_05": (f"{SKY}/SM_ForestShrub02", None),
    "EagleFern/Meshes/SMF_EagleFern_01": (f"{SO}/Foliage/SM_Fern3", None),
    "EagleFern/Meshes/SMF_EagleFern_02": (f"{SO}/Foliage/SM_Fern1", None),
    "EagleFern/Meshes/SMF_EagleFern_03": (f"{SO}/Foliage/SM_Fern2", None),
    "EagleFern/Meshes/SMF_EagleFern_04": (f"{SO}/Foliage/SM_Fern1", None),
    "WildCarot/Meshes/SMF_WildCarrot_01": (f"{SO}/Foliage/SM_Flower_Daisies1", None),
    "WildCarot/Meshes/SMF_WildCarrot_02": (f"{SO}/Foliage/SM_Flower_TulipsRed", None),
    "WildCarot/Meshes/SMF_WildCarrot_03": (f"{SO}/Foliage/SM_Flower_DaffodilsYellow", None),
    "WildGrass/Meshes/SMF_WildGrass_01": (f"{SO}/Foliage/SM_Grass1", GRASS_MATERIAL),
    "WildGrass/Meshes/SMF_WildGrass_02": (f"{SO}/Foliage/SM_Grass2", GRASS_MATERIAL),
    "WildGrass/Meshes/SMF_WildGrass_03": (f"{SO}/Foliage/SM_Grass1", GRASS_MATERIAL),
    "WildGrass/Meshes/SMF_WildGrass_04": (f"{SO}/Foliage/SM_Grass2", GRASS_MATERIAL),
    "WildGrass/Meshes/SMF_WildGrass_05": (f"{SO}/Foliage/SM_Grass2", GRASS_MATERIAL),
    "WildGrass/Meshes/SMF_WildGrass_06": (f"{SO}/Foliage/SM_Grass2", GRASS_MATERIAL),
}
PALMS = {"SM_PalmTree_01": f"{KOBO}/SM-Palm-05", "SM_PalmTree_02": f"{KOBO}/SM-Palm-04", "SM_PalmTree_03": f"{KOBO}/SM-Palm-01"}
MAPS = ("/Game/PIrateIsland/Levels/Pirate_Island", "/Game/_LocalPirate/Islands/L_PirateIsland_North", "/Game/_LocalPirate/Islands/L_PirateIsland_South")

eal = unreal.EditorAssetLibrary
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


class StageFailed(Exception):
    pass


def log(message):
    unreal.log(f"[PT] {message}")


def make_looks():
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mel = unreal.MaterialEditingLibrary
    for path, parent_path, colours in LOOKS:
        look = eal.load_asset(path) if eal.does_asset_exist(path) else tools.create_asset(path.rsplit("/", 1)[1], LOOK_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        parent = eal.load_asset(parent_path)
        if look is None or parent is None:
            raise StageFailed(f"could not make {path}")
        mel.set_material_instance_parent(look, parent)
        for name, (r, g, b) in colours.items():
            mel.set_material_instance_vector_parameter_value(look, name, unreal.LinearColor(r, g, b, 1.0))
        mel.update_material_instance(look)
        eal.save_loaded_asset(look, False)
    log(f"looks: {len(LOOKS)} materials")


def restyle_foliage():
    backup = {}
    if os.path.exists(BACKUP):
        with open(BACKUP, encoding="utf-8") as source:
            backup = json.load(source)
    changed = 0
    for key, (mesh_path, material_path) in FOLIAGE.items():
        path = f"{VEG}/{key}"
        foliage_type = eal.load_asset(path)
        mesh = eal.load_asset(mesh_path)
        if foliage_type is None or mesh is None:
            raise StageFailed(f"missing {path if foliage_type is None else mesh_path}")
        old = foliage_type.get_editor_property("mesh")
        if path not in backup and old is not None:
            backup[path] = old.get_path_name()
        foliage_type.set_editor_property("mesh", mesh)
        material = eal.load_asset(material_path) if material_path else None
        foliage_type.set_editor_property("override_materials", [material] * len(mesh.get_editor_property("static_materials")) if material else [])
        eal.save_loaded_asset(foliage_type, False)
        changed += 1
    os.makedirs(os.path.dirname(BACKUP), exist_ok=True)
    with open(BACKUP, "w", encoding="utf-8") as target:
        json.dump(backup, target, indent=1)
    log(f"foliage types restyled: {changed} (the pack's meshes in {BACKUP})")


def restyle_palms():
    """Every pirate palm of the open map becomes a Kobo palm; returns how many."""
    swapped = 0
    for actor in actors_sub.get_all_level_actors():
        if not isinstance(actor, unreal.StaticMeshActor):
            continue
        component = actor.static_mesh_component
        mesh = component.static_mesh
        if mesh and (mesh.get_name() in PALMS or mesh.get_path_name().startswith(KOBO)):
            if mesh.get_name() in PALMS:
                component.set_static_mesh(eal.load_asset(PALMS[mesh.get_name()]))
            slot = component.get_material_index(PALM_LEAF_SLOT)
            if slot >= 0:
                component.set_material(slot, eal.load_asset(PALM_LEAVES))
            swapped += 1
    return swapped


def main():
    result = "OK"
    try:
        make_looks()
        restyle_foliage()
        for path in MAPS:
            if not eal.does_asset_exist(path):
                raise StageFailed(f"no {path}: run pirate_islands.py first")
            if not level_sub.load_level(path):
                raise StageFailed(f"could not open {path}")
            palms = restyle_palms()
            # Saving also writes the plants drawn with their type's new mesh.
            if not level_sub.save_current_level():
                raise StageFailed(f"could not save {path}")
            log(f"{path.rsplit('/', 1)[1]}: {palms} palms restyled")
    except Exception as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
