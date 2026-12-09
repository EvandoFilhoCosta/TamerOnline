"""Read-only audit of every local creature model and its materials, rig, animations, and move coverage.

Headless use:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/audit_local_creatures.py" -unattended -nullrhi

The script never saves or modifies an Unreal asset. It writes only
Saved/Reports/local-creature-audit.md. The last log line is [PT] RESULT: OK or [PT] RESULT: FAILED.
"""
import csv
import math
import os
import re
import traceback

import unreal


PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
DATA_DIR = os.path.join(PROJECT_DIR, "Tools", "unreal", "data")
REPORT_DIR = os.path.join(PROJECT_DIR, "Saved", "Reports")
REPORT = os.path.join(REPORT_DIR, "local-creature-audit.md")
VISUALS_ASSET = "/Game/_LocalPlaceholder/DA_PT_LocalCreatureVisuals"
SLOTS = ("Idle", "BattleIdle", "Walk", "Run", "PhysicalMove", "SpecialMove", "Hit", "Faint", "FaintLoop", "Happy")
ANATOMY_WORDS = ("wing", "tail", "vine", "whip", "ear", "jaw", "mouth", "tongue", "fin", "leaf", "flame",
                 "arm", "hand", "leg", "foot", "head", "neck", "spine")
MOTION_WORDS = ("wing", "tail", "vine", "whip", "ear", "fin")
STIFF_PROBLEM_WORDS = ("wing", "tail", "vine", "whip")
NON_BODY_SLOT_WORDS = ("eye", "glass", "effect", "fx", "fire", "flame", "emissive", "particle")

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary


def log(message):
    unreal.log(f"[PT] {message}")


def md(value):
    return str(value).replace("|", "\\|").replace("\n", " ")


def path_of(value):
    if value is None:
        return "none"
    try:
        return str(value.get_path_name())
    except Exception:
        text = str(value)
        return text if text else "none"


def read_property(obj, prop, notes, label=None, default=None):
    """Every reflected-property read goes through this guarded function."""
    if obj is None:
        notes.append(f"could not read {label or prop}: object is missing")
        return default
    try:
        return obj.get_editor_property(prop)
    except Exception as exc:
        notes.append(f"could not read {label or prop}: {exc}")
        return default


def load_soft(value, notes, label):
    if value is None:
        return None
    if hasattr(value, "get_path_name"):
        return value
    text = str(value)
    if not text or text.lower() in ("none", "null"):
        return None
    try:
        loaded = eal.load_asset(text.split(".")[0])
        if loaded is None:
            notes.append(f"could not read {label}: asset {text} did not load")
        return loaded
    except Exception as exc:
        notes.append(f"could not read {label}: {exc}")
        return None


def enum_text(value):
    """An Unreal enum value's own name: "<PTCreatureAnimSlot.BATTLE_IDLE: 1>" and "PTCreatureAnimSlot.BATTLE_IDLE" are BATTLE_IDLE."""
    name = getattr(value, "name", None)
    if isinstance(name, str) and name:
        return name
    match = re.search(r"\.([A-Za-z0-9_]+)(?::|>|$)", str(value))
    return match.group(1) if match else str(value)


def enum_name(value):
    text = enum_text(value).replace("_", "").lower()
    for slot in SLOTS:
        if slot.lower() == text:
            return slot
    return enum_text(value)


def read_csv(name):
    with open(os.path.join(DATA_DIR, name), encoding="utf-8-sig", newline="") as source:
        return list(csv.DictReader(source))


def get_map_value(mapping, key):
    if mapping is None:
        return None
    for candidate in (key, str(key)):
        try:
            if candidate in mapping:
                return mapping[candidate]
        except Exception:
            pass
    for found_key, value in getattr(mapping, "items", lambda: [])():
        if str(found_key).lower() == str(key).lower():
            return value
    return None


