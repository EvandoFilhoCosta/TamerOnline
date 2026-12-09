"""Move VFX material (engine basic meshes are selected by APTMoveVfxActor).

Creates only /Game/TamerOnline/VFX/Moves/M_PT_MoveVfx. The material is unlit, additive and two-sided. Custom Primitive
Data 0-2 is linear colour, 3 is opacity, and 4 is 0..1 progress. A cheap UV gradient and moving bands provide motion
without textures or Niagara.

Idempotent. Headless:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/move_vfx_assets.py" -unattended -AllowCommandletRendering
(not -nullrhi: the material must compile with a renderer.)
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

MATERIAL_DIR = "/Game/TamerOnline/VFX/Moves"
MATERIAL_PATH = f"{MATERIAL_DIR}/M_PT_MoveVfx"

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


class StageFailed(Exception):
    pass


def log(message):
    unreal.log(f"[PT] {message}")


def connect(source, output, target, name):
    if not mel.connect_material_expressions(source, output, target, name):
        raise StageFailed(f"could not connect {name}")


def cpd(material, name, index, default, x, y):
    node = mel.create_material_expression(material, unreal.MaterialExpressionScalarParameter, x, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", default)
    node.set_editor_property("use_custom_primitive_data", True)
    node.set_editor_property("primitive_data_index", index)
    return node


def build_material():
    material = eal.load_asset(MATERIAL_PATH) if eal.does_asset_exist(MATERIAL_PATH) else asset_tools.create_asset(
        "M_PT_MoveVfx", MATERIAL_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        raise StageFailed(f"could not create {MATERIAL_PATH}")
    mel.delete_all_material_expressions(material)

    red = cpd(material, "ColorR", 0, 1.0, -1100, -300)
    green = cpd(material, "ColorG", 1, 0.4, -1100, -180)
    blue = cpd(material, "ColorB", 2, 0.1, -1100, -60)
    red_green = mel.create_material_expression(material, unreal.MaterialExpressionAppendVector, -850, -220)
    connect(red, "", red_green, "A")
    connect(green, "", red_green, "B")
    colour = mel.create_material_expression(material, unreal.MaterialExpressionAppendVector, -620, -180)
    connect(red_green, "", colour, "A")
    connect(blue, "", colour, "B")

    uv = mel.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -1100, 180)
    progress = cpd(material, "Progress", 4, 0.0, -1100, 330)
    pattern = mel.create_material_expression(material, unreal.MaterialExpressionCustom, -620, 180)
    pattern.set_editor_property("code", "float2 p=UV-0.5; float radius=length(p); float band=0.62+0.38*sin((p.x+p.y-Progress*2.0)*18.0); float gradient=saturate(1.15-radius); float ring=1.0-smoothstep(0.045,0.11,abs(radius-(0.12+0.34*Progress))); return max(band*gradient*0.8,ring);")
    pattern.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    entries = []
    for input_name in ("UV", "Progress"):
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", input_name)
        entries.append(entry)
    pattern.set_editor_property("inputs", entries)
    connect(uv, "", pattern, "UV")
    connect(progress, "", pattern, "Progress")

    glow = mel.create_material_expression(material, unreal.MaterialExpressionMultiply, -300, -100)
    connect(colour, "", glow, "A")
    connect(pattern, "", glow, "B")
    if not mel.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise StageFailed("could not connect emissive colour")

    opacity = cpd(material, "Opacity", 3, 0.7, -620, 400)
    patterned_opacity = mel.create_material_expression(material, unreal.MaterialExpressionMultiply, -300, 350)
    connect(opacity, "", patterned_opacity, "A")
    connect(pattern, "", patterned_opacity, "B")
    if not mel.connect_material_property(patterned_opacity, "", unreal.MaterialProperty.MP_OPACITY):
        raise StageFailed("could not connect opacity")

    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    mel.recompile_material(material)
    errors = unreal.PTEditorLevelLibrary.get_material_compile_errors(material)
    if errors:
        raise StageFailed(f"{MATERIAL_PATH} does not compile: {errors}")
    eal.save_asset(MATERIAL_PATH, only_if_is_dirty=False)
    log(f"{MATERIAL_PATH}: unlit additive, CPD colour/opacity/progress, procedural bands")


def main():
    result = "OK"
    try:
        eal.make_directory(MATERIAL_DIR)
        build_material()
        if not eal.does_asset_exist(MATERIAL_PATH):
            raise StageFailed(f"{MATERIAL_PATH} was not written")
    except Exception as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
