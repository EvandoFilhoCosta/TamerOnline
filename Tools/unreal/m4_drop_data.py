"""M4 drop data: DA_PT_DropCatalog from Tools/unreal/data/drops.csv (Vol. 2 ch. 10.3, docs/gdd/itens.md).

Idempotent. Committed assets only. Edit the CSV, never the asset. Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m4_drop_data.py" -unattended -nullrhi
or in the editor (Output Log > Python): py "C:/games/TamerOnline/Tools/unreal/m4_drop_data.py"
Run m3_item_data.py first (the items).

drops.csv: species_id (species.csv), item_id (items.csv; 0 = money, min..max is the amount), chance (0-1), min, max,
condition (ALWAYS; LEADER: only a Leader or stronger drops it, on top of the common rows; MINIBOSS: only a mini-boss
or a Shadow captain, on top of both).
It also logs the expected value of one defeat per species (the book's rule: know the money per hunt before playing).
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import csv
import os

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
DATA_DIR = os.path.join(PROJECT_DIR, "Tools", "unreal", "data")
ITEM_DIR = "/Game/TamerOnline/Data/Items"
CATALOG = f"{ITEM_DIR}/DA_PT_DropCatalog"  # = UPTItemSettings::DropCatalog

eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def read(name):
    with open(os.path.join(DATA_DIR, name), encoding="utf-8", newline="") as source:
        return list(csv.DictReader(source))


def main():
    result = "OK"
    try:
        items = {int(row["item_id"]): row for row in read("items.csv") if row["retired"] != "1"}
        species = {int(row["species_id"]): row["key"] for row in read("species.csv")}
        entries, value = [], {}
        for line, row in enumerate(read("drops.csv"), start=2):
            species_id, item_id = int(row["species_id"]), int(row["item_id"])
            chance, low, high = float(row["chance"]), int(row["min"]), int(row["max"])
            if species_id not in species or (item_id != 0 and item_id not in items):
                raise StageFailed(f"drops.csv line {line}: unknown species {species_id} or item {item_id}")
            if not 0.0 <= chance <= 1.0 or low < 1 or high < low or row["condition"] not in ("ALWAYS", "LEADER", "MINIBOSS"):
                raise StageFailed(f"drops.csv line {line}: chance 0-1, 1 <= min <= max, condition ALWAYS, LEADER or MINIBOSS")
            entry = unreal.PTDropEntry()
            entry.set_editor_property("species_id", species_id)
            entry.set_editor_property("item_id", item_id)
            entry.set_editor_property("chance", chance)
            entry.set_editor_property("min", low)
            entry.set_editor_property("max", high)
            entry.set_editor_property("leader_only", row["condition"] == "LEADER")
            entry.set_editor_property("mini_boss_only", row["condition"] == "MINIBOSS")
            entries.append(entry)
            if row["condition"] == "ALWAYS":
                each = 1 if item_id == 0 else int(items[item_id]["value"])
                value[species_id] = value.get(species_id, 0.0) + chance * (low + high) / 2.0 * each
        eal.make_directory(ITEM_DIR)
        catalog = eal.load_asset(CATALOG) if eal.does_asset_exist(CATALOG) else None
        if catalog is None:
            factory = unreal.DataAssetFactory()
            factory.set_editor_property("data_asset_class", unreal.PTDropCatalog)
            catalog = asset_tools.create_asset("DA_PT_DropCatalog", ITEM_DIR, unreal.PTDropCatalog, factory)
            if catalog is None:
                raise StageFailed(f"could not create {CATALOG}")
        catalog.set_editor_property("entries", entries)
        eal.save_asset(CATALOG, only_if_is_dirty=False)
        log(f"{CATALOG}: {len(entries)} entries")
        for species_id in sorted(value):
            log(f"expected value of one normal {species[species_id]}: {value[species_id]:.1f} money (items at their base value)")
    except StageFailed as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