def mesh_counts(mesh, notes):
    result = {"vertices": None, "triangles": None, "lods": None}
    direct_calls = {
        "vertices": (("get_num_vertices", (0,)), ("get_number_vertices", (0,))),
        "triangles": (("get_num_triangles", (0,)), ("get_number_triangles", (0,))),
        "lods": (("get_num_lods", ()), ("get_lod_count", ())),
    }
    for metric, candidates in direct_calls.items():
        for name, arguments in candidates:
            function = getattr(mesh, name, None)
            if function is None:
                continue
            try:
                result[metric] = int(function(*arguments))
                break
            except Exception:
                continue
    libraries = []
    for name in ("EditorSkeletalMeshLibrary",):
        library = getattr(unreal, name, None)
        if library is not None:
            libraries.append(library)
    subsystem_type = getattr(unreal, "SkeletalMeshEditorSubsystem", None)
    if subsystem_type is not None:
        try:
            libraries.append(unreal.get_editor_subsystem(subsystem_type))
        except Exception as exc:
            notes.append(f"could not read SkeletalMeshEditorSubsystem: {exc}")
    calls = {
        "vertices": ("get_num_vertices", "get_number_vertices"),
        "triangles": ("get_num_triangles", "get_number_triangles"),
        "lods": ("get_lod_count", "get_num_lods"),
    }
    for metric, names in calls.items():
        if result[metric] is not None:
            continue
        for library in libraries:
            for name in names:
                function = getattr(library, name, None)
                if function is None:
                    continue
                try:
                    result[metric] = int(function(mesh, 0) if metric != "lods" else function(mesh))
                    break
                except Exception:
                    continue
            if result[metric] is not None:
                break
        if result[metric] is None:
            notes.append(f"could not read {metric}: no compatible UE 5.x skeletal-mesh editor API was available")
    return result


def mesh_bounds(mesh, notes):
    try:
        extent = mesh.get_bounds().box_extent
        return (2.0 * extent.x, 2.0 * extent.y, 2.0 * extent.z)
    except Exception as exc:
        notes.append(f"could not read bounds: {exc}")
        return None


def skeleton_and_bones(mesh, notes):
    skeleton = read_property(mesh, "skeleton", notes, "mesh skeleton")
    if skeleton is None:
        return None, [], []
    try:
        pose = unreal.AnimPoseExtensions.get_reference_pose(skeleton)
        bones = [str(name) for name in unreal.AnimPoseExtensions.get_bone_names(pose)]
    except Exception as exc:
        notes.append(f"could not read bone names: {exc}")
        bones = []
    interesting = [name for name in bones if any(word in name.lower() for word in ANATOMY_WORDS)]
    return skeleton, bones, interesting


def mesh_materials(mesh, overrides, notes):
    raw = read_property(mesh, "materials", notes, "mesh materials", []) or []
    rows = []
    for index, item in enumerate(raw):
        item_notes = []
        slot = read_property(item, "material_slot_name", item_notes, f"material slot {index} name", f"slot {index}")
        material = overrides[index] if index < len(overrides) and overrides[index] is not None else None
        if material is None:
            material = read_property(item, "material_interface", item_notes, f"material slot {index} material")
        material = load_soft(material, item_notes, f"material slot {index}")
        rows.append((index, str(slot), material, item_notes))
    if not rows and overrides:
        rows = [(index, f"slot {index}", load_soft(value, notes, f"material override {index}"), [])
                for index, value in enumerate(overrides)]
    return rows


def material_chain(material, notes):
    chain, seen, current = [], set(), material
    while current is not None and path_of(current) not in seen:
        chain.append(path_of(current))
        seen.add(path_of(current))
        if "MaterialInstance" not in current.get_class().get_name():
            break
        current = read_property(current, "parent", notes, f"parent of {path_of(current)}")
    return chain, current


def material_mode(master, notes):
    if master is None:
        return "unknown", "unknown"
    blend = read_property(master, "blend_mode", notes, f"blend mode of {path_of(master)}", "unknown")
    shading = read_property(master, "shading_model", notes, f"shading model of {path_of(master)}", None)
    if shading is None:
        shading = read_property(master, "shading_models", notes, f"shading models of {path_of(master)}", "unknown")
    return enum_text(blend), enum_text(shading)


def texture_value(material, name):
    functions = ("get_material_instance_texture_parameter_value", "get_material_default_texture_parameter_value")
    for function_name in functions:
        function = getattr(mel, function_name, None)
        if function is None:
            continue
        try:
            value = function(material, name)
            if isinstance(value, tuple):
                value = value[-1] if value and isinstance(value[-1], unreal.Texture) else None
            if value is not None:
                return value
        except Exception:
            continue
    return None


