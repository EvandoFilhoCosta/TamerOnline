"""The trainer's riding pose (the owner, 27/10: the trainer on top of a flying or swimming creature): A_PT_RideSit beside
each trainer skeleton (A_PT_RideSit_<Skeleton>), made from that skeleton's idle with the legs bent astride (thighs forward and a little apart,
shins hanging). UPTRideLookComponent plays it on the body while a creature carries it ([/Script/PTGameplay.PTRideLookSettings]
RidePoseName). The upper body keeps the idle's breathing.

Run headless, editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/trainer_ride_pose.py" -unattended -nullrhi
Skeletons: every one that has an idle animation under the folders of TRAINER_ROOTS (the gray trainer's mannequin is
committed; the bought character packs are local, and so is their pose). Again on every run.
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import math
import re

import unreal

POSE_NAME = "A_PT_RideSit"
# Where trainer bodies and their idles live: the gray trainer (Epic's mannequin, committed) and the local packs.
TRAINER_ROOTS = ("/Game/Characters/Mannequins", "/Game/_LocalModularCharacter", "/Game/Action_Male_and_Female")
# The idle each skeleton starts from: the first match, in this order.
IDLE_HINTS = ("MM_Idle", "Idle")
# Never an idle holding something (the riding hands are empty).
IDLE_SKIP = ("pistol", "rifle", "gun", "sword", "weapon", "bow", "shield")
# Leg bones (any letter case): UE mannequin, Character Creator and Mixamo names; (thigh, shin, foot, toe) per side.
LEGS = (({"l": "thigh_l", "r": "thigh_r"}, {"l": "calf_l", "r": "calf_r"}, {"l": "foot_l", "r": "foot_r"}, {"l": "ball_l", "r": "ball_r"}),
        ({"l": "cc_basethigh_l", "r": "cc_basethigh_r"}, {"l": "cc_basecalf_l", "r": "cc_basecalf_r"}, {"l": "cc_basefoot_l", "r": "cc_basefoot_r"}, {"l": "cc_basetoebase_l", "r": "cc_basetoebase_r"}),
        ({"l": "leftupleg", "r": "rightupleg"}, {"l": "leftleg", "r": "rightleg"}, {"l": "leftfoot", "r": "rightfoot"}, {"l": "lefttoebase", "r": "righttoebase"}))
# The pose is written at this rate, the idle read by time (packs come at 24 or 30 fps).
FPS = 30
# Astride: the thigh points forward this far up from hanging (degrees) and this far out to its side; the shin hangs
# this far forward of straight down.
THIGH_LIFT, THIGH_SPREAD, SHIN_FORWARD = 78.0, 22.0, 12.0

eal = unreal.EditorAssetLibrary
ar = unreal.AssetRegistryHelpers.get_asset_registry()
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


class StageFailed(Exception):
    pass


def log(message):
    unreal.log(f"[PT] {message}")


# Quaternions as (x, y, z, w); world = parent * local (UE: the right-hand rotation applies first).
def q_mul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz)


def q_inv(q):
    return (-q[0], -q[1], -q[2], q[3])


def q_norm(q):
    n = math.sqrt(sum(c * c for c in q)) or 1.0
    return tuple(c / n for c in q)


def q_between(a, b):
    """The shortest rotation taking direction a onto direction b."""
    a, b = v_norm(a), v_norm(b)
    dot = sum(x * y for x, y in zip(a, b))
    if dot < -0.9999:
        return (1.0, 0.0, 0.0, 0.0)
    c = v_cross(a, b)
    return q_norm((c[0], c[1], c[2], 1.0 + dot))


def q_rotate(q, v):
    p = q_mul(q_mul(q, (v[0], v[1], v[2], 0.0)), q_inv(q))
    return (p[0], p[1], p[2])


def v_norm(v):
    n = math.sqrt(sum(c * c for c in v)) or 1.0
    return tuple(c / n for c in v)


def v_cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def v_sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def v_add(*vs):
    return tuple(sum(c) for c in zip(*vs))


def v_scale(v, s):
    return tuple(c * s for c in v)


def qt(transform):
    r = transform.rotation
    return (r.x, r.y, r.z, r.w)


def vt(transform):
    t = transform.translation
    return (t.x, t.y, t.z)


def find_idles():
    """{skeleton path: idle sequence} for the trainer roots."""
    found = {}
    for root in TRAINER_ROOTS:
        if not eal.does_directory_exist(root):
            continue
        flt = unreal.ARFilter(package_paths=[root], recursive_paths=True, class_paths=[unreal.TopLevelAssetPath("/Script/Engine", "AnimSequence")])
        assets = ar.get_assets(flt)
        for hint in IDLE_HINTS:
            for data in sorted(assets, key=lambda d: len(str(d.asset_name))):
                name = str(data.asset_name)
                if hint.lower() not in name.lower() or name.startswith(POSE_NAME) or any(w in name.lower() for w in IDLE_SKIP):
                    continue
                sequence = data.get_asset()
                skeleton = sequence.get_editor_property("skeleton") if sequence else None
                if skeleton is not None and skeleton.get_path_name() not in found:
                    found[skeleton.get_path_name()] = sequence
    return found


def pick_legs(names):
    """The leg bones by their real names (the skeleton's own letter case), or None."""
    real = {n.lower(): n for n in names}
    for group in LEGS:
        if all(part[s] in real for part in group[:3] for s in "lr"):
            return tuple({s: real.get(part[s], part[s]) for s in "lr"} for part in group)
    return None


def build_pose(skeleton, idle):
    pose0 = unreal.AnimPoseExtensions.get_reference_pose(skeleton)
    names = [str(n) for n in unreal.AnimPoseExtensions.get_bone_names(pose0)]
    legs = pick_legs(set(names))
    if legs is None:
        log(f"{skeleton.get_name()}: no leg bones known, no pose")
        return False
    thighs, shins, feet, toes = legs
    # The body's axes from the reference pose: up +Z, forward from the left ankle to its toe (or +Y, Epic's mannequin).
    ref = lambda bone: unreal.AnimPoseExtensions.get_ref_bone_pose(pose0, bone, unreal.AnimPoseSpaces.WORLD)
    if toes["l"] in names:
        forward = v_sub(vt(ref(toes["l"])), vt(ref(feet["l"])))
        forward = v_norm((forward[0], forward[1], 0.0))
    else:
        forward = (0.0, 1.0, 0.0)
    up = (0.0, 0.0, 1.0)
    left = v_norm(v_cross(up, forward))
    if sum(a * b for a, b in zip(left, v_sub(vt(ref(thighs["l"])), vt(ref(thighs["r"]))))) < 0:
        left = v_scale(left, -1.0)

    # One pose per skeleton, named after it (several skeletons share a folder).
    folder = skeleton.get_path_name().rsplit("/", 1)[0]
    name = f"{POSE_NAME}_{skeleton.get_name()}"
    path = f"{folder}/{name}"
    sequence = eal.load_asset(path) if eal.does_asset_exist(path) else None
    if sequence is None:
        factory = unreal.AnimSequenceFactory()
        factory.set_editor_property("target_skeleton", skeleton)
        sequence = asset_tools.create_asset(name, folder, unreal.AnimSequence, factory)
    if sequence is None:
        raise StageFailed(f"could not create {path}")

    length = unreal.AnimationLibrary.get_sequence_length(idle) or 1.0
    frames = max(1, int(round(length * FPS)))
    options = unreal.AnimPoseEvaluationOptions()
    keys = {n: ([], [], []) for n in names}
    for frame in range(frames + 1):
        # The last key repeats the first: a seamless loop.
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(idle, (frame % frames) / FPS, options)
        local = {n: unreal.AnimPoseExtensions.get_bone_pose(pose, n, unreal.AnimPoseSpaces.LOCAL) for n in names}
        world = {n: unreal.AnimPoseExtensions.get_bone_pose(pose, n, unreal.AnimPoseSpaces.WORLD) for n in names}
        rotations = {n: qt(local[n]) for n in names}
        for side, out in (("l", left), ("r", v_scale(left, -1.0))):
            thigh, shin, foot = thighs[side], shins[side], feet[side]
            hip, knee, ankle = vt(world[thigh]), vt(world[shin]), vt(world[foot])
            lift, spread = math.radians(THIGH_LIFT), math.radians(THIGH_SPREAD)
            down = (0.0, 0.0, -1.0)
            hanging = v_add(v_scale(down, math.cos(lift)), v_scale(forward, math.sin(lift)))
            wanted_thigh = v_norm(v_add(v_scale(hanging, math.cos(spread)), v_scale(out, math.sin(spread))))
            turn_thigh = q_between(v_sub(knee, hip), wanted_thigh)
            shin_now = q_rotate(turn_thigh, v_sub(ankle, knee))
            wanted_shin = v_norm(v_add(v_scale(down, math.cos(math.radians(SHIN_FORWARD))), v_scale(forward, math.sin(math.radians(SHIN_FORWARD)))))
            turn_shin = q_between(shin_now, wanted_shin)
            thigh_world = q_mul(turn_thigh, qt(world[thigh]))
            shin_world = q_mul(turn_shin, q_mul(turn_thigh, qt(world[shin])))
            parent_world = q_mul(qt(world[thigh]), q_inv(qt(local[thigh])))
            rotations[thigh] = q_norm(q_mul(q_inv(parent_world), thigh_world))
            rotations[shin] = q_norm(q_mul(q_inv(thigh_world), shin_world))
        for n in names:
            positions, rots, scales = keys[n]
            positions.append(local[n].translation)
            r = rotations[n]
            rots.append(unreal.Quat(r[0], r[1], r[2], r[3]))
            scales.append(local[n].scale3d)

    controller = sequence.get_editor_property("controller")
    controller.open_bracket(unreal.Text(f"PT {POSE_NAME}"), False)
    controller.remove_all_bone_tracks(False)
    controller.set_frame_rate(unreal.FrameRate(FPS, 1), False)
    controller.set_number_of_frames(unreal.FrameNumber(frames), False)
    for n in names:
        controller.add_bone_curve(n, False)
        positions, rots, scales = keys[n]
        if not controller.set_bone_track_keys(n, positions, rots, scales, False):
            raise StageFailed(f"{path}: keys of {n} not written")
    controller.close_bracket(False)
    sequence.set_editor_property("enable_root_motion", False)
    sequence.set_editor_property("force_root_lock", True)
    sequence.set_editor_property("loop", True)
    eal.save_asset(path, only_if_is_dirty=False)
    log(f"{path}: from {idle.get_name()}, {frames} frames, legs {thighs['l']}/{shins['l']}")
    return True


def main():
    result = "OK"
    try:
        idles = find_idles()
        if not idles:
            raise StageFailed("no trainer idle found")
        made = 0
        for skeleton_path, idle in idles.items():
            try:
                made += 1 if build_pose(eal.load_asset(skeleton_path), idle) else 0
            except Exception as failure:
                unreal.log_warning(f"[PT] {skeleton_path}: {failure}")
        if made == 0:
            raise StageFailed("no pose made")
        log(f"riding poses: {made} of {len(idles)} skeletons")
    except Exception as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
