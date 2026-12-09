"""Places the creature computer in L_Starter without rebuilding the map (the owner, 18/10: creatures at a computer).

Removes any actor labelled like m7_starter_map.COMPUTERS and places them again, then saves the level. Idempotent.
Headless:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/place_creature_computer.py" -unattended -nullrhi
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import os
import sys

import unreal

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
os.environ["PT_STARTER_IMPORT_ONLY"] = "1"
import m7_starter_map as starter  # noqa: E402  (its module level only defines; main() is not run)

FOLDER = "Starter/Gameplay"


def main():
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not level_sub.load_level(starter.MAP):
        raise RuntimeError(f"could not open {starter.MAP}")
    labels = {entry[0] for entry in starter.COMPUTERS}
    for actor in actors_sub.get_all_level_actors():
        if actor.get_actor_label() in labels:
            actors_sub.destroy_actor(actor)
    for label, x, y, yaw in starter.COMPUTERS:
        starter.place_computer(label, x, y, yaw, FOLDER)
        unreal.log(f"[PT] placed {label} at ({x}, {y})")
    if not level_sub.save_current_level():
        raise RuntimeError("could not save the level")


try:
    main()
    unreal.log("[PT] RESULT: OK")
except Exception as error:  # noqa: BLE001
    unreal.log_error(f"[PT] {error}")
    unreal.log("[PT] RESULT: FAILED")