def texture_parameters(material, notes):
    try:
        names = list(mel.get_texture_parameter_names(material))
    except Exception as exc:
        notes.append(f"could not read texture parameters of {path_of(material)}: {exc}")
        return []
    result = []
    for raw_name in names:
        name = str(raw_name)
        texture = texture_value(material, raw_name)
        size = None
        if texture is not None:
            try:
                size = (int(texture.blueprint_get_size_x()), int(texture.blueprint_get_size_y()))
            except Exception as exc:
                notes.append(f"could not read texture size for {name}: {exc}")
        texture_path = path_of(texture)
        is_default = texture is None or texture_path.startswith("/Engine/")
        compression = None
        if texture is not None and not is_default:
            try:
                compression = enum_text(texture.get_editor_property("compression_settings"))
            except Exception as exc:
                notes.append(f"could not read texture compression for {name}: {exc}")
        result.append((name, texture_path, size, is_default, compression))
    return result


def clip_details(clip, mesh_skeleton, notes, label):
    if clip is None:
        return None
    length = None
    try:
        length = float(clip.get_play_length())
    except Exception as exc:
        notes.append(f"could not read {label} length: {exc}")
    frames = read_property(clip, "number_of_sampled_keys", notes, f"{label} number of frames")
    if frames is None:
        model = read_property(clip, "data_model", notes, f"{label} data model")
        frames = read_property(model, "number_of_frames", notes, f"{label} number of frames") if model else None
    clip_skeleton = read_property(clip, "skeleton", notes, f"{label} skeleton")
    root_motion = read_property(clip, "enable_root_motion", notes, f"{label} root motion")
    same = clip_skeleton is not None and mesh_skeleton is not None and path_of(clip_skeleton) == path_of(mesh_skeleton)
    return {"path": path_of(clip), "length": length, "frames": frames, "same": same, "root": root_motion}


def quaternion_angle(a, b):
    dot = abs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w)
    return math.degrees(2.0 * math.acos(max(-1.0, min(1.0, dot))))


def bone_moves(clip, bone, notes, label):
    if clip is None:
        return None, "not measured (clip missing)"
    try:
        length = float(clip.get_play_length())
        options = unreal.AnimPoseEvaluationOptions()
        transforms = []
        for fraction in (0.0, 0.25, 0.5, 0.75, 1.0):
            pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(clip, length * fraction, options)
            transforms.append(unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.LOCAL))
        first = transforms[0]
        moved = any((item.translation - first.translation).length() > 0.01 or
                    quaternion_angle(item.rotation, first.rotation) > 0.1 or
                    (item.scale3d - first.scale3d).length() > 0.0001 for item in transforms[1:])
        return moved, "moves" if moved else "does not move"
    except Exception as exc:
        notes.append(f"could not read {label} bone motion for {bone}: {exc}")
        return None, "not measured (pose API unavailable or track could not be evaluated)"


def build_data():
    species = sorted(read_csv("species.csv"), key=lambda row: int(row["species_id"]))
    moves = {int(row["move_id"]): row for row in read_csv("moves.csv")}
    learned = {}
    for row in read_csv("species_moves.csv"):
        learned.setdefault(int(row["species_id"]), []).append(row)
    return species, moves, learned


def resolve_animations(archetypes, archetype_key, notes):
    expected = f"DA_PT_Archetype_{archetype_key}"
    animations = get_map_value(archetypes, expected) or get_map_value(archetypes, archetype_key)
    if animations is None:
        return None, {}, {}
    slots = read_property(animations, "slots", notes, f"{expected} slots", []) or []
    slot_map = {}
    for index, entry in enumerate(slots):
        slot = read_property(entry, "slot", notes, f"{expected} slot entry {index} name")
        animation = read_property(entry, "animation", notes, f"{expected} slot entry {index} animation")
        slot_map[enum_name(slot)] = load_soft(animation, notes, f"{expected} {enum_name(slot)}")
    families_raw = read_property(animations, "move_families", notes, f"{expected} family map", {}) or {}
    families = {str(key): load_soft(value, notes, f"{expected} family {key}") for key, value in families_raw.items()}
    return expected, slot_map, families


def precompute(species_rows, visuals_species, archetypes):
    resolved, uses = {}, {}
    for row in species_rows:
        species_id = int(row["species_id"])
        notes = []
        try:
            visual = get_map_value(visuals_species, species_id)
            if visual is None:
                resolved[species_id] = (None, None, {}, {}, notes)
                continue
            archetype_name, slots, families = resolve_animations(archetypes, row["archetype"], notes)
            resolved[species_id] = (visual, archetype_name, slots, families, notes)
            for clip in list(slots.values()) + list(families.values()):
                if clip is not None:
                    uses.setdefault(path_of(clip), set()).add(row["key"])
        except Exception:
            notes.append("could not read species animation mappings: " + traceback.format_exc().strip().replace("\n", " | "))
            resolved[species_id] = (get_map_value(visuals_species, species_id), None, {}, {}, notes)
    return resolved, uses


