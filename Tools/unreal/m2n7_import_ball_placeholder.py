"""M2 night block 7: imports the placeholder ball model into /Game/_LocalPlaceholder (LOCAL ONLY).

The model is third-party: it stays on this machine. /Content/_LocalPlaceholder/ and the external folder are
git-ignored and never cooked; nothing committed references them (docs/pipeline/external-art.md). No screenshots.

Idempotent. Run m2s4_creature_assets.py and m2s3_import_placeholders.py first, with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m2n7_import_ball_placeholder.py" -unattended -nullrhi
or in the editor (Output Log > Python): py "C:/games/TamerOnline/Tools/unreal/m2n7_import_ball_placeholder.py"

- Finds the ball zip under the external folder (PT_EXTERNAL_ART), extracts the standard ball's FBX, color and normal.
- Imports it as a static mesh (SM_Ball), one M_PT_Creature instance on every slot (MI_Ball).
- Writes BallMesh and BallScale on DA_PT_LocalCreatureVisuals (APTBallFx uses them; without them, the Blueprint's sphere).
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import glob
import os
import zipfile

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
EXTERNAL_DIR = os.environ.get("PT_EXTERNAL_ART") or "C:/games/TamerOnline/docs/TamerOnline_Externos/criaturas"
WORK_DIR = os.path.join(PROJECT_DIR, "Saved", "PlaceholderImport", "Ball")
ZIP_PATTERN = "*CaptureOrbs*.zip"
# Members of the zip, by base name: the standard ball.
FBX_NAME = "ob0204_00_monsterball.fbx"
COLOR_NAME = "ob0204_00_obj_00_alb (Composite_AO).png"
NORMAL_NAME = "ob0204_00_obj_00_nrm.png"

ROOT = "/Game/_LocalPlaceholder"
BALLS_DIR = f"{ROOT}/Balls"
MESH = f"{BALLS_DIR}/SM_Ball"
MATERIAL = f"{BALLS_DIR}/MI_Ball"
CREATURE_MATERIAL = "/Game/TamerOnline/Materials/Creatures/M_PT_Creature"
VISUALS_ASSET = f"{ROOT}/DA_PT_LocalCreatureVisuals"  # = UPTLocalCreatureVisuals::AssetPath
BALL_DIAMETER = 14.0  # cm, in the hand (the committed sphere of m2n7_ball_assets.py is the same size)

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def load(path):
    return eal.load_asset(path) if eal.does_asset_exist(path) else None


def extract():
    found = sorted(glob.glob(os.path.join(EXTERNAL_DIR, "**", ZIP_PATTERN), recursive=True))
    if not found:
        raise StageFailed(f"no zip matches {ZIP_PATTERN} under {EXTERNAL_DIR} (set PT_EXTERNAL_ART to the folder)")
    os.makedirs(WORK_DIR, exist_ok=True)
    wanted = {FBX_NAME: "ball.fbx", COLOR_NAME: "T_Ball_alb.png", NORMAL_NAME: "T_Ball_nrm.png"}
    out = {}
    with zipfile.ZipFile(found[0]) as archive:
        for member in archive.namelist():
            target = wanted.get(os.path.basename(member))
            if target:
                path = os.path.join(WORK_DIR, target)
                with archive.open(member) as source, open(path, "wb") as dest:
                    dest.write(source.read())
                out[target] = path
    missing = sorted(set(wanted.values()) - set(out))
    if missing:
        raise StageFailed(f"{found[0]} lacks {missing}")
    return out


def import_static(fbx_path):
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("import_animations", False)
    mesh_data = ui.get_editor_property("static_mesh_import_data")
    mesh_data.set_editor_property("combine_meshes", True)
    mesh_data.set_editor_property("auto_generate_collision", False)

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", fbx_path)
    task.set_editor_property("destination_path", BALLS_DIR)
    task.set_editor_property("destination_name", "SM_Ball")
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", ui)
    asset_tools.import_asset_tasks([task])
    mesh = load(MESH)
    if not isinstance(mesh, unreal.StaticMesh):
        made = [str(path) for path in task.get_editor_property("imported_object_paths")]
        raise StageFailed(f"import of {fbx_path} as a static mesh {MESH} failed (imported: {made})")
    return mesh


def import_texture(path, name, normal):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", BALLS_DIR)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    asset_tools.import_asset_tasks([task])
    texture = load(f"{BALLS_DIR}/{name}")
    if texture is None:
        raise StageFailed(f"import of {path} failed")
    texture.set_editor_property("srgb", not normal)
    if normal:
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
    eal.save_asset(f"{BALLS_DIR}/{name}", only_if_is_dirty=False)
    return texture


def build_material(color, normal):
    master = load(CREATURE_MATERIAL)
    if master is None:
        raise StageFailed(f"{CREATURE_MATERIAL} not found: run Tools/unreal/m2s4_creature_assets.py first")
    instance = load(MATERIAL) or asset_tools.create_asset("MI_Ball", BALLS_DIR, unreal.MaterialInstanceConstant,
                                                          unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(instance, master)
    mel.set_material_instance_texture_parameter_value(instance, "BaseColor", color)
    mel.set_material_instance_texture_parameter_value(instance, "Normal", normal)
    mel.set_material_instance_scalar_parameter_value(instance, "Roughness", 0.35)
    mel.update_material_instance(instance)
    eal.save_asset(MATERIAL, only_if_is_dirty=False)
    return instance


def main():
    result = "OK"
    try:
        visuals = load(VISUALS_ASSET)
        if visuals is None:
            raise StageFailed(f"{VISUALS_ASSET} not found: run Tools/unreal/m2s3_import_placeholders.py first")
        files = extract()
        eal.make_directory(BALLS_DIR)
        mesh = import_static(files["ball.fbx"])
        material = build_material(import_texture(files["T_Ball_alb.png"], "T_Ball_alb", False),
                                  import_texture(files["T_Ball_nrm.png"], "T_Ball_nrm", True))
        slots = len(mesh.get_editor_property("static_materials"))
        for index in range(slots):
            mesh.set_material(index, material)
        eal.save_asset(MESH, only_if_is_dirty=False)

        extent = mesh.get_bounds().box_extent
        diameter = 2.0 * max(extent.x, extent.y, extent.z)
        if diameter <= 0.0:
            raise StageFailed(f"{MESH} has no size")
        scale = BALL_DIAMETER / diameter
        visuals.set_editor_property("ball_mesh", mesh)
        visuals.set_editor_property("ball_scale", scale)
        eal.save_asset(VISUALS_ASSET, only_if_is_dirty=False)
        log(f"{MESH}: {slots} material slot(s), {diameter:.1f} cm wide -> BallScale {scale:.3f} ({BALL_DIAMETER:.0f} cm)")
    except StageFailed as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
