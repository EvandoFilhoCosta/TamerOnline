"""The user's night block 5 (2026-10-03, ADR-020): the yellow outline of usable things on PC Medium+.

Run headless with a real RHI (no -nullrhi: the compile check needs shaders), editor closed:
  UnrealEditor-Cmd.exe TamerOnline.uproject -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m2b5_outline.py" -unattended

M_PT_Outline (/Game/TamerOnline/Materials/PostProcess): a post-process material. Highlighted interactables write Custom
Stencil = 1 (r.CustomDepth=3); where the pixel itself has no stencil but a neighbor THICKNESS pixels away does, the
scene color is replaced by OUTLINE_COLOR. UPTInteractionSettings::OutlineMaterial points here; the local player's
camera adds it as a blendable only on desktop with sg.PostProcessQuality >= OutlineMinQuality (ADR-020). Mobile and Low
keep the cheap rim of M_PT_Prop (CPD Highlight, ADR-014).
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

MATERIAL_DIR = "/Game/TamerOnline/Materials/PostProcess"
OUTLINE_MATERIAL = f"{MATERIAL_DIR}/M_PT_Outline"
OUTLINE_COLOR = unreal.LinearColor(1.0, 0.82, 0.1, 1.0)  # warm yellow (the user's choice, 2026-10-03)
THICKNESS = 2.0  # pixels

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def enum_value(enum, *names):
    for name in names:
        if hasattr(enum, name):
            return getattr(enum, name)
    raise StageFailed(f"{enum.__name__} has none of {names}")


def build():
    if eal.does_asset_exist(OUTLINE_MATERIAL):
        material = eal.load_asset(OUTLINE_MATERIAL)
    else:
        eal.make_directory(MATERIAL_DIR)
        material = asset_tools.create_asset("M_PT_Outline", MATERIAL_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        raise StageFailed(f"could not create {OUTLINE_MATERIAL}")
    mel.delete_all_material_expressions(material)
    material.set_editor_property("material_domain", enum_value(unreal.MaterialDomain, "MD_POST_PROCESS"))
    material.set_editor_property("blendable_location", enum_value(unreal.BlendableLocation, "BL_SCENE_COLOR_AFTER_TONEMAPPING", "BL_AFTER_TONEMAPPING"))

    def expr(cls, x, y):
        return mel.create_material_expression(material, cls, x, y)

    def connect(a, a_out, b, b_in):
        if not mel.connect_material_expressions(a, a_out, b, b_in):
            raise StageFailed(f"could not connect {a.get_name()}.{a_out} -> {b.get_name()}.{b_in}")

    def binary(cls, a, b, x, y):
        node = expr(cls, x, y)
        connect(a, "", node, "A")
        connect(b, "", node, "B")
        return node

    stencil_id = enum_value(unreal.SceneTextureId, "PPI_CUSTOM_STENCIL")
    color_id = enum_value(unreal.SceneTextureId, "PPI_POST_PROCESS_INPUT0")

    screen = expr(unreal.MaterialExpressionScreenPosition, -1600, 0)
    view_size = expr(unreal.MaterialExpressionViewSize, -1600, 200)
    one = expr(unreal.MaterialExpressionConstant, -1600, 350)
    one.set_editor_property("r", 1.0)
    texel = binary(unreal.MaterialExpressionDivide, one, view_size, -1350, 250)

    def stencil_at(dx, dy, y):
        if dx == 0 and dy == 0:
            uv = screen
        else:
            offset = expr(unreal.MaterialExpressionConstant2Vector, -1350, y)
            offset.set_editor_property("r", dx * THICKNESS)
            offset.set_editor_property("g", dy * THICKNESS)
            shift = binary(unreal.MaterialExpressionMultiply, texel, offset, -1100, y)
            uv = expr(unreal.MaterialExpressionAdd, -900, y)
            connect(screen, "ViewportUV", uv, "A")
            connect(shift, "", uv, "B")
        sample = expr(unreal.MaterialExpressionSceneTexture, -650, y)
        sample.set_editor_property("scene_texture_id", stencil_id)
        connect(uv, "ViewportUV" if uv is screen else "", sample, "UVs")
        mask = expr(unreal.MaterialExpressionComponentMask, -450, y)
        mask.set_editor_property("r", True)
        mask.set_editor_property("g", False)
        mask.set_editor_property("b", False)
        mask.set_editor_property("a", False)
        connect(sample, "Color", mask, "")
        return mask

    center = stencil_at(0, 0, -400)
    neighbors = [stencil_at(1, 0, -200), stencil_at(-1, 0, 0), stencil_at(0, 1, 200), stencil_at(0, -1, 400)]
    widest = binary(unreal.MaterialExpressionMax, neighbors[0], neighbors[1], -250, -100)
    widest = binary(unreal.MaterialExpressionMax, widest, neighbors[2], -150, 50)
    widest = binary(unreal.MaterialExpressionMax, widest, neighbors[3], -50, 200)
    edge_raw = binary(unreal.MaterialExpressionSubtract, widest, center, 50, 100)
    edge = expr(unreal.MaterialExpressionSaturate, 200, 100)
    connect(edge_raw, "", edge, "")

    scene = expr(unreal.MaterialExpressionSceneTexture, 50, -300)
    scene.set_editor_property("scene_texture_id", color_id)
    color = expr(unreal.MaterialExpressionVectorParameter, 50, -150)
    color.set_editor_property("parameter_name", "OutlineColor")
    color.set_editor_property("default_value", OUTLINE_COLOR)
    scene_rgb = expr(unreal.MaterialExpressionComponentMask, 200, -300)
    for channel, keep in (("r", True), ("g", True), ("b", True), ("a", False)):
        scene_rgb.set_editor_property(channel, keep)
    connect(scene, "Color", scene_rgb, "")
    out = expr(unreal.MaterialExpressionLinearInterpolate, 350, -150)
    connect(scene_rgb, "", out, "A")
    connect(color, "", out, "B")
    connect(edge, "", out, "Alpha")
    mel.connect_material_property(out, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mel.recompile_material(material)
    errors = unreal.PTEditorLevelLibrary.get_material_compile_errors(material)  # waits for the shaders
    if errors:
        raise StageFailed(f"{OUTLINE_MATERIAL} did not compile: {errors}")
    eal.save_asset(OUTLINE_MATERIAL, only_if_is_dirty=False)
    log(f"{OUTLINE_MATERIAL}: post process, {THICKNESS:.0f} px yellow edge of Custom Stencil, compiled without errors")


def main():
    result = "OK"
    try:
        build()
    except StageFailed as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
