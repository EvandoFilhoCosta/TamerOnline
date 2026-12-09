"""L_Starter seen from the gameplay camera, to check the map script's result with eyes (2026-10-18).

Needs a real editor window (it renders): run with the editor closed, and don't touch the mouse while it works:
  UnrealEditor.exe "C:/games/TamerOnline/TamerOnline.uproject" -ExecCmds="py C:/games/TamerOnline/Tools/unreal/m7_starter_shots.py" -unattended -nosplash
It quits the editor by itself and saves nothing. The pictures go to Saved/Screenshots/TamerOnline_Local/starter_*.png (local).
The game hides a building's roof while the player is inside it; the editor does not run that, so the "inside" views
hide the roofs for the picture. The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import math
import os

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
MAP = "/Game/TamerOnline/Maps/L_Starter"
OUT_DIR = os.path.join(PROJECT_DIR, "Saved", "Screenshots", "TamerOnline_Local")
# The gameplay camera (APTTrainerCharacter defaults): fixed pitch and yaw, the default arm, the field of view.
CAMERA_PITCH, CAMERA_YAW, ARM_LENGTH, FIELD_OF_VIEW = -52.0, 0.0, 1600.0, 50.0
RES = (1920, 1080)
WARMUP_FRAMES, SETTLE_FRAMES, SHOT_TIMEOUT_FRAMES = 150, 40, 600
# file, what the camera looks at (x, y) or None for the village from above, roofs shown
VIEWS = (
    ("starter_1_vila_de_cima.png", None, True),
    ("starter_2_frente_do_laboratorio.png", (0.0, -560.0), True),
    ("starter_3_dentro_do_laboratorio.png", (0.0, -1020.0), False),
    ("starter_4_dentro_da_casa.png", (-950.0, -1000.0), False),
)

actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
state = {"frames": 0, "phase": "warmup", "index": -1, "wait": 0, "made": [], "failed": [], "camera": None, "handle": None}


def log(msg):
    unreal.log(f"[PT] {msg}")


def roofs():
    return [actor for actor in actors_sub.get_all_level_actors() if isinstance(actor, unreal.PTRoofActor)]


def start(view):
    name, target, roofs_shown = view
    for roof in roofs():
        roof.set_is_temporarily_hidden_in_editor(not roofs_shown)
    if state["camera"] is not None:
        actors_sub.destroy_actor(state["camera"])
    if target is None:
        location, rotation = unreal.Vector(0.0, 0.0, 4300.0), unreal.Rotator(0.0, -89.9, 0.0)
    else:
        pitch, yaw = math.radians(CAMERA_PITCH), math.radians(CAMERA_YAW)
        forward = (math.cos(pitch) * math.cos(yaw), math.cos(pitch) * math.sin(yaw), math.sin(pitch))
        location = unreal.Vector(target[0] - forward[0] * ARM_LENGTH, target[1] - forward[1] * ARM_LENGTH, 90.0 - forward[2] * ARM_LENGTH)
        rotation = unreal.Rotator(0.0, CAMERA_PITCH, CAMERA_YAW)  # (roll, pitch, yaw)
    camera = actors_sub.spawn_actor_from_class(unreal.CameraActor, location, rotation)
    camera.camera_component.set_editor_property("field_of_view", FIELD_OF_VIEW)
    camera.camera_component.set_editor_property("constrain_aspect_ratio", False)
    state["camera"] = camera
    state["wait"] = SETTLE_FRAMES
    state["phase"] = "settle"


def finish():
    if state["camera"] is not None:
        actors_sub.destroy_actor(state["camera"])
    unreal.unregister_slate_post_tick_callback(state["handle"])
    for path in state["failed"]:
        unreal.log_error(f"[PT] not written: {path}")
    log(f"screenshots: {len(state['made'])} made, {len(state['failed'])} failed")
    log(f"RESULT: {'OK' if state['made'] and not state['failed'] else 'FAILED'}")
    unreal.SystemLibrary.quit_editor()


def tick(delta):
    state["frames"] += 1
    if state["phase"] == "warmup":
        if state["frames"] == 30:
            unreal.PTEditorLevelLibrary.finish_compilation()
        if state["frames"] < WARMUP_FRAMES:
            return
        state["phase"] = "next"
    if state["phase"] == "next":
        state["index"] += 1
        if state["index"] >= len(VIEWS):
            finish()
            return
        start(VIEWS[state["index"]])
        return
    path = os.path.join(OUT_DIR, VIEWS[state["index"]][0])
    state["wait"] -= 1
    if state["phase"] == "settle":
        if state["wait"] <= 0:
            os.makedirs(OUT_DIR, exist_ok=True)
            if os.path.exists(path):
                os.remove(path)
            unreal.AutomationLibrary.take_high_res_screenshot(RES[0], RES[1], path, state["camera"], False, False, unreal.ComparisonTolerance.LOW, "", 0.0, True)
            state["wait"] = SHOT_TIMEOUT_FRAMES
            state["phase"] = "shot"
        return
    if state["phase"] == "shot":
        if os.path.exists(path) and os.path.getsize(path) > 0:
            state["made"].append(path)
            log(f"shot {os.path.relpath(path, PROJECT_DIR)}")
            state["wait"] = 10
            state["phase"] = "after"
        elif state["wait"] <= 0:
            state["failed"].append(path)
            state["phase"] = "next"
        return
    if state["phase"] == "after" and state["wait"] <= 0:
        state["phase"] = "next"


def main():
    if not unreal.EditorAssetLibrary.does_asset_exist(MAP) or not level_sub.load_level(MAP):
        unreal.log_error(f"[PT] {MAP} not found: run m7_starter_map.py first")
        log("RESULT: FAILED")
        unreal.SystemLibrary.quit_editor()
        return
    state["handle"] = unreal.register_slate_post_tick_callback(tick)
    log(f"{len(VIEWS)} screenshots queued")


main()
