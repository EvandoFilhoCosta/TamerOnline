"""M6: the conversations of the game, from Tools/unreal/data/dialogues.csv (docs/gdd/dialogo.md).

Writes /Game/TamerOnline/Data/Dialogue/DA_PT_Dialogues (UPTDialogueSet): one node per CSV row, with its one to four answers.
The texts are String Table entries (Content/Localization/StringTables/PTDialogue.csv; the speakers' names are PTWorld
entries). Edit the CSV and run this again; never edit the asset. The data is checked by PT.Gameplay.Dialogue.Data.

Idempotent. Headless:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m6_dialogue_data.py" -unattended -nullrhi
"""
import csv
import os

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
CSV_PATH = os.path.join(PROJECT_DIR, "Tools", "unreal", "data", "dialogues.csv")
ASSET_DIR = "/Game/TamerOnline/Data/Dialogue"
ASSET = f"{ASSET_DIR}/DA_PT_Dialogues"
MAX_OPTIONS = 4

eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[PT] {msg}")


def main():
    with open(CSV_PATH, encoding="utf-8", newline="") as source:
        rows = list(csv.DictReader(source))
    nodes = []
    problems = []
    for line, row in enumerate(rows, start=2):
        node = unreal.PTDialogueNode()
        node.set_editor_property("dialogue_id", row["dialogue_id"].strip())
        node.set_editor_property("node_id", row["node_id"].strip())
        if row["speaker_key"].strip():
            node.set_editor_property("speaker_key", row["speaker_key"].strip())
        node.set_editor_property("text_key", row["text_key"].strip())
        options = []
        for index in range(1, MAX_OPTIONS + 1):
            text = row.get(f"o{index}_text", "").strip()
            if not text:
                continue
            option = unreal.PTDialogueOption()
            option.set_editor_property("text_key", text)
            if row.get(f"o{index}_next", "").strip():
                option.set_editor_property("next_node", row[f"o{index}_next"].strip())
            if row.get(f"o{index}_action", "").strip():
                option.set_editor_property("action", row[f"o{index}_action"].strip())
            options.append(option)
        if not options:
            problems.append(f"line {line}: {row['dialogue_id']}/{row['node_id']} has no answer")
        node.set_editor_property("options", options)
        nodes.append(node)
    if problems:
        for problem in problems:
            unreal.log_error(f"[PT] {problem}")
        log("RESULT: FAILED")
        return
    eal.make_directory(ASSET_DIR)
    dialogues = eal.load_asset(ASSET) if eal.does_asset_exist(ASSET) else None
    if dialogues is None:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.PTDialogueSet)
        dialogues = asset_tools.create_asset("DA_PT_Dialogues", ASSET_DIR, unreal.PTDialogueSet, factory)
    dialogues.set_editor_property("nodes", nodes)
    eal.save_asset(ASSET, only_if_is_dirty=False)
    names = sorted({str(node.get_editor_property("dialogue_id")) for node in nodes})
    log(f"{ASSET}: {len(nodes)} nodes in {len(names)} conversations ({', '.join(names)})")
    log("RESULT: OK")


main()