def audit_species(row, resolved, clip_uses, move_rows, moves):
    species_id, key = int(row["species_id"]), row["key"]
    visual, archetype_name, slots, families, notes = resolved
    lines = [f"## {species_id} — {key}", ""]
    problems = []
    if visual is None:
        lines += ["**no local model**", ""]
        return lines, {"species": key, "model": "no", "triangles": "—", "problems": ["no local model"]}

    mesh = load_soft(read_property(visual, "mesh", notes, "species mesh"), notes, "species mesh")
    scale = read_property(visual, "scale", notes, "visual scale")
    anim_class = read_property(visual, "anim_class", notes, "animation class")
    overrides_raw = read_property(visual, "materials", notes, "material overrides", []) or []
    overrides = [load_soft(value, notes, f"material override {index}") for index, value in enumerate(overrides_raw)]
    if mesh is None:
        problems.append("the local entry has no skeletal mesh")
        lines += [f"- Entry: yes; visual scale: `{scale}`; animation class: `{path_of(anim_class)}`",
                  "- **PROBLEM:** the local entry has no skeletal mesh", ""]
        lines += [f"- Note: {note}" for note in notes]
        return lines, {"species": key, "model": "entry only", "triangles": "—", "problems": problems}

    counts = mesh_counts(mesh, notes)
    bounds = mesh_bounds(mesh, notes)
    skeleton, bones, interesting = skeleton_and_bones(mesh, notes)
    bounds_text = "not measured" if bounds is None else " × ".join(f"{value:.1f}" for value in bounds)
    lines += ["### Mesh", "", f"- Path: `{path_of(mesh)}`", f"- LOD0: vertices `{counts['vertices'] if counts['vertices'] is not None else 'not measured'}`, triangles `{counts['triangles'] if counts['triangles'] is not None else 'not measured'}`",
              f"- LODs: `{counts['lods'] if counts['lods'] is not None else 'not measured'}`",
              f"- Bounds size: `{bounds_text} cm`; entry visual scale: `{scale}`",
              f"- Skeleton: `{path_of(skeleton)}`; bones: `{len(bones) if bones else 'not measured'}`",
              f"- Animation-worthy bones: {', '.join(f'`{name}`' for name in interesting) if interesting else 'none found or not measured'}", ""]

    lines += ["### Materials", "", "| Slot | Material | Parent chain | Blend / shading | Texture parameters |", "|---|---|---|---|---|"]
    masters, texture_areas = set(), []
    for index, slot, material, item_notes in mesh_materials(mesh, overrides, notes):
        notes.extend(item_notes)
        slot_problems = []
        if material is None:
            slot_problems.append(f"material slot {slot} has no material")
            lines.append(f"| {md(slot)} | none | — | — | — |")
            problems += slot_problems
            continue
        chain, master = material_chain(material, notes)
        master_path = path_of(master)
        masters.add(master_path)
        blend, shading = material_mode(master, notes)
        textures = texture_parameters(material, notes)
        texture_text = []
        base_parameters = []
        for name, texture_path, size, is_default, compression in textures:
            size_text = "unknown" if size is None else f"{size[0]}×{size[1]}"
            texture_text.append(f"{name}: `{texture_path}` ({size_text}; {'default/missing' if is_default else 'asset'})")
            lowered = name.lower().replace("_", "")
            if any(word in lowered for word in ("basecolor", "albedo", "diffuse")):
                base_parameters.append((name, is_default))
                # A blue picture is taken for a normal map by the importer; BC5 then drops blue (fix_local_creature_textures.py).
                if compression and "NORMALMAP" in compression:
                    slot_problems.append(f"material slot {slot} colour texture is compressed as a normal map (shows the wrong colour)")
            if size and not is_default and not any(word in slot.lower() for word in NON_BODY_SLOT_WORDS):
                texture_areas.append((size[0] * size[1], slot, name, size))
        is_engine_default = path_of(material).startswith("/Engine/") or master_path.startswith("/Engine/EngineMaterials/Default")
        if is_engine_default:
            slot_problems.append(f"material slot {slot} uses the engine default material")
        # M_PT_Creature is masked on purpose: its Fade (CPD 3) is a dither, not a translucency.
        project_master = master_path.startswith("/Game/TamerOnline/Materials/Creatures/M_PT_Creature")
        if not project_master and not any(word in slot.lower() for word in NON_BODY_SLOT_WORDS) and any(word in blend.lower() for word in ("translucent", "masked")):
            slot_problems.append(f"body material slot {slot} uses {blend} blending")
        if not base_parameters or all(is_default for _, is_default in base_parameters):
            slot_problems.append(f"material slot {slot} has no usable base-colour texture")
        problems += slot_problems
        issue_text = "<br>**PROBLEM:** " + "; ".join(slot_problems) if slot_problems else ""
        lines.append(f"| {md(slot)} | `{path_of(material)}` | {' → '.join(f'`{part}`' for part in chain)} | {md(blend)} / {md(shading)} | {md('; '.join(texture_text) if texture_text else 'none found')}{issue_text} |")
    if len(masters) > 1:
        problems.append("material slots use different master materials, so their colours may not match")
    if len(texture_areas) > 1:
        smallest, largest = min(texture_areas), max(texture_areas)
        if smallest[0] and largest[0] / smallest[0] >= 4.0:
            problems.append(f"material texture sizes differ sharply ({smallest[3][0]}×{smallest[3][1]} versus {largest[3][0]}×{largest[3][1]})")
    lines += [f"- **PROBLEM:** {problem}" for problem in problems if "master material" in problem or "sizes differ" in problem]
    lines.append("")

    lines += ["### Animation", "", f"- Resolved local archetype: `{archetype_name or 'missing'}`; entry animation class: `{path_of(anim_class)}`",
              "", "| Mapping | Clip | Length | Frames | Same skeleton | Root motion |", "|---|---|---:|---:|---|---|"]
    clip_details_by_slot = {}
    for slot in SLOTS:
        clip = slots.get(slot)
        details = clip_details(clip, skeleton, notes, slot)
        clip_details_by_slot[slot] = details
        if details is None:
            problems.append(f"animation slot {slot} has no clip")
            lines.append(f"| slot {slot} | missing | — | — | — | — |")
        else:
            if not details["same"]:
                problems.append(f"animation slot {slot} uses a clip from another skeleton")
            lines.append(f"| slot {slot} | `{details['path']}` | {details['length'] if details['length'] is not None else 'not measured'} | {details['frames'] if details['frames'] is not None else 'not measured'} | {'yes' if details['same'] else 'no'} | {details['root'] if details['root'] is not None else 'not measured'} |")
    for family in sorted(families):
        details = clip_details(families[family], skeleton, notes, f"family {family}")
        if details is None:
            lines.append(f"| family {md(family)} | missing | — | — | — | — |")
        else:
            if not details["same"]:
                problems.append(f"animation family {family} uses a clip from another skeleton")
            lines.append(f"| family {md(family)} | `{details['path']}` | {details['length'] if details['length'] is not None else 'not measured'} | {details['frames'] if details['frames'] is not None else 'not measured'} | {'yes' if details['same'] else 'no'} | {details['root'] if details['root'] is not None else 'not measured'} |")

    motion_bones = [bone for bone in interesting if any(word in bone.lower() for word in MOTION_WORDS)
                    and not re.search(r"_mesh|_lod\d|_end$", bone.lower())]
    lines += ["", "#### Idle/walk anatomy motion", ""]
    if not motion_bones:
        lines.append("- No wing, tail, vine, whip, ear, or fin bones were found (or bone names could not be read).")
    for bone in motion_bones:
        idle_moved, idle_text = bone_moves(slots.get("Idle"), bone, notes, "Idle")
        walk_moved, walk_text = bone_moves(slots.get("Walk"), bone, notes, "Walk")
        lines.append(f"- `{bone}`: idle **{idle_text}**; walk **{walk_text}**")
        if any(word in bone.lower() for word in STIFF_PROBLEM_WORDS) and idle_moved is False and walk_moved is False:
            problems.append(f"{bone} stays stiff in both idle and walk")
    copied_for_species = []
    for clip in list(slots.values()) + list(families.values()):
        if clip is not None and len(clip_uses.get(path_of(clip), set())) > 3:
            copied_for_species.append(path_of(clip))
    for clip_path in sorted(set(copied_for_species)):
        problems.append(f"clip {clip_path} is copied across more than three species")
    lines.append("")

    lines += ["### Moves", ""]
    known_families = {str(family).lower() for family in families}
    if not move_rows:
        lines.append("- No moves in species_moves.csv.")
    else:
        for learned in move_rows:
            move = moves.get(int(learned["move_id"]))
            if move is None:
                lines.append(f"- Unknown move id `{learned['move_id']}` (could not join moves.csv).")
                continue
            family = move.get("anim_family", "").strip()
            covered = family.lower() in known_families if family else True
            fallback = "family clip present" if covered else f"missing family clip; falls back to {move.get('anim_slot', 'PhysicalMove/SpecialMove')}"
            lines.append(f"- {move['key']} — family `{family or 'none'}`: {fallback}")
    missing_families = sorted({moves[int(item["move_id"])].get("anim_family", "").strip() for item in move_rows
                               if int(item["move_id"]) in moves and moves[int(item["move_id"])].get("anim_family", "").strip()
                               and moves[int(item["move_id"])].get("anim_family", "").strip().lower() not in known_families})
    if missing_families:
        problems.append("move families without dedicated clips: " + ", ".join(missing_families))
    if problems:
        lines += ["", "### Problems", ""] + [f"- **PROBLEM:** {problem}" for problem in problems]
    if notes:
        lines += ["", "### Measurement notes", ""] + [f"- {note}" for note in dict.fromkeys(notes)]
    lines.append("")
    return lines, {"species": key, "model": "yes", "triangles": counts["triangles"] if counts["triangles"] is not None else "not measured", "problems": problems}


