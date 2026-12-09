"""The HUD's materials and line icons (2026-10-21; screen 2.1 of the canvas, docs/gdd/ui.md).

Writes, under /Game/TamerOnline/UI/Materials (ours: committed):
- M_PT_UI_Radial: a ring or a wedge that fills by a fraction (the orb's two smooth half rings, the cooldown "pizza");
- M_PT_UI_Sphere: a disc shaded as a ball (light on top, shadow under), the orb's body;
- M_PT_UI_Circle: a picture cut to a circle (a creature's portrait);
- M_PT_UI_MapDisc: the minimap's ground, a piece of the map's picture (Tools/unreal/map_capture.py) cut to a circle;
- M_PT_UI_Capture: a scene capture of the game's own character over the screen (the creation screen's trainer): the
  capture's alpha is "nothing drawn here", so the opacity is its inverse.
All are User Interface materials with one small Custom node each; the widget sets their parameters on a dynamic
instance. And imports the line icons made by Tools/ui/make_line_icons.py into /Game/TamerOnline/UI/Icons/Line.

Idempotent. Headless:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/ui_materials.py" -unattended -AllowCommandletRendering
(not -nullrhi: a material cannot be compiled and checked without a renderer.)
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import os

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
MATERIAL_DIR = "/Game/TamerOnline/UI/Materials"
ICON_DIR = "/Game/TamerOnline/UI/Icons/Line"
ICON_SOURCE = os.path.join(PROJECT_DIR, "Art", "UI", "Icons", "Line")

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

# UV in, alpha out. Start: turns from the top, clockwise (0.5 = the bottom). Direction: 1 clockwise, -1 the other way.
# Sweep: how much of the circle the shape may cover; Fraction: how much of that is lit; the rest shows at TrackAlpha.
# Corner: a rounded square mask (in UV; below 0 = none), for a wedge that fills a rounded slot.
RADIAL = """
float2 p = UV - 0.5;
float r = length(p);
float turn = atan2(p.x, -p.y) / 6.28318530718;
float along = frac((turn - Start) * Direction + 2.0);
float edge = 0.006;
float ring = smoothstep(Inner - edge, Inner + edge, r) * (1.0 - smoothstep(Outer - edge, Outer + edge, r));
float covered = step(along, Sweep);
float lit = step(along, Sweep * saturate(Fraction));
float box = 1.0;
if (Corner >= 0.0)
{
    float2 q = abs(p) - (0.5 - Corner);
    box = 1.0 - smoothstep(-edge, edge, length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - Corner);
}
return ring * covered * box * lerp(TrackAlpha, 1.0, lit);
"""
# A ball lit from the top left: 4 stops of one colour (the canvas's radial gradient), cut to a circle.
SPHERE = """
float d = saturate(distance(UV, float2(0.36, 0.28)) / 0.78);
float3 light = lerp(Tint, float3(1.0, 1.0, 1.0), 0.72);
float3 dark = Tint * 0.32;
float3 colour = d < 0.07 ? light : d < 0.28 ? lerp(light, Tint, (d - 0.07) / 0.21) : d < 0.70 ? lerp(Tint, Tint * 0.55, (d - 0.28) / 0.42) : lerp(Tint * 0.55, dark, (d - 0.70) / 0.30);
float alpha = 1.0 - smoothstep(0.492, 0.5, distance(UV, float2(0.5, 0.5)));
return float4(colour, alpha);
"""
# The minimap's ground (2026-10-14): where a point of the disc falls on the map's picture. Center: the player's place on
# the picture (UV); RangeU / RangeV: the disc's width over the picture's width / height; Yaw: the camera's (radians).
MAP_UV = """
float2 d = UV - 0.5;
float s = sin(Yaw);
float c = cos(Yaw);
float wx = -d.x * s - d.y * c;
float wy = d.x * c - d.y * s;
return Center.xy + float2(wy * RangeU, -wx * RangeV);
"""
# The picture where it covers the disc, the plain ground colour off its edges; cut to a circle.
MAP_DISC = """
float inside = step(0.0, MapUV.x) * step(MapUV.x, 1.0) * step(0.0, MapUV.y) * step(MapUV.y, 1.0);
float3 colour = lerp(Ground.rgb, Picture, inside);
float alpha = 1.0 - smoothstep(0.488, 0.5, distance(UV, float2(0.5, 0.5)));
return float4(colour, alpha);
"""
CIRCLE = """
return 1.0 - smoothstep(0.488, 0.5, distance(UV, float2(0.5, 0.5)));
"""


def log(msg):
    unreal.log(f"[PT] {msg}")


class StageFailed(Exception):
    pass


def new_material(name):
    path = f"{MATERIAL_DIR}/{name}"
    material = eal.load_asset(path) if eal.does_asset_exist(path) else asset_tools.create_asset(name, MATERIAL_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        raise StageFailed(f"could not create {path}")
    mel.delete_all_material_expressions(material)
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    return material, path


def custom(material, code, output_type, inputs, x, y):
    node = mel.create_material_expression(material, unreal.MaterialExpressionCustom, x, y)
    node.set_editor_property("code", code.strip())
    node.set_editor_property("output_type", output_type)
    entries = []
    for name in inputs:
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", name)
        entries.append(entry)
    node.set_editor_property("inputs", entries)
    return node


def connect(source, output, node, name):
    if not mel.connect_material_expressions(source, output, node, name):
        raise StageFailed(f"could not connect {name}")


def to_property(source, output, prop):
    if not mel.connect_material_property(source, output, prop):
        raise StageFailed(f"could not connect {prop}")


def scalar(material, name, value, x, y):
    node = mel.create_material_expression(material, unreal.MaterialExpressionScalarParameter, x, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", value)
    return node


def vector(material, name, value, x, y):
    node = mel.create_material_expression(material, unreal.MaterialExpressionVectorParameter, x, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", unreal.LinearColor(*value))
    return node


def finish(material, path):
    mel.recompile_material(material)
    errors = unreal.PTEditorLevelLibrary.get_material_compile_errors(material)
    if errors:
        raise StageFailed(f"{path} does not compile: {errors}")
    eal.save_asset(path, only_if_is_dirty=False)
    log(f"{path}")


def build_radial():
    material, path = new_material("M_PT_UI_Radial")
    uv = mel.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -900, 0)
    names = (("Fraction", 1.0), ("Start", 0.0), ("Direction", 1.0), ("Sweep", 1.0), ("Inner", 0.0), ("Outer", 0.5), ("TrackAlpha", 0.0), ("Corner", -1.0))
    node = custom(material, RADIAL, unreal.CustomMaterialOutputType.CMOT_FLOAT1, ["UV"] + [name for name, _ in names], -400, 0)
    connect(uv, "", node, "UV")
    for index, (name, value) in enumerate(names):
        connect(scalar(material, name, value, -900, 120 + index * 90), "", node, name)
    colour = vector(material, "Tint", (1.0, 1.0, 1.0, 1.0), -400, -300)
    to_property(colour, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    alpha = mel.create_material_expression(material, unreal.MaterialExpressionMultiply, -100, 100)
    connect(node, "", alpha, "A")
    connect(colour, "A", alpha, "B")
    to_property(alpha, "", unreal.MaterialProperty.MP_OPACITY)
    finish(material, path)


def build_sphere():
    material, path = new_material("M_PT_UI_Sphere")
    uv = mel.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -900, 0)
    colour = vector(material, "Tint", (0.12, 0.54, 0.30, 1.0), -900, 200)
    node = custom(material, SPHERE, unreal.CustomMaterialOutputType.CMOT_FLOAT4, ["UV", "Tint"], -400, 0)
    connect(uv, "", node, "UV")
    connect(colour, "", node, "Tint")
    rgb = mel.create_material_expression(material, unreal.MaterialExpressionComponentMask, -100, 0)
    rgb.set_editor_property("r", True)
    rgb.set_editor_property("g", True)
    rgb.set_editor_property("b", True)
    rgb.set_editor_property("a", False)
    connect(node, "", rgb, "")
    to_property(rgb, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    alpha = mel.create_material_expression(material, unreal.MaterialExpressionComponentMask, -100, 200)
    alpha.set_editor_property("r", False)
    alpha.set_editor_property("g", False)
    alpha.set_editor_property("b", False)
    alpha.set_editor_property("a", True)
    connect(node, "", alpha, "")
    to_property(alpha, "", unreal.MaterialProperty.MP_OPACITY)
    finish(material, path)


def build_circle():
    material, path = new_material("M_PT_UI_Circle")
    uv = mel.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -900, 300)
    picture = mel.create_material_expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -700, -100)
    picture.set_editor_property("parameter_name", "Picture")
    picture.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    to_property(picture, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mask = custom(material, CIRCLE, unreal.CustomMaterialOutputType.CMOT_FLOAT1, ["UV"], -400, 300)
    connect(uv, "", mask, "UV")
    alpha = mel.create_material_expression(material, unreal.MaterialExpressionMultiply, -100, 200)
    connect(picture, "A", alpha, "A")
    connect(mask, "", alpha, "B")
    to_property(alpha, "", unreal.MaterialProperty.MP_OPACITY)
    finish(material, path)


def build_capture():
    material, path = new_material("M_PT_UI_Capture")
    picture = mel.create_material_expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -700, -100)
    picture.set_editor_property("parameter_name", "Picture")
    picture.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    exposure = scalar(material, "Exposure", 1.0, -700, 200)
    colour = mel.create_material_expression(material, unreal.MaterialExpressionMultiply, -400, 0)
    connect(picture, "RGB", colour, "A")
    connect(exposure, "", colour, "B")
    to_property(colour, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    drawn = mel.create_material_expression(material, unreal.MaterialExpressionOneMinus, -400, 300)
    connect(picture, "A", drawn, "")
    to_property(drawn, "", unreal.MaterialProperty.MP_OPACITY)
    finish(material, path)


def build_map_disc():
    material, path = new_material("M_PT_UI_MapDisc")
    uv = mel.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -1200, 0)
    centre = vector(material, "Center", (0.5, 0.5, 0.0, 0.0), -1200, 120)
    map_uv = custom(material, MAP_UV, unreal.CustomMaterialOutputType.CMOT_FLOAT2, ["UV", "Center", "Yaw", "RangeU", "RangeV"], -900, 0)
    connect(uv, "", map_uv, "UV")
    connect(centre, "", map_uv, "Center")
    for index, (name, value) in enumerate((("Yaw", 0.0), ("RangeU", 0.5), ("RangeV", 0.25))):
        connect(scalar(material, name, value, -1200, 260 + index * 90), "", map_uv, name)
    picture = mel.create_material_expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -600, -150)
    picture.set_editor_property("parameter_name", "Picture")
    picture.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    connect(map_uv, "", picture, "UVs")
    ground = vector(material, "Ground", (0.07, 0.16, 0.13, 1.0), -600, 150)
    disc = custom(material, MAP_DISC, unreal.CustomMaterialOutputType.CMOT_FLOAT4, ["UV", "MapUV", "Picture", "Ground"], -300, 0)
    connect(uv, "", disc, "UV")
    connect(map_uv, "", disc, "MapUV")
    connect(picture, "RGB", disc, "Picture")
    connect(ground, "", disc, "Ground")
    rgb = mel.create_material_expression(material, unreal.MaterialExpressionComponentMask, -100, 0)
    for channel, on in (("r", True), ("g", True), ("b", True), ("a", False)):
        rgb.set_editor_property(channel, on)
    connect(disc, "", rgb, "")
    to_property(rgb, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    alpha = mel.create_material_expression(material, unreal.MaterialExpressionComponentMask, -100, 200)
    for channel, on in (("r", False), ("g", False), ("b", False), ("a", True)):
        alpha.set_editor_property(channel, on)
    connect(disc, "", alpha, "")
    to_property(alpha, "", unreal.MaterialProperty.MP_OPACITY)
    finish(material, path)


def import_icons():
    if not os.path.isdir(ICON_SOURCE):
        raise StageFailed(f"{ICON_SOURCE} not found: run Tools/ui/make_line_icons.py first")
    eal.make_directory(ICON_DIR)
    names = sorted(name for name in os.listdir(ICON_SOURCE) if name.lower().endswith(".png"))
    for name in names:
        asset_name = os.path.splitext(name)[0]
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", os.path.join(ICON_SOURCE, name))
        task.set_editor_property("destination_path", ICON_DIR)
        task.set_editor_property("destination_name", asset_name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", False)
        asset_tools.import_asset_tasks([task])
        texture = eal.load_asset(f"{ICON_DIR}/{asset_name}")
        if texture is None:
            raise StageFailed(f"could not import {name}")
        texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        texture.set_editor_property("never_stream", True)
        eal.save_asset(f"{ICON_DIR}/{asset_name}", only_if_is_dirty=False)
    log(f"{ICON_DIR}: {len(names)} line icons ({', '.join(os.path.splitext(name)[0] for name in names)})")


def main():
    result = "OK"
    try:
        eal.make_directory(MATERIAL_DIR)
        build_radial()
        build_sphere()
        build_circle()
        build_capture()
        build_map_disc()
        import_icons()
    except StageFailed as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
