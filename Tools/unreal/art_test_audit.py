"""The stylized art test (2026-10-05): audits the local art packs copied under Content (LOCAL ONLY, git-ignored).

Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/art_test_audit.py" -unattended -nullrhi

For every pack root in PACK_ROOTS that exists on this machine:
- turns Nanite off on every static mesh (ADR-001) and saves it;
- lists every static mesh (triangles of LOD0, LOD count, material slots) and every texture (size);
- lists material instances with a texture parameter that has no texture (a broken reference).
Writes Saved/ArtTest/audit.md and audit.csv. Changes nothing but the Nanite flag.
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import os

import unreal

PACK_ROOTS = ("/Game/Wildlands", "/Game/Beach_Environment", "/Game/StylizedNatureMegaKit", "/Game/SoStylized")
PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
OUT_DIR = os.path.join(PROJECT_DIR, "Saved", "ArtTest")

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
registry = unreal.AssetRegistryHelpers.get_asset_registry()


def log(msg):
    unreal.log(f"[PT] {msg}")


def assets_of(root, class_name):
    return [a for a in registry.get_assets_by_path(root, recursive=True) if str(a.asset_class_path.asset_name) == class_name]


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    lines = ["# Stylized art test: audit of the local packs", "", "LOCAL ONLY (purchased or third-party packs, git-ignored)."]
    rows = ["pack,kind,asset,triangles_lod0,lods,slots,size"]
    for root in PACK_ROOTS:
        if not eal.does_directory_exist(root):
            log(f"{root}: not on this machine, skipped")
            continue
        meshes = assets_of(root, "StaticMesh")
        nanite_off, tris_all = 0, []
        for data in meshes:
            mesh = data.get_asset()
            # The property, not UStaticMeshEditorSubsystem: editor subsystems don't exist in a commandlet.
            settings = mesh.get_editor_property("nanite_settings")
            if settings.get_editor_property("enabled"):
                settings.set_editor_property("enabled", False)
                mesh.set_editor_property("nanite_settings", settings)
                eal.save_loaded_asset(mesh, only_if_is_dirty=False)
                nanite_off += 1
            tris = mesh.get_num_triangles(0)
            tris_all.append((tris, str(data.asset_name)))
            rows.append(f"{root},mesh,{data.package_name},{tris},{mesh.get_num_lods()},{len(mesh.get_editor_property('static_materials'))},")
        textures = assets_of(root, "Texture2D")
        sizes = {}
        for data in textures:
            texture = data.get_asset()
            size = f"{texture.blueprint_get_size_x()}x{texture.blueprint_get_size_y()}"
            sizes[size] = sizes.get(size, 0) + 1
            rows.append(f"{root},texture,{data.package_name},,,,{size}")
        broken = []
        instances = assets_of(root, "MaterialInstanceConstant")
        for data in instances:
            instance = data.get_asset()
            for name in mel.get_texture_parameter_names(instance):
                if mel.get_material_instance_texture_parameter_value(instance, name) is None:
                    broken.append(f"{data.package_name}: {name}")
        tris_all.sort(reverse=True)
        over = [t for t in tris_all if t[0] > 2500]
        lines += ["", f"## {root}",
                  f"- static meshes: {len(meshes)} (Nanite turned off on {nanite_off}); heaviest: "
                  + ", ".join(f"{name} {tris}" for tris, name in tris_all[:6]),
                  f"- meshes above 2,500 triangles (the tree budget of mundo.md): {len(over)}",
                  f"- textures: {len(textures)} ({', '.join(f'{count} x {size}' for size, count in sorted(sizes.items()))})",
                  f"- material instances: {len(instances)}; with a texture parameter left empty: {len(broken)}"]
        lines += [f"  - {entry}" for entry in broken[:40]]
        log(f"{root}: {len(meshes)} meshes (Nanite off on {nanite_off}), {len(textures)} textures, {len(instances)} instances, "
            f"{len(broken)} empty texture parameters, {len(over)} meshes above 2,500 triangles")
    with open(os.path.join(OUT_DIR, "audit.md"), "w", encoding="utf-8") as out:
        out.write("\n".join(lines) + "\n")
    with open(os.path.join(OUT_DIR, "audit.csv"), "w", encoding="utf-8") as out:
        out.write("\n".join(rows) + "\n")
    log(f"report: {OUT_DIR}/audit.md")
    log("RESULT: OK")


main()