def make_report():
    species_rows, moves, learned = build_data()
    lines = ["# Local creature audit", "", "Read-only audit of the machine-local placeholder assets. No asset was saved or modified.", ""]
    if not eal.does_asset_exist(VISUALS_ASSET):
        visuals_species, archetypes = {}, {}
        lines += [f"> `{VISUALS_ASSET}` does not exist on this machine. Every species is reported as having no local model.", ""]
    else:
        asset_notes = []
        visuals = eal.load_asset(VISUALS_ASSET)
        visuals_species = read_property(visuals, "species", asset_notes, "local visuals species map", {}) or {}
        archetypes = read_property(visuals, "archetypes", asset_notes, "local visuals archetype map", {}) or {}
        lines += [f"> Asset-level note: {note}" for note in asset_notes]
        if asset_notes:
            lines.append("")
    resolved, clip_uses = precompute(species_rows, visuals_species, archetypes)
    summaries = []
    for row in species_rows:
        try:
            section, summary = audit_species(row, resolved[int(row["species_id"])], clip_uses,
                                             learned.get(int(row["species_id"]), []), moves)
        except Exception:
            failure = traceback.format_exc()
            section = [f"## {row['species_id']} — {row['key']}", "",
                       "- **PROBLEM:** this species could not be audited; the audit continued.", "", "```text",
                       failure.rstrip(), "```", ""]
            summary = {"species": row["key"], "model": "audit failed", "triangles": "—",
                       "problems": ["this species could not be audited"]}
        lines += section
        summaries.append(summary)
    lines += ["# Summary", "", "| Species | Has model | LOD0 triangles | Problems | Three most important problems |",
              "|---|---|---:|---:|---|"]
    for summary in summaries:
        important = summary["problems"][:3]
        lines.append(f"| {md(summary['species'])} | {summary['model']} | {summary['triangles']} | {len(summary['problems'])} | {md('; '.join(important) if important else 'none detected')} |")
    lines += ["", "## Copied clips", ""]
    copied = [(path, names) for path, names in clip_uses.items() if len(names) > 1]
    if copied:
        for path, names in sorted(copied):
            marker = " **PROBLEM: used by more than three species**" if len(names) > 3 else ""
            lines.append(f"- `{path}` → {', '.join(sorted(names))}{marker}")
    else:
        lines.append("- None.")
    return "\n".join(lines) + "\n"


def main():
    result = "FAILED"
    try:
        report = make_report()
        os.makedirs(REPORT_DIR, exist_ok=True)
        with open(REPORT, "w", encoding="utf-8") as output:
            output.write(report)
        log(f"report: {REPORT}")
        result = "OK"
    except Exception:
        failure = traceback.format_exc()
        unreal.log_error("[PT] " + failure)
        try:
            os.makedirs(REPORT_DIR, exist_ok=True)
            with open(REPORT, "w", encoding="utf-8") as output:
                output.write("# Local creature audit\n\n**Audit failed before completion.**\n\n```text\n" + failure + "```\n")
        except Exception:
            unreal.log_error("[PT] could not write failure report:\n" + traceback.format_exc())
    log(f"RESULT: {result}")


main()
