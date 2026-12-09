"""M2 S8 assets: the creature emote set and the emote wheel on the player controller (docs/gdd/emotes.md).

Idempotent. Committed assets only. Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m2s8_emote_assets.py" -unattended -nullrhi
or in the editor (Output Log > Python): py "C:/games/TamerOnline/Tools/unreal/m2s8_emote_assets.py"

- DA_PT_Emotes_Creature (UPTEmoteSet): clip emotes, an id and a duration each. The clip is the creature's own, found by
  id in its archetype (UPTCreatureArchetype::Emotes); the placeholder clips are local only
  (m2s3_import_placeholders.py). The order is the wheel's order and the index the RPC sends: only add at the end.
- BP_Creature_Base.Emote.EmoteSet = that set.
- BP_PTPlayerController.EmoteWheelWidgetClass = UPTEmoteWheelWidget (the wheel is built in code).
Names: the PTUI String Table, "Emote.<Id>" (PTUIModule.cpp).
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

EMOTE_DIR = "/Game/TamerOnline/Emotes"
CREATURE_SET = f"{EMOTE_DIR}/DA_PT_Emotes_Creature"
# (id, seconds): the seconds match the placeholder clips of m2s3_import_placeholders.py (PROVISIONAL).
CREATURE_EMOTES = (("Wave", 2.0), ("Happy", 0.8), ("Sit", 3.5), ("Hop", 1.2), ("TailWag", 2.0), ("Shake", 1.5))
CREATURE_BP = "/Game/TamerOnline/Core/BP_Creature_Base"
CONTROLLER_BP = "/Game/TamerOnline/Core/BP_PTPlayerController"
EMOTE_WHEEL_WIDGET = "/Script/PTUI.PTEmoteWheelWidget"

eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def load(path):
    return eal.load_asset(path) if eal.does_asset_exist(path) else None


def build_creature_set():
    emote_set = load(CREATURE_SET)
    if emote_set is None:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.PTEmoteSet)
        emote_set = asset_tools.create_asset("DA_PT_Emotes_Creature", EMOTE_DIR, unreal.PTEmoteSet, factory)
        if emote_set is None:
            raise StageFailed(f"could not create {CREATURE_SET}")
        log(f"created {CREATURE_SET}")
    emotes = []
    for emote_id, seconds in CREATURE_EMOTES:
        emote = unreal.PTEmoteDefinition()
        emote.set_editor_property("id", emote_id)
        emote.set_editor_property("clip_seconds", seconds)
        emotes.append(emote)
    emote_set.set_editor_property("emotes", emotes)
    eal.save_asset(CREATURE_SET, only_if_is_dirty=False)
    log(f"DA_PT_Emotes_Creature: {', '.join(f'[{i}] {e[0]} {e[1]}s' for i, e in enumerate(CREATURE_EMOTES))}")
    return emote_set


def wire_creature(emote_set):
    bp = load(CREATURE_BP)
    if bp is None:
        raise StageFailed(f"{CREATURE_BP} not found")
    cdo = unreal.get_default_object(bp.generated_class())
    emote = cdo.get_editor_property("emote")
    if emote is None:
        raise StageFailed("BP_Creature_Base has no Emote component: build the C++ first")
    emote.set_editor_property("emote_set", emote_set)
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    eal.save_asset(CREATURE_BP, only_if_is_dirty=False)
    log(f"BP_Creature_Base.Emote.EmoteSet = {emote_set.get_name()}")


def wire_wheel():
    bp = load(CONTROLLER_BP)
    widget = unreal.load_class(None, EMOTE_WHEEL_WIDGET)
    if bp is None or widget is None:
        raise StageFailed("BP_PTPlayerController or UPTEmoteWheelWidget not found: build the C++ first")
    cdo = unreal.get_default_object(bp.generated_class())
    cdo.set_editor_property("emote_wheel_widget_class", widget)
    eal.save_asset(CONTROLLER_BP, only_if_is_dirty=False)
    log("BP_PTPlayerController.EmoteWheelWidgetClass = PTEmoteWheelWidget")


def main():
    result = "OK"
    try:
        wire_creature(build_creature_set())
        wire_wheel()
    except StageFailed as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
