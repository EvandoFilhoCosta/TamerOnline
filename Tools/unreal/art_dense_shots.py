"""The second art test (2026-10-09): screenshots of L_ArtTest_Dense at the gameplay camera, each place under its mood.

Run after art_dense_map.py, with the editor closed (this opens it, takes the shots and quits; it needs rendering):
  UnrealEditor.exe "C:/games/TamerOnline/TamerOnline.uproject" -ExecCmds="py C:/games/TamerOnline/Tools/unreal/art_dense_shots.py" -unattended -nosplash

Scenery only (no creature, no trainer). The files go to Saved/Screenshots/TamerOnline_Local/arte_densa/ and are NOT
committed: the pack's license is the user's to confirm before any image of it is published (docs/pipeline/external-art.md).
In the game UPTMoodSubsystem blends the lights when the player walks into a place; the editor world has no such
subsystem, so each shot applies the place's mood (the same UPTBiomeMood asset) to the map's lights before shooting.
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import math
import os

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
# The third test (art_composed_map.py) uses the same views: PT_ART_MAP=L_ArtTest_Composed, PT_ART_OUT=arte_composta.
# L_Starter (m7_starter_map.py): PT_ART_VIEWS=starter, PT_ART_OUT=starter (no path in the environment: Git Bash rewrites
# a value that starts with a slash).
MAP = "/Game/TamerOnline/Maps/L_Starter" if os.environ.get("PT_ART_VIEWS") == "starter" else "/Game/_LocalArtTest/" + os.environ.get("PT_ART_MAP", "L_ArtTest_Dense")
MOODS = "/Game/TamerOnline/World/Moods"
OUT_DIR = os.path.join(PROJECT_DIR, "Saved", "Screenshots", "TamerOnline_Local", os.environ.get("PT_ART_OUT", "arte_densa"))
# The gameplay camera (APTTrainerCharacter defaults).
CAMERA_PITCH, ARM_LENGTH, FIELD_OF_VIEW = -52.0, 1600.0, 50.0
RES = (1920, 1080)
# (file, mood, target x, y, camera yaw, arm length factor)
VIEWS = (
    ("floresta_1_caminho", "Forest", 0.0, 0.0, 0.0, 1.0),
    ("floresta_2_clareira", "Forest", -500.0, 600.0, 35.0, 1.0),
    ("floresta_3_de_longe", "Forest", 0.0, 0.0, 0.0, 2.2),
    ("neve_1_caminho", "Snow", 4000.0, 0.0, 0.0, 1.0),
    ("neve_2_pinheiros", "Snow", 4500.0, -600.0, -30.0, 1.0),
    ("neve_3_de_longe", "Snow", 4000.0, 0.0, 0.0, 2.2),
    ("fantasma_1_caminho", "Ghost", 8000.0, 0.0, 0.0, 1.0),
    ("fantasma_2_troncos", "Ghost", 7500.0, 500.0, 40.0, 1.0),
    ("fantasma_3_de_longe", "Ghost", 8000.0, 0.0, 0.0, 2.2),
)
if os.environ.get("PT_ART_VIEWS") == "starter":
    VIEWS = (
        ("starter_1_vila", "Forest", 0.0, 0.0, 0.0, 1.7),
        ("starter_2_vila_cura_e_deposito", "Forest", 0.0, -520.0, 0.0, 1.0),
        ("starter_3_rota", "Forest", 3300.0, 0.0, 0.0, 1.7),
        ("starter_4_lago", "Forest", 3900.0, 1500.0, 0.0, 1.9),
        ("starter_5_floresta_clareira", "Forest", 8100.0, 900.0, 0.0, 1.6),
        ("starter_6_floresta_bosque", "Forest", 7500.0, -1300.0, 25.0, 1.0),
        ("starter_7_de_cima", "Forest", 4000.0, 0.0, 0.0, 6.5),
    )
WARMUP_FRAMES = 260
SETTLE_FRAMES = 100
SHOT_TIMEOUT_FRAMES = 600

actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
state = {"index": -1, "wait": 0, "phase": "warmup", "camera": None, "handle": None, "frames": 0, "made": [], "failed": []}


def log(msg):
    unreal.log(f"[PT] {msg}")


def first(actor_class):
    return next((a for a in actors_sub.get_all_level_actors() if isinstance(a, actor_class)), None)


def apply_mood(name):
    mood = unreal.load_asset(f"{MOODS}/DA_PT_Mood_{name}")
    values = mood.get_editor_property("values")
    sun = first(unreal.DirectionalLight)
    if sun is not None:
        component = sun.get_component_by_class(unreal.DirectionalLightComponent)
        component.set_light_color(values.get_editor_property("sun_color"), True)
        component.set_intensity(values.get_editor_property("sun_intensity"))
        sun.set_actor_rotation(unreal.Rotator(0.0, values.get_editor_property("sun_pitch"), values.get_editor_property("sun_yaw")), False)
    sky = first(unreal.SkyLight)
    if sky is not None:
        component = sky.get_component_by_class(unreal.SkyLightComponent)
        component.set_light_color(values.get_editor_property("sky_color"))
        component.set_intensity(values.get_editor_property("sky_intensity"))
    fog = first(unreal.ExponentialHeightFog)
    if fog is not None:
        component = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
        component.set_fog_inscattering_color(values.get_editor_property("fog_color"))
        component.set_fog_density(values.get_editor_property("fog_density"))
    grade = first(unreal.PostProcessVolume)
    if grade is not None:
        settings = grade.get_editor_property("settings")
        settings.set_editor_property("override_auto_exposure_bias", True)
        settings.set_editor_property("auto_exposure_bias", values.get_editor_property("exposure_compensation"))
        saturation = values.get_editor_property("saturation")
        contrast = values.get_editor_property("contrast")
        tint = values.get_editor_property("tint")
        settings.set_editor_property("override_color_saturation", True)
        settings.set_editor_property("color_saturation", unreal.Vector4(1.0, 1.0, 1.0, saturation))
        settings.set_editor_property("override_color_contrast", True)
        settings.set_editor_property("color_contrast", unreal.Vector4(1.0, 1.0, 1.0, contrast))
        settings.set_editor_property("override_color_gain", True)
        settings.set_editor_property("color_gain", unreal.Vector4(tint.r, tint.g, tint.b, 1.0))
        grade.set_editor_property("settings", settings)


def start_job(view):
    name, mood, x, y, yaw_degrees, arm = view
    apply_mood(mood)
    if state["camera"] is not None:
        actors_sub.destroy_actor(state["camera"])
    pitch, yaw = math.radians(CAMERA_PITCH), math.radians(yaw_degrees)
    forward = (math.cos(pitch) * math.cos(yaw), math.cos(pitch) * math.sin(yaw), math.sin(pitch))
    length = ARM_LENGTH * arm
    location = unreal.Vector(x - forward[0] * length, y - forward[1] * length, 90.0 - forward[2] * length)
    camera = actors_sub.spawn_actor_from_class(unreal.CameraActor, location, unreal.Rotator(0.0, CAMERA_PITCH, yaw_degrees))
    camera.camera_component.set_editor_property("field_of_view", FIELD_OF_VIEW)
    camera.camera_component.set_editor_property("constrain_aspect_ratio", False)
    state["camera"] = camera
    state["wait"], state["phase"] = SETTLE_FRAMES, "settle"


def shoot(view):
    path = os.path.join(OUT_DIR, f"{view[0]}.png")
    os.makedirs(OUT_DIR, exist_ok=True)
    if os.path.exists(path):
        os.remove(path)
    # The screenshot call pumps the editor's ticks: the state changes before it.
    state["wait"], state["phase"] = SHOT_TIMEOUT_FRAMES, "shot"
    unreal.AutomationLibrary.take_high_res_screenshot(RES[0], RES[1], path, state["camera"], False, False,
                                                      unreal.ComparisonTolerance.LOW, "", 0.0, True)


def finish():
    unreal.unregister_slate_post_tick_callback(state["handle"])
    log(f"screenshots: {len(state['made'])} made, {len(state['failed'])} failed, in {OUT_DIR}")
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
        start_job(VIEWS[state["index"]])
        return
    view = VIEWS[state["index"]]
    path = os.path.join(OUT_DIR, f"{view[0]}.png")
    state["wait"] -= 1
    if state["phase"] == "settle":
        if state["wait"] == SETTLE_FRAMES // 2:
            unreal.PTEditorLevelLibrary.finish_compilation()
        if state["wait"] <= 0:
            shoot(view)
        return
    if state["phase"] == "shot":
        if os.path.exists(path) and os.path.getsize(path) > 0:
            state["made"].append(path)
            log(f"shot {view[0]}")
            state["wait"], state["phase"] = 10, "after"
        elif state["wait"] <= 0:
            state["failed"].append(path)
            state["phase"] = "next"
        return
    if state["phase"] == "after" and state["wait"] <= 0:
        state["phase"] = "next"


def main():
    if not unreal.EditorAssetLibrary.does_asset_exist(MAP) or not level_sub.load_level(MAP):
        unreal.log_error(f"[PT] {MAP} not found: run art_dense_map.py first")
        log("RESULT: FAILED")
        unreal.SystemLibrary.quit_editor()
        return
    for group in ("ViewDistance", "AntiAliasing", "Shadow", "GlobalIllumination", "Reflection", "PostProcess", "Texture", "Effects", "Foliage", "Shading"):
        unreal.SystemLibrary.execute_console_command(unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(), f"sg.{group}Quality 3")
    state["handle"] = unreal.register_slate_post_tick_callback(tick)
    log(f"{len(VIEWS)} screenshots queued")


main()
