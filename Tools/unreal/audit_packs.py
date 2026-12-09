"""Read-only audit of the bought art packs: what each one holds and what it would cost (rule 7, docs/budgets.md).

Headless use:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/audit_packs.py" -unattended -nullrhi

Reads only the asset registry tags (nothing is loaded, nothing is saved), so it is quick even on the 16 GB Fab
folder. Writes Saved/Reports/packs-audit.md. PT_PACKS=Fab,OldWest limits the roots. The last log line is
[PT] RESULT: OK or [PT] RESULT: FAILED.
"""
import os
import traceback

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
REPORT = os.path.join(PROJECT_DIR, "Saved", "Reports", "packs-audit.md")
PACKS = ("Fab", "Kobo_Nature", "OldWest", "HouseOfChangwon", "Singapore_Canal", "JustBStudios", "SciFi_Props",
         "Clinic", "Celebrations_All_In_One", "SoStylized", "Wildlands", "Beach_Environment", "StylizedNatureMegaKit")
# docs/budgets.md: a prop is 0.5-5 k triangles, a house 5-15 k; anything above this is worth a look before use.
HEAVY_TRIANGLES = 30000
HEAVY_TEXTURE = 4096
LISTED = 12  # heaviest meshes listed per pack


def log(message):
    unreal.log(f"[PT] {message}")


def tag(asset, key):
    try:
        value = asset.get_tag_value(key)
        return str(value) if value is not None else ""
    except Exception:
        return ""


def as_int(text):
    try:
        return int(float(str(text).replace(",", "")))
    except ValueError:
        return 0


def group_of(asset, root):
    """The pack's first folder under its root (Fab holds many small packs), or the root itself."""
    rest = str(asset.package_path)[len(f"/Game/{root}"):].strip("/")
    return f"{root}/{rest.split('/')[0]}" if root == "Fab" and rest else root


def audit_root(registry, root, lines):
    assets = registry.get_assets_by_path(f"/Game/{root}", recursive=True)
    if not assets:
        lines.append(f"## {root}\n\nNot found (folder missing or not scanned).\n")
        return
    groups = {}
    for asset in assets:
        g = groups.setdefault(group_of(asset, root), {"meshes": [], "textures": [], "counts": {}})
        cls = str(asset.asset_class_path.asset_name)
        g["counts"][cls] = g["counts"].get(cls, 0) + 1
        if cls == "StaticMesh":
            nanite = tag(asset, "NaniteEnabled") or tag(asset, "bNaniteEnabled") or "?"
            g["meshes"].append((as_int(tag(asset, "Triangles")), str(asset.asset_name), nanite,
                                tag(asset, "LODs") or "?"))
        elif cls == "Texture2D":
            g["textures"].append((tag(asset, "Dimensions"), str(asset.asset_name)))
    for name in sorted(groups):
        g = groups[name]
        meshes = sorted(g["meshes"], reverse=True)
        nanite_on = sum(1 for m in meshes if m[2].lower() in ("true", "1", "yes"))
        heavy = sum(1 for m in meshes if m[0] > HEAVY_TRIANGLES)
        big_tex = [t for t in g["textures"] if any(as_int(p) >= HEAVY_TEXTURE for p in t[0].split("x"))]
        counts = ", ".join(f"{k} {v}" for k, v in sorted(g["counts"].items(), key=lambda kv: -kv[1])[:8])
        lines.append(f"## {name}\n")
        lines.append(f"- Assets: {counts}")
        lines.append(f"- Static meshes: {len(meshes)}; Nanite on: {nanite_on}; above {HEAVY_TRIANGLES} triangles: {heavy}")
        lines.append(f"- Textures: {len(g['textures'])}; {HEAVY_TEXTURE} or more: {len(big_tex)}")
        if meshes:
            lines.append("\n| Mesh | Triangles | Nanite | LODs |\n|---|---:|---|---|")
            for tris, mesh, nanite, lods in meshes[:LISTED]:
                lines.append(f"| {mesh} | {tris} | {nanite} | {lods} |")
        lines.append("")


def main():
    roots = [r for r in (os.environ.get("PT_PACKS") or ",".join(PACKS)).split(",") if r]
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    registry.scan_paths_synchronous([f"/Game/{r}" for r in roots], True)
    lines = ["# Art packs audit", "", "Read from the asset registry (nothing loaded or saved). Budgets: docs/budgets.md.", ""]
    for root in roots:
        try:
            audit_root(registry, root, lines)
        except Exception:
            lines.append(f"## {root}\n\nFailed: {traceback.format_exc()}\n")
    os.makedirs(os.path.dirname(REPORT), exist_ok=True)
    with open(REPORT, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))
    log(f"wrote {REPORT}")


try:
    main()
    log("RESULT: OK")
except Exception:
    unreal.log_error(traceback.format_exc())
    log("RESULT: FAILED")
