"""Repairs the colour textures of the local creature models that the importer took for normal maps.

The Unreal importer guesses that a mostly blue picture is a normal map and stores it as TC_NORMALMAP without sRGB:
BC5 keeps only red and green, so a blue body shows green (Creature007's head on 2026-10-14). Every colour texture under
/Game/_LocalPlaceholder (a name with "_alb", the shiny "_rare_alb" too) gets TC_DEFAULT and sRGB back. Normal maps
("_nrm") and masks are left alone. m2s3_import_placeholders.py now sets this on import; this script fixes a machine
that imported before. Local assets only (never committed).

It also points a material at the AO composite when the model's composite colour is empty (Creature129 drew black: its
"_alb_comp" picture is 4 KB of nothing beside the colour in "_alb_compao"), judged by the extracted pictures in
Saved/PlaceholderImport/<Key>.

Idempotent. Headless:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/fix_local_creature_textures.py" -unattended -nullrhi
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import os

import unreal

ROOT = "/Game/_LocalPlaceholder"
EXTRACTED = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "PlaceholderImport")
eal = unreal.EditorAssetLibrary


def log(message):
    unreal.log(f"[PT] {message}")


def is_colour(name):
    lowered = name.lower()
    return "_alb" in lowered and "_nrm" not in lowered


def use_ao_composites():
    """Material instances whose BaseColor is an empty "_alb_comp" get the "_alb_compao" texture of the same part."""
    moved = 0
    for path in eal.list_assets(ROOT, recursive=True, include_folder=False):
        instance = eal.load_asset(path)
        if not isinstance(instance, unreal.MaterialInstanceConstant):
            continue
        texture = unreal.MaterialEditingLibrary.get_material_instance_texture_parameter_value(instance, "BaseColor")
        if texture is None or not texture.get_name().endswith("_alb_comp"):
            continue
        name = texture.get_name()  # T_<Key>_<part>_alb_comp
        key = name.split("_")[1]
        plain = os.path.join(EXTRACTED, key, f"{name}.png")
        ao = os.path.join(EXTRACTED, key, f"{name}ao.png")
        replacement = eal.load_asset(texture.get_path_name().rsplit(".", 1)[0] + "ao")
        if (os.path.exists(plain) and os.path.exists(ao) and replacement is not None
                and os.path.getsize(plain) * 10 < os.path.getsize(ao)):
            unreal.MaterialEditingLibrary.set_material_instance_texture_parameter_value(instance, "BaseColor", replacement)
            eal.save_loaded_asset(instance, only_if_is_dirty=False)
            moved += 1
            log(f"{instance.get_name()}: BaseColor {name} -> {replacement.get_name()}")
    return moved


def main():
    result = "OK"
    try:
        fixed = 0
        if not eal.does_directory_exist(ROOT):
            log(f"{ROOT} does not exist on this machine: nothing to fix")
        for path in eal.list_assets(ROOT, recursive=True, include_folder=False):
            name = path.split("/")[-1].split(".")[0]
            if not name.startswith("T_") or not is_colour(name):
                continue
            texture = eal.load_asset(path)
            if not isinstance(texture, unreal.Texture2D):
                continue
            wrong = (texture.get_editor_property("compression_settings") != unreal.TextureCompressionSettings.TC_DEFAULT
                     or not texture.get_editor_property("srgb"))
            if wrong:
                texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
                texture.set_editor_property("srgb", True)
                eal.save_loaded_asset(texture, only_if_is_dirty=False)
                fixed += 1
                log(f"fixed {name}")
        log(f"{fixed} colour texture(s) fixed")
        log(f"{use_ao_composites()} material(s) moved to the AO composite colour")
    except Exception as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
