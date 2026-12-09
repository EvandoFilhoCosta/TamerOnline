"""Body part catalog and shared CPD tint material. --check validates CSVs without Unreal.
Run in Unreal Python, or a pythonscript commandlet with -AllowCommandletRendering.
"""
import csv
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TYPES = ("Head", "Hair", "Eyes", "Brows", "Underwear")
CATALOG = "/Game/TamerOnline/Data/Appearance/DA_PT_BodyParts"
MATERIAL = "/Game/TamerOnline/Materials/Characters/M_PT_PartTint"


def read_data():
    with (ROOT / "Tools/unreal/data/body_parts.csv").open(encoding="utf-8-sig", newline="") as file:
        parts = list(csv.DictReader(file))
    seen = set()
    for row in parts:
        key = (row["type"], int(row["part_id"]))
        if key[0] not in TYPES or not 1 <= key[1] <= 255 or key in seen:
            raise ValueError(f"Invalid or duplicate part: {key}")
        seen.add(key)
        if not 0 <= int(row["body_id"]) <= 255 or not row["name_key"]:
            raise ValueError(f"Invalid body or name: {key}")
        if bool(row["mesh"]) == bool(row["rigid_mesh"]) or (row["rigid_mesh"] and not row["bone"]):
            raise ValueError(f"Exactly one mesh required; rigid parts need a bone: {key}")
        for field in ("offset_x", "offset_y", "offset_z", "pitch", "yaw", "roll", "scale"):
            if not math.isfinite(float(row[field])):
                raise ValueError(f"Non-finite {field}: {key}")
        if float(row["scale"]) <= 0:
            raise ValueError(f"Invalid scale: {key}")
    palettes = {"hair": {}, "eyes": {}}
    with (ROOT / "Tools/unreal/data/part_palettes.csv").open(encoding="utf-8-sig", newline="") as file:
        for row in csv.DictReader(file):
            palette, index = row["palette"], int(row["index"])
            colour = tuple(float(row[channel]) for channel in ("r", "g", "b"))
            if palette not in palettes or not 0 <= index <= 255 or index in palettes[palette]:
                raise ValueError(f"Invalid or duplicate palette index: {palette} {index}")
            if not all(math.isfinite(value) and 0 <= value <= 1 for value in colour):
                raise ValueError(f"Invalid colour: {palette} {index}")
            palettes[palette][index] = colour
    for name, entries in palettes.items():
        if not entries or sorted(entries) != list(range(len(entries))):
            raise ValueError(f"Palette {name} must start at zero with no gaps")
    return parts, palettes


def make_rotation(unreal, row):
    # Python positional order is roll/pitch/yaw. Name the CSV axes explicitly.
    return unreal.Rotator(pitch=float(row["pitch"]), yaw=float(row["yaw"]), roll=float(row["roll"]))


def import_assets():
    import unreal
    parts, palettes = read_data()
    assets = unreal.EditorAssetLibrary
    catalog_class = unreal.load_class(None, "/Script/PTGameplay.PTBodyPartCatalog")
    if catalog_class is None:
        raise ValueError("PTBodyPartCatalog is unavailable: compile TamerOnlineEditor first")
    for row in parts:
        for field in ("mesh", "rigid_mesh", "material"):
            if row[field] and row[field] != MATERIAL and assets.load_asset(row[field]) is None:
                raise ValueError(f"Missing {field}: {row[field]}")
    editing = unreal.MaterialEditingLibrary
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    assets.make_directory(MATERIAL.rsplit("/", 1)[0])
    material = assets.load_asset(MATERIAL) if assets.does_asset_exist(MATERIAL) else None
    if material is None:
        material = asset_tools.create_asset(MATERIAL.rsplit("/", 1)[1], MATERIAL.rsplit("/", 1)[0], unreal.Material, unreal.MaterialFactoryNew())
    editing.delete_all_material_expressions(material)
    tint = editing.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -300, 0)
    tint.set_editor_property("parameter_name", "PartTint")
    tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    tint.set_editor_property("use_custom_primitive_data", True)
    tint.set_editor_property("primitive_data_index", 20)
    editing.connect_material_property(tint, "", unreal.MaterialProperty.MP_BASE_COLOR)
    editing.recompile_material(material)
    assets.save_asset(MATERIAL, only_if_is_dirty=False)
    entries = []
    for row in parts:
        entry = unreal.PTBodyPartEntry()
        entry.set_editor_property("type", getattr(unreal.PTBodyPart, row["type"].upper()))
        for field in ("part_id", "body_id"):
            entry.set_editor_property(field, int(row[field]))
        entry.set_editor_property("name_key", row["name_key"])
        entry.set_editor_property("bone", row["bone"] or "None")
        for field in ("mesh", "rigid_mesh", "material"):
            if row[field]:
                asset = assets.load_asset(row[field])
                if asset is None:
                    raise ValueError(f"Missing {field}: {row[field]}")
                entry.set_editor_property(field, asset)
        scale = float(row["scale"])
        entry.set_editor_property("offset", unreal.Transform(
            location=unreal.Vector(*(float(row[field]) for field in ("offset_x", "offset_y", "offset_z"))),
            rotation=make_rotation(unreal, row),
            scale=unreal.Vector(scale, scale, scale)))
        entries.append(entry)
    catalog = assets.load_asset(CATALOG) if assets.does_asset_exist(CATALOG) else None
    if catalog is None:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", catalog_class)
        catalog = asset_tools.create_asset(CATALOG.rsplit("/", 1)[1], CATALOG.rsplit("/", 1)[0], catalog_class, factory)
    catalog.set_editor_property("parts", entries)
    for name, entries in palettes.items():
        catalog.set_editor_property("hair_palette" if name == "hair" else "eye_palette", [unreal.LinearColor(*entries[index], 1) for index in range(len(entries))])
    assets.save_asset(CATALOG, only_if_is_dirty=False)
    unreal.log("[PT] RESULT: OK (body part catalog and CPD material)")


if __name__ == "__main__":
    import sys
    if "--check" in sys.argv:
        parts, palettes = read_data()
        print(f"[PT] RESULT: OK ({len(parts)} parts; palettes: {', '.join(palettes)})")
    else:
        import_assets()