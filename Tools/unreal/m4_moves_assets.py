"""M4: the moves panel on the player controller (docs/gdd/golpes.md).

Idempotent. Committed assets only. Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m4_moves_assets.py" -unattended -nullrhi
or in the editor (Output Log > Python): py "C:/games/TamerOnline/Tools/unreal/m4_moves_assets.py"
Run m1_create_input_assets.py and m1c13_touch_controls.py first (IA_Moves on the three devices).

- BP_PTPlayerController.MovesWidgetClass = UPTMovesWidget (the panel is built in code).
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

CONTROLLER_BP = "/Game/TamerOnline/Core/BP_PTPlayerController"
MOVES_WIDGET = "/Script/PTUI.PTMovesWidget"

eal = unreal.EditorAssetLibrary


def main():
    bp = eal.load_asset(CONTROLLER_BP) if eal.does_asset_exist(CONTROLLER_BP) else None
    widget = unreal.load_class(None, MOVES_WIDGET)
    if bp is None or widget is None:
        unreal.log_error("[PT] BP_PTPlayerController or UPTMovesWidget not found: build the C++ first")
        unreal.log("[PT] RESULT: FAILED")
        return
    cdo = unreal.get_default_object(bp.generated_class())
    cdo.set_editor_property("moves_widget_class", widget)
    eal.save_asset(CONTROLLER_BP, only_if_is_dirty=False)
    unreal.log("[PT] BP_PTPlayerController.MovesWidgetClass = PTMovesWidget")
    unreal.log("[PT] RESULT: OK")


main()
