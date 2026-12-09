"""Read-only source gates; these do not certify runtime UI or replication."""
import csv
import json
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]


def audit(root=ROOT):
    problems = []
    screens = []
    index = (root / "docs/UI/INDEX.md").read_text(encoding="utf-8-sig")
    for line in index.splitlines():
        cells = [cell.strip() for cell in line.split("|")]
        if len(cells) >= 6 and cells[2].endswith(".dc.html"):
            screen = root / "docs/UI" / cells[4] / cells[2]
            screens.append(screen)
            if not screen.is_file():
                problems.append(f"Missing indexed screen: {screen.relative_to(root)}")
    if not screens:
        problems.append("UI index has no screen rows")
    source = root / "docs/maps/sprits/creature"
    if not source.is_dir():
        problems.append("Missing local sprite directory")
    config = (root / "Config/DefaultGame.ini").read_text(encoding="utf-8-sig")
    icons_line = next((line for line in config.splitlines() if line.startswith("TypeIcons=")), "")
    icons = dict(re.findall(r'TagName="Type\.([^"]+)"\), "([^"]+)"', icons_line))
    species_report = []
    with (root / "Tools/unreal/data/species.csv").open(encoding="utf-8-sig", newline="") as stream:
        species = list(csv.DictReader(stream))
    seen = set()
    for row in species:
        species_id = int(row["species_id"])
        if species_id in seen:
            problems.append(f"Duplicate species id: {species_id}")
        seen.add(species_id)
        picture = next((source / "other" / folder / f"{species_id}.png"
                        for folder in ("official-artwork", "home")
                        if (source / "other" / folder / f"{species_id}.png").is_file()), None)
        fallback_path = icons.get(row["type1"], "")
        fallback = root / "Content" / (fallback_path.removeprefix("/Game/").split(".")[0] + ".uasset")
        # Require the committed generic icon even when this machine has local art.
        if not fallback_path or not fallback.is_file():
            problems.append(f"Species {species_id}: missing generic type icon")
        local_root = root / "Content/_LocalPlaceholder/Sprites"
        imported = all((local_root / f"T_PT_{kind}_{species_id:04d}.uasset").is_file()
                       for kind in ("Icon", "Portrait"))
        species_report.append({"id": species_id, "source": picture is not None,
                               "local_assets": imported, "generic_asset": bool(fallback_path) and fallback.is_file()})
    tracked = subprocess.run(["git", "-C", str(root), "ls-files", "--", "docs/maps/sprits",
                              "Content/_LocalPlaceholder", "Content/Action_Male_and_Female"],
                             capture_output=True, text=True, check=True).stdout.splitlines()
    if tracked:
        problems.append(f"Local-only art is tracked: {len(tracked)} files")
    return {"scope": "source files only; not runtime rendering", "indexed_screens": len(screens),
            "species": species_report, "tracked_local_art": len(tracked), "problems": problems}


if __name__ == "__main__":
    result = audit()
    print(json.dumps(result, ensure_ascii=False, indent=2))
    sys.exit(bool(result["problems"]))
