"""The lighting test (2026-10-07): four lighting variations on L_ArtTest_Stylized, shot at the gameplay camera.

Needs a real editor window (it renders): run with the editor closed, and don't touch the mouse while it works:
  UnrealEditor.exe "C:/games/TamerOnline/TamerOnline.uproject" -ExecCmds="py C:/games/TamerOnline/Tools/unreal/art_test_lighting.py" -unattended -nosplash
It quits the editor by itself. **Nothing is saved**: the variations are applied in memory to the map's own sun, sky
light, fog and post-process volume. To keep one in the local map: PT_LIGHT_APPLY=<name> (it applies it, saves the map
and quits without shooting).

Every variation is a directional sun, a sky light (recaptured, never real-time), exponential height fog, a fixed
exposure and a small grade. No Lumen, no Nanite, no Virtual Shadow Maps (ADR-001): only what the project already runs.

Output:
- docs/media/screenshots/<PT_SHOT_DATE>/iluminacao/<variation>_<biome>_<preset>.png (scenery and the trainer only);
- Saved/Screenshots/TamerOnline_Local/iluminacao_gpu.csv: the GPU time of every variation and preset, from the engine's CSV
  profiler (the numbers `stat GPU` shows), measured in the editor viewport: good to compare the variations with each
  other, not to compare with the game's budget (docs/budgets.md is measured by the acceptance battery).
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import csv
import glob
import math
import os

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
MAP = "/Game/_LocalArtTest/L_ArtTest_Stylized"
SHOT_DATE = os.environ.get("PT_SHOT_DATE", "2026-10-07")
PUBLIC_DIR = os.path.join(PROJECT_DIR, "docs", "media", "screenshots", SHOT_DATE, "iluminacao")
LOCAL_DIR = os.path.join(PROJECT_DIR, "Saved", "Screenshots", "TamerOnline_Local")
CSV_DIR = os.path.join(PROJECT_DIR, "Saved", "Profiling", "CSV")
TRAINER_MESH = "/Game/TamerOnline/Characters/Trainer/Graybox/SKM_PT_Body_M"
TRAINER_IDLE = "/Game/Characters/Mannequins/Animations/Unarmed/MM_Idle"
CAMERA_PITCH, CAMERA_YAW, ARM_LENGTH, FIELD_OF_VIEW = -52.0, 0.0, 1600.0, 50.0
RES = (1280, 720)
BIOMES = (("floresta", (4300.0, 0.0)), ("fogo", (-700.0, 5000.0)), ("gelo", (-5700.0, 0.0)))
PRESETS = (("low", 0), ("epic", 3))
SCALABILITY_GROUPS = ("ViewDistance", "AntiAliasing", "Shadow", "GlobalIllumination", "Reflection", "PostProcess", "Texture",
                      "Effects", "Foliage", "Shading", "Landscape")
# name: sun (pitch, yaw, intensity x the map's, color), sky light (intensity x the map's, color), fog (density, height
# falloff, color), exposure bias (added to the map's), white balance (K), saturation, contrast, bloom.
VARIATIONS = {
    "manha": {"sun": (-36.0, 115.0, 0.95, (1.0, 0.88, 0.72)), "sky": (1.3, (0.80, 0.88, 1.0)), "fog": (0.030, 0.25, (0.86, 0.80, 0.72)),
              "bias": 0.6, "temp": 6000.0, "saturation": 1.02, "contrast": 1.0, "bloom": 0.5},
    "meio_dia": {"sun": (-62.0, 40.0, 1.0, (1.0, 0.98, 0.94)), "sky": (1.0, (0.78, 0.88, 1.0)), "fog": (0.012, 0.30, (0.74, 0.84, 0.95)),
                 "bias": 0.0, "temp": 6500.0, "saturation": 1.05, "contrast": 1.03, "bloom": 0.35},
    "fim_de_tarde": {"sun": (-28.0, -110.0, 0.9, (1.0, 0.66, 0.40)), "sky": (1.2, (0.78, 0.72, 0.92)), "fog": (0.035, 0.22, (0.95, 0.66, 0.50)),
                     "bias": 0.9, "temp": 5600.0, "saturation": 1.06, "contrast": 1.04, "bloom": 0.7},
    "nublado": {"sun": (-55.0, 60.0, 0.30, (0.92, 0.95, 1.0)), "sky": (1.5, (0.86, 0.90, 0.96)), "fog": (0.045, 0.18, (0.78, 0.82, 0.86)),
                "bias": 0.4, "temp": 7000.0, "saturation": 0.92, "contrast": 0.96, "bloom": 0.3},
}
WARMUP_FRAMES = 240
SETTLE_FRAMES = 90
MEASURE_FRAMES = 150
SHOT_TIMEOUT_FRAMES = 600

actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
state = {"jobs": [], "index": -1, "wait": 0, "phase": "warmup", "temp": [], "handle": None, "frames": 0, "made": [], "failed": [],
         "base": {}, "gpu": [], "csv_before": set()}


def log(msg):
    unreal.log(f"[PT] {msg}")


def world():
    return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()


def console(command):
    unreal.SystemLibrary.execute_console_command(world(), command)


def first(cls):
    for actor in actors_sub.get_all_level_actors():
        if isinstance(actor, cls):
            return actor
    return None


def rig():
    """The map's own light actors (a missing one is spawned; nothing here is saved unless PT_LIGHT_APPLY asks)."""
    sun = first(unreal.DirectionalLight) or actors_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1000))
    sky = first(unreal.SkyLight) or actors_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 1200))
    fog = first(unreal.ExponentialHeightFog) or actors_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0))
    post = first(unreal.PostProcessVolume) or actors_sub.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    return sun, sky, fog, post


