"""M4 move shapes: the material of the mark on the ground (APTTelegraphFx). Idempotent; run headless or in the editor.

M_PT_Telegraph (/Game/TamerOnline/Materials/Combat):
- unlit, Masked: Emissive = Color x Intensity; OpacityMask = DitherTemporalAA(Opacity). A dithered mask instead of
  translucency: no sorting and no translucent overdraw (budgets.md), and it looks like a see-through red on the ground;
- Custom Primitive Data index 0 = Opacity (0..1), written by APTTelegraphFx (the outline is fainter than the fill).

The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

MATERIAL_DIR = "/Game/TamerOnline/Materials/Combat"
TELEGRAPH_MATERIAL = f"{MATERIAL_DIR}/M_PT_Telegraph"
OPACITY_CPD_INDEX = 0  # = OpacityCpdIndex in PTTelegraphFx.cpp
TELEGRAPH_COLOR = unreal.LinearColor(1.0, 0.1, 0.06, 1.0)  # danger red (arte.md: red = hostile)
TELEGRAPH_INTENSITY = 2.0

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


DITHER_FUNCTION = "/Engine/Functions/Engine_MaterialFunctions02/Utility/DitherTemporalAA"


def dither_mask(material, source, x, y):
    """OpacityMask = DitherTemporalAA(source): the engine's material function (a call node, not an expression class)."""
    function = unreal.load_asset(DITHER_FUNCTION)
    if function is None:
        raise StageFailed(f"{DITHER_FUNCTION} not found")
    call = mel.create_material_expression(material, unreal.MaterialExpressionMaterialFunctionCall, x, y)
    call.set_editor_property("material_function", function)
    if not any(mel.connect_material_expressions(source, "", call, name) for name in ("Alpha Threshold", "AlphaThreshold", "Alpha Threshold (S)")):
        raise StageFailed("could not connect DitherTemporalAA's Alpha Threshold input")
    if not mel.connect_material_property(call, "", unreal.MaterialProperty.MP_OPACITY_MASK):
        raise StageFailed("could not connect DitherTemporalAA to the opacity mask")
    return call


def build_telegraph_material():
    material = eal.load_asset(TELEGRAPH_MATERIAL) if eal.does_asset_exist(TELEGRAPH_MATERIAL) else None
    if material is None:
        material = asset_tools.create_asset("M_PT_Telegraph", MATERIAL_DIR, unreal.Material, unreal.MaterialFactoryNew())
        if material is None:
            raise StageFailed(f"could not create {TELEGRAPH_MATERIAL}")
        log(f"created {TELEGRAPH_MATERIAL}")
    mel.delete_all_material_expressions(material)

    color = mel.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -700, -100)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", TELEGRAPH_COLOR)
    intensity = mel.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -700, 100)
    intensity.set_editor_property("parameter_name", "Intensity")
    intensity.set_editor_property("default_value", TELEGRAPH_INTENSITY)
    glow = mel.create_material_expression(material, unreal.MaterialExpressionMultiply, -400, 0)
    mel.connect_material_expressions(color, "", glow, "A")
    mel.connect_material_expressions(intensity, "", glow, "B")
    mel.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    opacity = mel.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -700, 300)
    opacity.set_editor_property("parameter_name", "Opacity")
    opacity.set_editor_property("default_value", 0.4)
    opacity.set_editor_property("use_custom_primitive_data", True)
    opacity.set_editor_property("primitive_data_index", OPACITY_CPD_INDEX)
    dither_mask(material, opacity, -400, 300)

    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    mel.recompile_material(material)
    eal.save_asset(TELEGRAPH_MATERIAL, only_if_is_dirty=False)
    log(f"{TELEGRAPH_MATERIAL}: unlit masked, dithered Opacity from CPD {OPACITY_CPD_INDEX}")


def main():
    result = "OK"
    try:
        eal.make_directory(MATERIAL_DIR)
        build_telegraph_material()
        if not eal.does_asset_exist(TELEGRAPH_MATERIAL):
            raise StageFailed(f"{TELEGRAPH_MATERIAL} was not written")
    except StageFailed as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
