"""M4: the loot window on the player controller (docs/gdd/ui.md 2.5, docs/gdd/captura.md 2).

Idempotent. Committed assets only. Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m4_loot_window_assets.py" -unattended -nullrhi
or in the editor (Output Log > Python): py "C:/games/TamerOnline/Tools/unreal/m4_loot_window_assets.py"
No input asset changes: the window uses IA_Interact and IA_SwitchTarget (docs/gdd/controles.md).

- BP_PTPlayerController.LootWindowWidgetClass = UPTLootWindowWidget (the window is built in code).
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

CONTROLLER_BP = "/Game/TamerOnline/Core/BP_PTPlayerController"
LOOT_WIDGET = "/Script/PTUI.PTLootWindowWidget"

eal = unreal.EditorAssetLibrary


def main():
    bp = eal.load_asset(CONTROLLER_BP) if eal.does_asset_exist(CONTROLLER_BP) else None
    widget = unreal.load_class(None, LOOT_WIDGET)
    if bp is None or widget is None:
        unreal.log_error("[PT] BP_PTPlayerController or UPTLootWindowWidget not found: build the C++ first")
        unreal.log("[PT] RESULT: FAILED")
        return
    cdo = unreal.get_default_object(bp.generated_class())
    cdo.set_editor_property("loot_window_widget_class", widget)
    eal.save_asset(CONTROLLER_BP, only_if_is_dirty=False)
    unreal.log("[PT] BP_PTPlayerController.LootWindowWidgetClass = PTLootWindowWidget")
    unreal.log("[PT] RESULT: OK")


main()
