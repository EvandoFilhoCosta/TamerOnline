"""Inventory of the character pack "Action Male and Female" (2026-10-19; blocks 35 and 37 of the work order).

The pack is local only (Content/Action_Male_and_Female, git-ignored; docs/pipeline/external-art.md). This script
measures it against docs/budgets.md and changes nothing:
- every skeletal mesh: bones, triangles of LOD0, LODs, material slots, morph targets, height;
- every static mesh: triangles of LOD0; every texture: size; counts of animations and Blueprints.
Writes Saved/ArtTest/characters_audit.csv and characters_audit.md (local). Headless:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/pack_characters_audit.py" -unattended -nullrhi
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import os

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
ROOT = "/Game/Action_Male_and_Female"
OUT_DIR = os.path.join(PROJECT_DIR, "Saved", "ArtTest")
# docs/budgets.md: the trainer, all its outfit parts together.
TRAINER_TRIANGLES = (12000, 20000)
TRAINER_BONES = 75  # the UE5 mannequin's order of size ("standard UE5 skeleton")

registry = unreal.AssetRegistryHelpers.get_asset_registry()


def log(msg):
    unreal.log(f"[PT] {msg}")


def assets_of(class_name):
    found = registry.get_assets_by_path(ROOT, recursive=True)
    return sorted((data for data in found if str(data.asset_class_path.asset_name) == class_name), key=lambda data: str(data.package_name))


def describe(mesh):
    text = unreal.PTPlaceholderImportLibrary.describe_skeletal_mesh(mesh)
    return dict(line.split("=", 1) for line in text.splitlines() if "=" in line)


def main():
    if not unreal.EditorAssetLibrary.does_directory_exist(ROOT):
        unreal.log_error(f"[PT] {ROOT} not found: copy the pack from docs/maps first")
        log("RESULT: FAILED")
        return
    rows = ["kind,asset,bones,triangles_lod0,lods,slots,morphs,height_cm,size"]
    lines = ["# Character pack audit (local)", "", f"Root: `{ROOT}`. Budget (docs/budgets.md): a trainer with all its parts "
             f"{TRAINER_TRIANGLES[0]:,} to {TRAINER_TRIANGLES[1]:,} triangles, the standard skeleton.", "",
             "| Skeletal mesh | Bones | Triangles LOD0 | LODs | Slots | Morphs | Height |", "|---|---|---|---|---|---|---|"]
    skeletal = assets_of("SkeletalMesh")
    for data in skeletal:
        mesh = data.get_asset()
        stats = describe(mesh)
        name = str(data.package_name).replace(ROOT + "/", "")
        rows.append(f"skeletal,{name},{stats.get('bones', '')},{stats.get('tris_lod0', '')},{stats.get('lods', '')},{stats.get('material_slots', '')},"
                    f"{stats.get('morph_targets', '')},{stats.get('height_cm', '')},")
        lines.append(f"| {name} | {stats.get('bones', '?')} | {stats.get('tris_lod0', '?')} | {stats.get('lods', '?')} | {stats.get('material_slots', '?')} | "
                     f"{stats.get('morph_targets', '?')} | {stats.get('height_cm', '?')} |")
        log(f"skeletal {name}: bones {stats.get('bones', '?')}, tris {stats.get('tris_lod0', '?')}, lods {stats.get('lods', '?')}, "
            f"slots {stats.get('material_slots', '?')}, morphs {stats.get('morph_targets', '?')}, height {stats.get('height_cm', '?')}")
    static = assets_of("StaticMesh")
    for data in static:
        mesh = data.get_asset()
        rows.append(f"static,{str(data.package_name).replace(ROOT + '/', '')},,{mesh.get_num_triangles(0)},{mesh.get_num_lods()},{len(mesh.get_editor_property('static_materials'))},,,")
    sizes = {}
    textures = assets_of("Texture2D")
    for data in textures:
        texture = data.get_asset()
        size = f"{texture.blueprint_get_size_x()}x{texture.blueprint_get_size_y()}"
        sizes[size] = sizes.get(size, 0) + 1
        rows.append(f"texture,{str(data.package_name).replace(ROOT + '/', '')},,,,,,,{size}")
    blueprints = [str(data.package_name).replace(ROOT + "/", "") for cls in ("Blueprint", "AnimBlueprint", "WidgetBlueprint") for data in assets_of(cls)]
    sequences = assets_of("AnimSequence")
    skeletons = assets_of("Skeleton")
    lines += ["", f"- skeletons: {len(skeletons)}; animation sequences: {len(sequences)}; static meshes: {len(static)}",
              f"- textures: {len(textures)} ({', '.join(f'{count} x {size}' for size, count in sorted(sizes.items()))})",
              f"- Blueprints (logic of the pack; the project's rule is C++): {', '.join(blueprints)}"]
    os.makedirs(OUT_DIR, exist_ok=True)
    with open(os.path.join(OUT_DIR, "characters_audit.csv"), "w", encoding="utf-8") as out:
        out.write("\n".join(rows) + "\n")
    with open(os.path.join(OUT_DIR, "characters_audit.md"), "w", encoding="utf-8") as out:
        out.write("\n".join(lines) + "\n")
    log(f"{len(skeletal)} skeletal meshes, {len(static)} static meshes, {len(textures)} textures "
        f"({', '.join(f'{count} x {size}' for size, count in sorted(sizes.items()))}), {len(sequences)} animations, {len(skeletons)} skeletons, {len(blueprints)} Blueprints")
    log("RESULT: OK")


main()