def remember_base():
    sun, sky, fog, post = rig()
    state["base"] = {
        "sun": sun.light_component.get_editor_property("intensity"),
        "sky": sky.light_component.get_editor_property("intensity"),
        "bias": post.get_editor_property("settings").get_editor_property("auto_exposure_bias"),
    }
    log(f"the map's own light: sun {state['base']['sun']:.2f}, sky {state['base']['sky']:.2f}, exposure bias {state['base']['bias']:.2f}")


def apply_variation(name):
    v = VARIATIONS[name]
    sun, sky, fog, post = rig()
    pitch, yaw, intensity, color = v["sun"]
    sun.set_actor_rotation(unreal.Rotator(0.0, pitch, yaw), False)
    sun.light_component.set_intensity(state["base"]["sun"] * intensity)
    sun.light_component.set_light_color(unreal.LinearColor(color[0], color[1], color[2], 1.0))
    sky_intensity, sky_color = v["sky"]
    sky.light_component.set_intensity(state["base"]["sky"] * sky_intensity)
    sky.light_component.set_light_color(unreal.LinearColor(sky_color[0], sky_color[1], sky_color[2], 1.0))
    sky.light_component.set_editor_property("real_time_capture", False)
    sky.light_component.recapture_sky()
    density, falloff, fog_color = v["fog"]
    fog.component.set_fog_density(density)
    fog.component.set_fog_height_falloff(falloff)
    fog.component.set_fog_inscattering_color(unreal.LinearColor(fog_color[0], fog_color[1], fog_color[2], 1.0))
    post.set_editor_property("unbound", True)
    settings = post.get_editor_property("settings")
    # A fixed exposure: manual, the map's bias plus the variation's.
    settings.set_editor_property("override_auto_exposure_method", True)
    settings.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
    settings.set_editor_property("override_auto_exposure_bias", True)
    settings.set_editor_property("auto_exposure_bias", state["base"]["bias"] + v["bias"])
    settings.set_editor_property("override_white_temp", True)
    settings.set_editor_property("white_temp", v["temp"])
    settings.set_editor_property("override_color_saturation", True)
    settings.set_editor_property("color_saturation", unreal.Vector4(v["saturation"], v["saturation"], v["saturation"], 1.0))
    settings.set_editor_property("override_color_contrast", True)
    settings.set_editor_property("color_contrast", unreal.Vector4(v["contrast"], v["contrast"], v["contrast"], 1.0))
    settings.set_editor_property("override_bloom_intensity", True)
    settings.set_editor_property("bloom_intensity", v["bloom"])
    post.set_editor_property("settings", settings)


def clear_temp():
    level_sub.eject_pilot_level_actor()
    for actor in state["temp"]:
        actors_sub.destroy_actor(actor)
    state["temp"] = []


def spawn_trainer(target):
    mesh = unreal.load_asset(TRAINER_MESH)
    if mesh is None:
        return
    actor = actors_sub.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(target[0], target[1], 2.0), unreal.Rotator(0.0, 0.0, -90.0 + CAMERA_YAW))
    actor.skeletal_mesh_component.set_skinned_asset_and_update(mesh)
    idle = unreal.load_asset(TRAINER_IDLE) if unreal.EditorAssetLibrary.does_asset_exist(TRAINER_IDLE) else None
    if idle is not None:
        actor.skeletal_mesh_component.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
        actor.skeletal_mesh_component.override_animation_data(idle, False, False, 0.3, 1.0)
        actor.skeletal_mesh_component.set_update_animation_in_editor(True)
    state["temp"].append(actor)


