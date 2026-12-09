"""The stylized art test (2026-10-05): screenshots of L_ArtTest_Stylized at the gameplay camera, PC Low and Epic.

Needs a real editor window (it renders): run with the editor closed, and don't touch the mouse while it works:
  UnrealEditor.exe "C:/games/TamerOnline/TamerOnline.uproject" -ExecCmds="py C:/games/TamerOnline/Tools/unreal/art_test_shots.py" -unattended -nosplash
(-ExecutePythonScript closes the editor as soon as the script returns, before any frame is drawn.)
It quits the editor by itself and saves nothing in the project (the actors it places are never saved).

Two sets (docs/pipeline/external-art.md):
1. Scenery with the trainer, NO placeholder creature: docs/media/screenshots/<SHOT_DATE>/<view>_<preset>.png (committed).
2. With the local placeholder creatures: Saved/Screenshots/TamerOnline_Local/ (git-ignored; never committed or published).
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import math
import os

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
MAP = "/Game/_LocalArtTest/L_ArtTest_Stylized"
SHOT_DATE = os.environ.get("PT_SHOT_DATE", "2026-10-06")
PUBLIC_DIR = os.path.join(PROJECT_DIR, "docs", "media", "screenshots", SHOT_DATE)
LOCAL_DIR = os.path.join(PROJECT_DIR, "Saved", "Screenshots", "TamerOnline_Local")
TRAINER_MESH = "/Game/TamerOnline/Characters/Trainer/Graybox/SKM_PT_Body_M"
TRAINER_IDLE = "/Game/Characters/Mannequins/Animations/Unarmed/MM_Idle"
VISUALS = "/Game/_LocalPlaceholder/DA_PT_LocalCreatureVisuals"
# The gameplay camera (APTTrainerCharacter defaults): fixed pitch and yaw, the default arm, the field of view.
CAMERA_PITCH, CAMERA_YAW, ARM_LENGTH, FIELD_OF_VIEW = -52.0, 0.0, 1600.0, 50.0
RES = (1920, 1080)
# (file name, trainer position, creatures: (species id, dx, dy))
VIEWS = (
    ("campo", (0.0, 0.0), ()),
    ("floresta", (4300.0, 0.0), ((5, 650.0, -250.0), (4, 500.0, 300.0), (4, 900.0, 150.0))),
    ("fogo", (-700.0, 5000.0), ((4, 600.0, 250.0), (5, 750.0, -200.0), (6, 1000.0, 50.0))),
    ("gelo", (-5700.0, 0.0), ((6, 800.0, 100.0), (5, 550.0, -280.0))),
    ("lago", (-1250.0, -5000.0), ()),
)
PRESETS = (("low", 0), ("epic", 3))
SCALABILITY_GROUPS = ("ViewDistance", "AntiAliasing", "Shadow", "GlobalIllumination", "Reflection", "PostProcess", "Texture",
                      "Effects", "Foliage", "Shading", "Landscape")
WARMUP_FRAMES = 240   # after the level loads and shaders finish
SETTLE_FRAMES = 90    # after a preset or a view changes (texture streaming, shadows)
SHOT_TIMEOUT_FRAMES = 600

actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
state = {"jobs": [], "index": -1, "wait": 0, "phase": "warmup", "temp": [], "handle": None, "frames": 0, "made": [], "failed": []}


def log(msg):
    unreal.log(f"[PT] {msg}")


def world():
    return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()


def load_soft(value):
    if value is None:
        return None
    if isinstance(value, unreal.Object):
        return value
    path = str(value.to_string() if hasattr(value, "to_string") else value)
    return unreal.load_asset(path) if path and path != "None" else None


def spawn_skeletal(mesh, location, yaw, scale, materials=(), animation=None):
    actor = actors_sub.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(*location), unreal.Rotator(0.0, 0.0, yaw))
    component = actor.skeletal_mesh_component
    component.set_skinned_asset_and_update(mesh)
    for index, material in enumerate(materials):
        if material is not None:
            component.set_material(index, material)
    actor.set_actor_scale3d(unreal.Vector(scale, scale, scale))
    if animation is not None:
        component.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
        component.override_animation_data(animation, False, False, 0.3, 1.0)
        component.set_update_animation_in_editor(True)
    state["temp"].append(actor)
    return actor


def clear_temp():
    for actor in state["temp"]:
        actors_sub.destroy_actor(actor)
    state["temp"] = []


def camera_for(target, overview=False):
    if overview:
        location, rotation = unreal.Vector(0.0, 0.0, 17500.0), unreal.Rotator(0.0, -89.9, 0.0)
    else:
        pitch, yaw = math.radians(CAMERA_PITCH), math.radians(CAMERA_YAW)
        forward = (math.cos(pitch) * math.cos(yaw), math.cos(pitch) * math.sin(yaw), math.sin(pitch))
        location = unreal.Vector(target[0] - forward[0] * ARM_LENGTH, target[1] - forward[1] * ARM_LENGTH, 90.0 - forward[2] * ARM_LENGTH)
        rotation = unreal.Rotator(0.0, CAMERA_PITCH, CAMERA_YAW)  # (roll, pitch, yaw)
    camera = actors_sub.spawn_actor_from_class(unreal.CameraActor, location, rotation)
    camera.camera_component.set_editor_property("field_of_view", FIELD_OF_VIEW)
    camera.camera_component.set_editor_property("constrain_aspect_ratio", False)
    state["temp"].append(camera)
    return camera


def set_preset(level):
    for group in SCALABILITY_GROUPS:
        unreal.SystemLibrary.execute_console_command(world(), f"sg.{group}Quality {level}")


def build_jobs():
    jobs = []
    for preset, level in PRESETS:
        for name, target, creatures in VIEWS:
            jobs.append({"file": os.path.join(PUBLIC_DIR, f"{name}_{preset}.png"), "level": level, "target": target, "creatures": ()})
            if creatures:
                jobs.append({"file": os.path.join(LOCAL_DIR, f"{name}_criaturas_{preset}.png"), "level": level, "target": target, "creatures": creatures})
    jobs.append({"file": os.path.join(PUBLIC_DIR, "geral_de_cima_epic.png"), "level": 3, "target": (0.0, 0.0), "creatures": (), "overview": True})
    return jobs


def start_job(job):
    clear_temp()
    set_preset(job["level"])
    target = job["target"]
    if not job.get("overview"):
        trainer = unreal.load_asset(TRAINER_MESH)
        idle = unreal.load_asset(TRAINER_IDLE) if unreal.EditorAssetLibrary.does_asset_exist(TRAINER_IDLE) else None
        if trainer is not None:
            spawn_skeletal(trainer, (target[0], target[1], 2.0), -90.0 + CAMERA_YAW, 1.0, (), idle)
    visuals = unreal.load_asset(VISUALS) if job["creatures"] and unreal.EditorAssetLibrary.does_asset_exist(VISUALS) else None
    if visuals is not None:
        species_map = visuals.get_editor_property("species")
        for species_id, dx, dy in job["creatures"]:
            visual = species_map.get(species_id)
            mesh = load_soft(visual.get_editor_property("mesh")) if visual is not None else None
            if mesh is None:
                continue
            materials = [load_soft(material) for material in visual.get_editor_property("materials")]
            # Facing the trainer, roughly: toward -X, plus the model's own forward offset.
            spawn_skeletal(mesh, (target[0] + dx, target[1] + dy, 3.0), 180.0 + visual.get_editor_property("yaw_offset"),
                           visual.get_editor_property("scale"), materials)
    job["camera"] = camera_for(target, job.get("overview", False))
    state["wait"] = SETTLE_FRAMES
    state["phase"] = "settle"


def shoot(job):
    os.makedirs(os.path.dirname(job["file"]), exist_ok=True)
    if os.path.exists(job["file"]):
        os.remove(job["file"])
    unreal.AutomationLibrary.take_high_res_screenshot(RES[0], RES[1], job["file"], job["camera"], False, False,
                                                      unreal.ComparisonTolerance.LOW, "", 0.0, True)
    state["wait"] = SHOT_TIMEOUT_FRAMES
    state["phase"] = "shot"


def finish():
    clear_temp()
    set_preset(3)
    unreal.unregister_slate_post_tick_callback(state["handle"])
    log(f"screenshots: {len(state['made'])} made, {len(state['failed'])} failed")
    for path in state["failed"]:
        unreal.log_error(f"[PT] not written: {path}")
    log(f"RESULT: {'OK' if state['made'] and not state['failed'] else 'FAILED'}")
    unreal.SystemLibrary.quit_editor()


def tick(delta):
    state["frames"] += 1
    if state["phase"] == "warmup":
        if state["frames"] == 30:
            unreal.PTEditorLevelLibrary.finish_compilation()  # every shader and texture of the level, before any shot
        if state["frames"] < WARMUP_FRAMES:
            return
        state["phase"] = "next"
    if state["phase"] == "next":
        state["index"] += 1
        if state["index"] >= len(state["jobs"]):
            finish()
            return
        start_job(state["jobs"][state["index"]])
        return
    job = state["jobs"][state["index"]]
    state["wait"] -= 1
    if state["phase"] == "settle":
        if state["wait"] == SETTLE_FRAMES // 2:
            unreal.PTEditorLevelLibrary.finish_compilation()
        if state["wait"] <= 0:
            shoot(job)
        return
    if state["phase"] == "shot":
        if os.path.exists(job["file"]) and os.path.getsize(job["file"]) > 0:
            state["made"].append(job["file"])
            log(f"shot {os.path.relpath(job['file'], PROJECT_DIR)}")
            state["wait"] = 10
            state["phase"] = "after"
        elif state["wait"] <= 0:
            state["failed"].append(job["file"])
            state["phase"] = "next"
        return
    if state["phase"] == "after" and state["wait"] <= 0:
        state["phase"] = "next"


def main():
    if not unreal.EditorAssetLibrary.does_asset_exist(MAP) or not level_sub.load_level(MAP):
        unreal.log_error(f"[PT] {MAP} not found: run art_test_map.py first")
        log("RESULT: FAILED")
        unreal.SystemLibrary.quit_editor()
        return
    state["jobs"] = build_jobs()
    state["handle"] = unreal.register_slate_post_tick_callback(tick)
    log(f"{len(state['jobs'])} screenshots queued")


main()
