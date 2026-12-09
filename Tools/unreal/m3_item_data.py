"""M3 item data: DA_PT_ItemCatalog from Tools/unreal/data/items.csv (ADR-021, docs/gdd/itens.md).

Idempotent. Committed assets only. Edit the CSV, never the asset. Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m3_item_data.py" -unattended -nullrhi
or in the editor (Output Log > Python): py "C:/games/TamerOnline/Tools/unreal/m3_item_data.py"

items.csv: item_id (stable forever, never reused), key (the name is "Item.<key>" in
Content/Localization/StringTables/PTItems.csv), category, max_stack (1 = unique instances), value, rarity, binding,
backpack_slots (BACKPACK only: 7 or 20), retired (1 = kept out of the catalog; the id stays taken), use (NONE,
RESTORE_HEALTH, RESTORE_MANA: what using it on the active creature does), use_amount and ball_multiplier (BALL only:
the capture chance factor).
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import csv
import os

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
ITEMS_CSV = os.path.join(PROJECT_DIR, "Tools", "unreal", "data", "items.csv")
NAMES_CSV = os.path.join(PROJECT_DIR, "Content", "Localization", "StringTables", "PTItems.csv")
ITEM_DIR = "/Game/TamerOnline/Data/Items"
CATALOG = f"{ITEM_DIR}/DA_PT_ItemCatalog"  # = UPTItemSettings::Catalog

eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def enum_value(enum, name, row):
    value = getattr(enum, name, None)
    if value is None:
        raise StageFailed(f"items.csv item {row['item_id']}: {name} is not a {enum.__name__}")
    return value


def read_items():
    with open(NAMES_CSV, encoding="utf-8", newline="") as names_file:
        names = {row["Key"] for row in csv.DictReader(names_file)}
    items, ids, keys = [], set(), set()
    with open(ITEMS_CSV, encoding="utf-8", newline="") as items_file:
        for row in csv.DictReader(items_file):
            item_id, key = int(row["item_id"]), row["key"]
            if item_id <= 0 or item_id in ids or key in keys:
                raise StageFailed(f"items.csv: id {item_id} / key {key} must be above 0 and unique")
            ids.add(item_id)
            keys.add(key)
            if row["retired"] == "1":
                continue
            if f"Item.{key}" not in names:
                raise StageFailed(f"PTItems.csv has no name for Item.{key}")
            slots, stack = int(row["backpack_slots"]), int(row["max_stack"])
            backpack = row["category"] == "BACKPACK"
            if stack < 1 or (backpack and (slots <= 0 or stack != 1)) or (not backpack and slots != 0):
                raise StageFailed(f"items.csv item {item_id}: max_stack at least 1; a backpack has slots and max_stack 1")
            item = unreal.PTItemDefinition()
            item.set_editor_property("item_id", item_id)
            item.set_editor_property("key", key)
            item.set_editor_property("category", enum_value(unreal.PTItemCategory, row["category"], row))
            item.set_editor_property("max_stack", stack)
            item.set_editor_property("value", int(row["value"]))
            item.set_editor_property("rarity", enum_value(unreal.PTItemRarity, row["rarity"], row))
            item.set_editor_property("binding", enum_value(unreal.PTBinding, row["binding"], row))
            item.set_editor_property("backpack_slots", slots)
            # M4: what using it on the active creature does (NONE, RESTORE_HEALTH, RESTORE_MANA) and how much; REVIVE
            # brings back the team's first fainted creature with use_amount percent of its health.
            item.set_editor_property("use", enum_value(unreal.PTItemUse, row["use"], row))
            item.set_editor_property("use_amount", float(row["use_amount"]))
            # M4 capture: a ball's chance factor (Vol. 2 ch. 11.2); only balls have one.
            ball = float(row["ball_multiplier"])
            if (row["category"] == "BALL") != (ball > 0):
                raise StageFailed(f"items.csv item {item_id}: a BALL has a ball_multiplier above 0, nothing else has one")
            item.set_editor_property("ball_multiplier", ball)
            items.append(item)
    return items


def main():
    result = "OK"
    try:
        items = read_items()
        eal.make_directory(ITEM_DIR)
        catalog = eal.load_asset(CATALOG) if eal.does_asset_exist(CATALOG) else None
        if catalog is None:
            factory = unreal.DataAssetFactory()
            factory.set_editor_property("data_asset_class", unreal.PTItemCatalog)
            catalog = asset_tools.create_asset("DA_PT_ItemCatalog", ITEM_DIR, unreal.PTItemCatalog, factory)
            if catalog is None:
                raise StageFailed(f"could not create {CATALOG}")
            log(f"created {CATALOG}")
        catalog.set_editor_property("items", items)
        eal.save_asset(CATALOG, only_if_is_dirty=False)
        log(f"{CATALOG}: {len(items)} items ({', '.join(str(item.get_editor_property('key')) for item in items)})")
    except StageFailed as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