def camera_for(target):
    pitch, yaw = math.radians(CAMERA_PITCH), math.radians(CAMERA_YAW)
    forward = (math.cos(pitch) * math.cos(yaw), math.cos(pitch) * math.sin(yaw), math.sin(pitch))
    location = unreal.Vector(target[0] - forward[0] * ARM_LENGTH, target[1] - forward[1] * ARM_LENGTH, 90.0 - forward[2] * ARM_LENGTH)
    camera = actors_sub.spawn_actor_from_class(unreal.CameraActor, location, unreal.Rotator(0.0, CAMERA_PITCH, CAMERA_YAW))
    camera.camera_component.set_editor_property("field_of_view", FIELD_OF_VIEW)
    camera.camera_component.set_editor_property("constrain_aspect_ratio", False)
    state["temp"].append(camera)
    return camera


def set_preset(level):
    for group in SCALABILITY_GROUPS:
        console(f"sg.{group}Quality {level}")


def build_jobs():
    jobs = []
    for variation in VARIATIONS:
        for preset, level in PRESETS:
            for index, (biome, target) in enumerate(BIOMES):
                jobs.append({"variation": variation, "preset": preset, "level": level, "biome": biome, "target": target,
                             "file": os.path.join(PUBLIC_DIR, f"{variation}_{biome}_{preset}.png"), "measure": index == 0})
    return jobs


def start_job(job):
    clear_temp()
    apply_variation(job["variation"])
    set_preset(job["level"])
    spawn_trainer(job["target"])
    job["camera"] = camera_for(job["target"])
    # The viewport looks through the gameplay camera and keeps drawing, so the GPU measure is of this view.
    level_sub.pilot_level_actor(job["camera"])
    level_sub.editor_set_game_view(True)
    level_sub.editor_set_viewport_realtime(True)
    state["wait"] = SETTLE_FRAMES
    state["phase"] = "settle"


def read_gpu(job):
    """The newest CSV of the profiler: the average of its GPUTime column (ms), frames of 0 left out."""
    new = sorted(set(glob.glob(os.path.join(CSV_DIR, "*.csv"))) - state["csv_before"], key=os.path.getmtime)
    if not new:
        return None
    with open(new[-1], encoding="utf-8", errors="ignore", newline="") as handle:
        rows = list(csv.reader(handle))
    header = next((row for row in rows if "GPUTime" in row), None)
    if header is None:
        return None
    column = header.index("GPUTime")
    values = []
    for row in rows[rows.index(header) + 1:]:
        try:
            value = float(row[column])
        except (ValueError, IndexError):
            continue
        if value > 0.0:
            values.append(value)
    return sum(values) / len(values) if values else None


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
    os.makedirs(LOCAL_DIR, exist_ok=True)
    with open(os.path.join(LOCAL_DIR, "iluminacao_gpu.csv"), "w", encoding="utf-8", newline="") as handle:
        writer = csv.writer(handle)
        writer.writerow(["variation", "preset", "biome", "gpu_ms"])
        writer.writerows(state["gpu"])
    for row in state["gpu"]:
        log(f"gpu {row[0]} {row[1]} ({row[2]}): {row[3]} ms")
    log(f"screenshots: {len(state['made'])} made, {len(state['failed'])} failed; gpu measures: {len(state['gpu'])}")
    log(f"RESULT: {'OK' if state['made'] and not state['failed'] else 'FAILED'}")
    unreal.SystemLibrary.quit_editor()


def tick(delta):
    state["frames"] += 1
    if state["phase"] == "warmup":
        if state["frames"] == 30:
            unreal.PTEditorLevelLibrary.finish_compilation()
            remember_base()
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
            if job["measure"]:
                state["csv_before"] = set(glob.glob(os.path.join(CSV_DIR, "*.csv")))
                console("CsvProfile Start")
                state["wait"] = MEASURE_FRAMES
                state["phase"] = "measure"
            else:
                shoot(job)
        return
    if state["phase"] == "measure":
        if state["wait"] == 0:
            console("CsvProfile Stop")
        if state["wait"] <= -60:  # the profiler writes its file a few frames later
            state["phase"], state["wait"] = "shot", SHOT_TIMEOUT_FRAMES  # before anything that may pump the editor's ticks again
            gpu = read_gpu(job)
            state["gpu"].append([job["variation"], job["preset"], job["biome"], f"{gpu:.2f}" if gpu is not None else "n/a"])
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
    keep = os.environ.get("PT_LIGHT_APPLY")
    if keep:
        if keep not in VARIATIONS:
            unreal.log_error(f"[PT] PT_LIGHT_APPLY={keep}: not one of {', '.join(VARIATIONS)}")
            log("RESULT: FAILED")
        else:
            remember_base()
            apply_variation(keep)
            log(f"{keep} applied to {MAP}; saved: {level_sub.save_current_level()}")
            log("RESULT: OK")
        unreal.SystemLibrary.quit_editor()
        return
    state["jobs"] = build_jobs()
    state["handle"] = unreal.register_slate_post_tick_callback(tick)
    log(f"{len(state['jobs'])} screenshots queued, {len(VARIATIONS) * len(PRESETS)} GPU measures")


main()
