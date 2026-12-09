"""Imports the cube icons drawn by Tools/ui/make_cube_icons.py (Art/UI/Icons/Cubes/*.png) into
/Game/TamerOnline/UI/Icons/Cubes as UI textures. PTCreatureArt::GetItemIcon finds a cube's icon there by its element and tier
(UPTGrowthSettings::CubeIconFolder) when the machine has no local picture for the item.

Idempotent. Headless:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/ui_cube_icons.py" -unattended -nullrhi
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import glob
import os

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SOURCE = os.path.join(PROJECT_DIR, "Art", "UI", "Icons", "Cubes")
FOLDER = "/Game/TamerOnline/UI/Icons/Cubes"
EXPECTED = 60  # 15 elements x 4 tiers

eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


class StageFailed(Exception):
    pass


def log(message):
    unreal.log(f"[PT] {message}")


def import_texture(path, name):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", FOLDER)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    asset_tools.import_asset_tasks([task])
    texture = eal.load_asset(f"{FOLDER}/{name}")
    if texture is None:
        raise StageFailed(f"could not import {path}")
    texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property("srgb", True)
    texture.set_editor_property("never_stream", True)
    eal.save_asset(f"{FOLDER}/{name}", only_if_is_dirty=False)


def main():
    result = "OK"
    try:
        files = sorted(glob.glob(os.path.join(SOURCE, "T_PT_Cube_*.png")))
        if len(files) != EXPECTED:
            raise StageFailed(f"{len(files)} pictures in {SOURCE}, expected {EXPECTED}: run Tools/ui/make_cube_icons.py")
        eal.make_directory(FOLDER)
        for path in files:
            import_texture(path, os.path.splitext(os.path.basename(path))[0])
        log(f"{len(files)} cube icons in {FOLDER}")
    except Exception as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
