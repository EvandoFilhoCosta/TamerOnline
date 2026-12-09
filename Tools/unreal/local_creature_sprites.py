"""The creatures' icons and portraits from the user's sprite folder, as LOCAL assets (2026-10-20; block 5).

Sprites of another company's characters never go to git and are never published (the user's rule; the same as the
placeholder models): everything this script writes is under /Game/_LocalPlaceholder (git-ignored).
- source: docs/maps/sprits/creature (or a "Sprites" folder: see SOURCES): "<id>.png" files by species id; the large
  picture is other/official-artwork/<id>.png (475 px), the icon is made from the same picture capped at 128 px (it is
  drawn at 40 px, and the small pixel sprites of the folder do not sit well beside the canvas's look);
- one icon and one portrait per species of Tools/unreal/data/species.csv;
- the small picture of every item of items.csv that the folder has (items/<key in kebab-case>.png);
- writes /Game/_LocalPlaceholder/DA_PT_LocalCreatureSprites (UPTLocalCreatureSprites: species id to both textures).
The game finds a picture through PTCreatureArt and shows the type's icon when there is none.

Idempotent. Headless:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/local_creature_sprites.py" -unattended -nullrhi
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import csv
import os
import re

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SOURCES = [os.path.join(PROJECT_DIR, "docs", "maps", name, "creature") for name in ("sprits", "Sprites", "sprites")]
SPECIES_CSV = os.path.join(PROJECT_DIR, "Tools", "unreal", "data", "species.csv")
ITEMS_CSV = os.path.join(PROJECT_DIR, "Tools", "unreal", "data", "items.csv")
ICONS_CSV = os.path.join(PROJECT_DIR, "Tools", "unreal", "data", "item_icons.csv")
DEST = "/Game/_LocalPlaceholder/Sprites"
ASSET_DIR = "/Game/_LocalPlaceholder"
ASSET = f"{ASSET_DIR}/DA_PT_LocalCreatureSprites"
ICON_MAX = 128

eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[PT] {msg}")


def import_texture(path, name, max_size):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", DEST)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    asset_tools.import_asset_tasks([task])
    texture = eal.load_asset(f"{DEST}/{name}")
    if texture is None:
        return None
    # A picture for the UI: its colours as drawn, no streaming, mips so that a 475 px picture drawn small stays clean.
    texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property("srgb", True)
    texture.set_editor_property("never_stream", True)
    texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
    if max_size:
        texture.set_editor_property("max_texture_size", max_size)
    eal.save_asset(f"{DEST}/{name}", only_if_is_dirty=False)
    return texture


def main():
    source = next((path for path in SOURCES if os.path.isdir(path)), None)
    if source is None:
        log(f"no sprite folder on this machine ({SOURCES[0]}): nothing written; the game shows the type's icon")
        log("RESULT: OK")
        return
    with open(SPECIES_CSV, encoding="utf-8", newline="") as rows:
        species = [(int(row["species_id"]), row["key"].strip()) for row in csv.DictReader(rows)]
    eal.make_directory(DEST)
    entries = {}
    missing = []
    for species_id, key in sorted(species):
        large = os.path.join(source, "other", "official-artwork", f"{species_id}.png")
        if not os.path.isfile(large):
            large = os.path.join(source, "other", "home", f"{species_id}.png")
        if not os.path.isfile(large):
            missing.append(f"{species_id} {key}")
            continue
        portrait = import_texture(large, f"T_PT_Portrait_{species_id:04d}", 0)
        icon = import_texture(large, f"T_PT_Icon_{species_id:04d}", ICON_MAX)
        if portrait is None or icon is None:
            unreal.log_error(f"[PT] {species_id} {key}: the import failed")
            log("RESULT: FAILED")
            return
        sprites = unreal.PTSpeciesSprites()
        sprites.set_editor_property("icon", icon)
        sprites.set_editor_property("portrait", portrait)
        entries[species_id] = sprites
    visuals = eal.load_asset(ASSET) if eal.does_asset_exist(ASSET) else None
    if visuals is None:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.PTLocalCreatureSprites)
        visuals = asset_tools.create_asset("DA_PT_LocalCreatureSprites", ASSET_DIR, unreal.PTLocalCreatureSprites, factory)
    visuals.set_editor_property("species", entries)
    # The items' small pictures of the same folder ("capture-orb.png" for the key capture-orb): local too.
    items = {}
    with open(ITEMS_CSV, encoding="utf-8", newline="") as rows:
        for row in csv.DictReader(rows):
            file_name = re.sub(r"(?<!^)(?=[A-Z])", "-", row["key"].strip()).lower() + ".png"
            path = os.path.join(os.path.dirname(source), "items", file_name)
            if os.path.isfile(path):
                texture = import_texture(path, f"T_PT_Item_{int(row['item_id']):04d}", 0)
                if texture is not None:
                    items[int(row["item_id"])] = texture
    # The rest come from the owner's item icon folder, through the map of Tools/unreal/data/item_icons.csv
    # (docs/pipeline/item-icons.md). The cubes have no icon of their own there: one per tier, the same for every element.
    icons_dir = os.path.join(os.path.dirname(source), "icones_itens")
    cube_tiers = {"Basic": "07441_ice_cube.png", "Medium": "07442_ice_cube.png", "Ultra": "07444_ice_cube.png", "Mega": "07445_ice_cube.png"}
    mapped = 0
    if os.path.isfile(ICONS_CSV) and os.path.isdir(icons_dir):
        with open(ICONS_CSV, encoding="utf-8-sig", newline="") as rows:
            for row in csv.DictReader(rows):
                item_id = int(row["item_id"])
                file_name = row["icon_file"].strip()
                if not file_name and row["key"].endswith("Cube"):
                    file_name = next((icon for tier, icon in cube_tiers.items() if row["key"].endswith(tier + "Cube")), "")
                path = os.path.join(icons_dir, file_name)
                if item_id in items or not file_name or not os.path.isfile(path):
                    continue
                texture = import_texture(path, f"T_PT_Item_{item_id:04d}", 0)
                if texture is not None:
                    items[item_id] = texture
                    mapped += 1
    visuals.set_editor_property("items", items)
    log(f"{len(items)} items have a picture ({mapped} from the mapped icon folder)")
    eal.save_asset(ASSET, only_if_is_dirty=False)
    log(f"{ASSET}: {len(entries)} of {len(species)} species have an icon and a portrait" + (f"; none in the folder for: {', '.join(missing)}" if missing else ""))
    log("RESULT: OK")


main()
