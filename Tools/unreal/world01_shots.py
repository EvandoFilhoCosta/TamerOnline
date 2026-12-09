"""Pictures of L_World01 (or, with PT_SHOT_MAP=pirate, L_Pirate) at the game camera, at fixed places, to judge the map's
look before and after a change. A "third" view is the third-person camera (IA_ToggleCamera) behind the trainer.

Needs a real editor window (it renders): run with the editor closed, and don't touch the mouse while it works:
  UnrealEditor.exe "C:/games/TamerOnline/TamerOnline.uproject" -ExecCmds="py C:/games/TamerOnline/Tools/unreal/world01_shots.py" -unattended -nosplash
It writes Saved/Screenshots/TamerOnline_Local/<World01 or Pirate>/<PT_SHOT_TAG or "now">/<view>.png (local: the map is local only), quits the
editor by itself and saves nothing (the trainer and cameras it places are never saved). PT_SHOT_VIEWS=a,b limits the views.
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import math
import os

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
PIRATE = os.environ.get("PT_SHOT_MAP", "") == "pirate"
MAP = os.environ.get("PT_SHOT_MAP_PATH") or ("/Game/_LocalPirate/L_Pirate" if PIRATE else "/Game/_LocalWorld01/L_World01")
OUT_DIR = os.path.join(PROJECT_DIR, "Saved", "Screenshots", "TamerOnline_Local", "Pirate" if PIRATE else "World01", os.environ.get("PT_SHOT_TAG", "now"))
TRAINER_MESH = "/Game/TamerOnline/Characters/Trainer/Graybox/SKM_PT_Body_M"
TRAINER_IDLE = "/Game/Characters/Mannequins/Animations/Unarmed/MM_Idle"
# The game camera (APTTrainerCharacter defaults); "far" views use a longer arm to see the place around.
CAMERA_PITCH, CAMERA_YAW, ARM_LENGTH, FAR_ARM, FIELD_OF_VIEW = -52.0, 0.0, 1600.0, 4200.0, 50.0
# The third-person camera (APTTrainerCharacter ThirdPerson* defaults): pitch, arm, view, look height above the middle.
THIRD_PITCH, THIRD_ARM, THIRD_FOV, THIRD_LOOK = -14.0, 520.0, 70.0, 70.0
RES = (1920, 1080)
# (file name, x, y, mode[, yaw]): mode False = the game camera, True = its far arm, "third" = third person looking
# along yaw. Places from Saved/World01/<Area>/placements.json (a bench, a wall piece, the Center...); x None is the
# map's player start, x "spawn:N" its Nth spawn point (by label), x "label:<Label>" that actor.
VIEWS = (
    ("pallet_start", None, None, False),
    ("pallet_bench", -13612.0, -13154.0, False),
    ("pallet_houses", -14600.0, -14600.0, True),
    ("route1_bench", -3182.0, -18400.0, False),
    ("route1_middle", 0.0, -14000.0, True),
    ("viridian_wall", 7900.0, -21300.0, False),
    ("viridian_wall_far", 14000.0, -21000.0, True),
    ("viridian_center", 17300.0, -16800.0, False),
    ("viridian_bridge", 23450.0, -12400.0, False),
)
PIRATE_VIEWS = (
    ("vila_cima", None, None, False),
    ("vila_longe", None, None, True),
    ("vila_terceira_norte", None, None, "third", 0.0),
    ("vila_terceira_sul", None, None, "third", 180.0),
    ("vila_terceira_leste", None, None, "third", 90.0),
    ("campo_perto_cima", "spawn:0", None, False),
    ("campo_perto_terceira", "spawn:0", None, "third", 45.0),
    ("campo_longe_terceira", "spawn:14", None, "third", -45.0),
    ("campo_longe_cima", "spawn:14", None, True),
    ("magikarp_pulo", -7190.0, 3596.0, False),
    ("magikarp_cais", -8300.0, 4300.0, False),
    ("magikarp_cardume", -6523.0, 3093.0, False),
    ("magikarp_cardume_longo", -7647.0, 3088.0, False),
    ("ilha_norte_vila", -3165.0, 97291.0, True),
    ("ilha_norte_coroa", 5647.0, 110833.0, 9000.0),
    ("ilha_sul_vila", 3509.0, -103965.0, True),
    ("ilha_sul_ruinas", -10033.0, -95153.0, 7000.0),
    ("arquipelago", 0.0, 0.0, 260000.0),
    ("ilha_principal_alto", -5900.0, 100.0, 70000.0),
    ("ilha_principal_meio", -12000.0, 4000.0, 15000.0),
    ("ilha_principal_morro", 2000.0, -6000.0, 15000.0),
    ("vila_inicial", None, None, 9000.0),
    ("vila_inicial_lab", "label:Town_Lab", None, True),
    ("vila_inicial_lab_terceira", "label:Town_Lab_Door", None, "third", 0.0),
    ("vila_inicial_casa", "label:Town_PlayerHouse", None, True),
    ("vila_inicial_centro", "label:Town_Center", None, True),
    ("vila_praca_lab", 1009.0, -103965.0, "third", 180.0),
    ("vila_praca_casa", 1009.0, -103965.0, "third", 133.0),
    ("vila_praca_vizinho", 1009.0, -103965.0, "third", -142.0),
    ("vila_praca_centro", 1009.0, -103965.0, "third", -60.0),
    ("vila_inicial_lado_lab", "label:Town_Lab_Door", None, "third", 0.0),
    ("vila_inicial_lado_casa", "label:Town_PlayerHouse_Door", None, "third", 90.0),
    ("vila_inicial_lado_vizinho", "label:Town_NeighbourHouse_Door", None, "third", 180.0),
)
WARMUP_FRAMES = 300
SETTLE_FRAMES = 120
SHOT_TIMEOUT_FRAMES = 600

actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
state = {"jobs": [], "index": -1, "wait": 0, "phase": "warmup", "temp": [], "handle": None, "frames": 0, "made": [], "failed": []}


def log(msg):
    unreal.log(f"[PT] {msg}")


def world():
    return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()


def ground_z(x, y):
    hit = unreal.SystemLibrary.line_trace_single(world(), unreal.Vector(x, y, 60000.0), unreal.Vector(x, y, -100000.0),
                                                 unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True)
    return hit.to_tuple()[4].z if hit and hit.to_tuple()[0] else 0.0


def clear_temp():
    for actor in state["temp"]:
        actors_sub.destroy_actor(actor)
    state["temp"] = []


def preview_mood():
    """What the mood subsystem does in play, on the editor's world (never saved): a map that streams a pack's map in
    (L_Pirate) is lit by its mood volume only once the game runs."""
    volumes = [a for a in actors_sub.get_all_level_actors() if isinstance(a, unreal.PTMoodVolume) and a.get_editor_property("mood")]
    if not volumes:
        return
    values = volumes[0].get_editor_property("mood").get_editor_property("values")
    actors = actors_sub.get_all_level_actors()
    sun = next((a for a in actors if isinstance(a, unreal.DirectionalLight)), None)
    if sun:
        light = sun.get_component_by_class(unreal.DirectionalLightComponent)
        light.set_light_color(values.sun_color)
        light.set_intensity(values.sun_intensity)
        sun.set_actor_rotation(unreal.Rotator(0.0, values.sun_pitch, values.sun_yaw), False)
    sky = next((a for a in actors if isinstance(a, unreal.SkyLight)), None)
    if sky:
        light = sky.get_component_by_class(unreal.SkyLightComponent)
        light.set_light_color(values.sky_color)
        light.set_intensity(values.sky_intensity)
    fog = next((a for a in actors if isinstance(a, unreal.ExponentialHeightFog)), None)
    if fog:
        component = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
        component.set_fog_inscattering_color(values.fog_color)
        component.set_fog_density(values.fog_density)
    grades = [a for a in actors if isinstance(a, unreal.PostProcessVolume) and a.get_editor_property("unbound")]
    if grades:
        grade = max(grades, key=lambda a: a.get_editor_property("priority"))
        settings = grade.get_editor_property("settings")
        settings.set_editor_property("override_auto_exposure_bias", True)
        settings.set_editor_property("auto_exposure_bias", values.exposure_compensation)
        settings.set_editor_property("override_color_saturation", True)
        settings.set_editor_property("color_saturation", unreal.Vector4(1.0, 1.0, 1.0, values.saturation))
        settings.set_editor_property("override_color_contrast", True)
        settings.set_editor_property("color_contrast", unreal.Vector4(1.0, 1.0, 1.0, values.contrast))
        settings.set_editor_property("override_color_gain", True)
        settings.set_editor_property("color_gain", unreal.Vector4(values.tint.r, values.tint.g, values.tint.b, 1.0))
        grade.set_editor_property("settings", settings)
    log(f"mood preview: {volumes[0].get_editor_property('mood').get_name()}")


def start_point():
    starts = [a for a in actors_sub.get_all_level_actors() if isinstance(a, unreal.PlayerStart)]
    where = starts[0].get_actor_location() if starts else unreal.Vector(0.0, 0.0, 0.0)
    return where.x, where.y


def start_job(job):
    clear_temp()
    x, y = job["x"], job["y"]
    z = ground_z(x, y)
    trainer = unreal.load_asset(TRAINER_MESH)
    if trainer is not None:
        actor = actors_sub.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(x, y, z + 2.0), unreal.Rotator(0.0, 0.0, -90.0))
        component = actor.skeletal_mesh_component
        component.set_skinned_asset_and_update(trainer)
        idle = unreal.load_asset(TRAINER_IDLE) if unreal.EditorAssetLibrary.does_asset_exist(TRAINER_IDLE) else None
        if idle is not None:
            component.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
            component.override_animation_data(idle, False, False, 0.3, 1.0)
        state["temp"].append(actor)
    third = job["far"] == "third"
    # A number is an arm of its own length (cm): the islands seen from high up.
    arm = THIRD_ARM if third else job["far"] if isinstance(job["far"], float) else FAR_ARM if job["far"] else ARM_LENGTH
    pitch_deg = THIRD_PITCH if third else CAMERA_PITCH
    yaw_deg = job.get("yaw", CAMERA_YAW) if third else CAMERA_YAW
    look = 90.0 + (THIRD_LOOK if third else 0.0)
    pitch, yaw = math.radians(pitch_deg), math.radians(yaw_deg)
    forward = (math.cos(pitch) * math.cos(yaw), math.cos(pitch) * math.sin(yaw), math.sin(pitch))
    location = unreal.Vector(x - forward[0] * arm, y - forward[1] * arm, z + look - forward[2] * arm)
    if trainer is not None and third:
        state["temp"][-1].set_actor_rotation(unreal.Rotator(0.0, 0.0, yaw_deg - 90.0), False)
    camera = actors_sub.spawn_actor_from_class(unreal.CameraActor, location, unreal.Rotator(0.0, pitch_deg, yaw_deg))
    camera.camera_component.set_editor_property("field_of_view", THIRD_FOV if third else FIELD_OF_VIEW)
    camera.camera_component.set_editor_property("constrain_aspect_ratio", False)
    state["temp"].append(camera)
    job["camera"] = camera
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
            unreal.PTEditorLevelLibrary.finish_compilation()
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
        unreal.log_error(f"[PT] {MAP} not found: run world01_build.py first")
        log("RESULT: FAILED")
        unreal.SystemLibrary.quit_editor()
        return
    if PIRATE:
        preview_mood()
    wanted = [v for v in os.environ.get("PT_SHOT_VIEWS", "").split(",") if v]
    spawns = sorted((a for a in actors_sub.get_all_level_actors() if isinstance(a, unreal.PTSpawnZone)), key=lambda a: a.get_actor_label())
    for view in PIRATE_VIEWS if PIRATE else VIEWS:
        name, x, y, far = view[:4]
        if wanted and name not in wanted:
            continue
        if x is None:
            x, y = start_point()
        elif isinstance(x, str) and x.startswith("spawn:"):
            if not spawns:
                continue
            where = spawns[int(x[6:]) % len(spawns)].get_actor_location()
            x, y = where.x, where.y
        elif isinstance(x, str) and x.startswith("label:"):
            found = [a for a in actors_sub.get_all_level_actors() if a.get_actor_label() == x[6:]]
            if not found:
                log(f"{name}: no actor {x[6:]}")
                continue
            where = found[0].get_actor_location()
            x, y = where.x, where.y
        job = {"file": os.path.join(OUT_DIR, f"{name}.png"), "x": x, "y": y, "far": far}
        if len(view) > 4:
            job["yaw"] = view[4]
        state["jobs"].append(job)
    state["handle"] = unreal.register_slate_post_tick_callback(tick)
    log(f"{len(state['jobs'])} screenshots queued")


main()
