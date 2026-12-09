"""The user's block 7 (2026-10-02): the party bar on the player controller.

Idempotent. Committed assets only. Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m2b7_party_assets.py" -unattended -nullrhi
or in the editor (Output Log > Python): py "C:/games/TamerOnline/Tools/unreal/m2b7_party_assets.py"

- BP_PTPlayerController.PartyBarWidgetClass = UPTPartyBarWidget (the bar is built in code, equipe.md).
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

CONTROLLER_BP = "/Game/TamerOnline/Core/BP_PTPlayerController"
PARTY_BAR_WIDGET = "/Script/PTUI.PTPartyBarWidget"

eal = unreal.EditorAssetLibrary


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def wire_party_bar():
    bp = eal.load_asset(CONTROLLER_BP)
    widget = unreal.load_class(None, PARTY_BAR_WIDGET)
    if bp is None or widget is None:
        raise StageFailed("BP_PTPlayerController or UPTPartyBarWidget not found: build the C++ first")
    cdo = unreal.get_default_object(bp.generated_class())
    cdo.set_editor_property("party_bar_widget_class", widget)
    eal.save_asset(CONTROLLER_BP, only_if_is_dirty=False)
    log("BP_PTPlayerController.PartyBarWidgetClass = PTPartyBarWidget")


def main():
    result = "OK"
    try:
        wire_party_bar()
    except StageFailed as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
