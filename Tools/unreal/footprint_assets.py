"""Footprints and soft ground (ADR-035): the project's own assets, engine nodes only (committed).

- /Game/TamerOnline/Physics/PM_PT_Sand and PM_PT_Grass: physical materials the ground materials carry (for the step sounds to
  come). The prints themselves look at the ground material's name (UPTFootprintComponent, [/Script/PTGameplay.PTFootprintSettings]).
- /Game/TamerOnline/Materials/FX/M_PT_Footprint: a deferred decal, a dark dent shaped like a foot (heel and pad), that fades
  with the decal's life.
- The project's sand and meadow (MI_PT_Starter_Sand, MI_PT_Starter_Meadow) carry them too.

Idempotent. Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/footprint_assets.py" -unattended -AllowCommandletRendering
Last line: "[PT] RESULT: OK".
"""
import unreal

PHYSICS = "/Game/TamerOnline/Physics"
FX = "/Game/TamerOnline/Materials/FX"
PROPS = "/Game/TamerOnline/Materials/Props"
eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()

SHAPE = """
float2 p = (UV - 0.5) * float2(1.0, 1.9);
float heel = 1.0 - smoothstep(0.16, 0.22, length(p - float2(0.0, 0.42)));
float pad = 1.0 - smoothstep(0.20, 0.27, length((p + float2(0.0, 0.22)) * float2(1.0, 0.8)));
return saturate(max(heel, pad));
"""


def log(message):
    unreal.log(f"[PT] {message}")


def physical(name, friction):
    path = f"{PHYSICS}/{name}"
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    asset = tools.create_asset(name, PHYSICS, unreal.PhysicalMaterial, unreal.PhysicalMaterialFactoryNew())
    asset.set_editor_property("friction", friction)
    eal.save_loaded_asset(asset)
    return asset


def footprint():
    path = f"{FX}/M_PT_Footprint"
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    material = tools.create_asset("M_PT_Footprint", FX, unreal.Material, unreal.MaterialFactoryNew())
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    uv = mel.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -900, 0)
    shape = mel.create_material_expression(material, unreal.MaterialExpressionCustom, -600, 0)
    shape.set_editor_property("code", SHAPE)
    shape.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    pin = unreal.CustomInput()
    pin.set_editor_property("input_name", "UV")
    shape.set_editor_property("inputs", [pin])
    mel.connect_material_expressions(uv, "", shape, "UV")
    life = mel.create_material_expression(material, unreal.MaterialExpressionDecalLifetimeOpacity, -600, 200)
    strength = mel.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -600, 320)
    strength.set_editor_property("parameter_name", "Strength")
    strength.set_editor_property("default_value", 0.85)
    first = mel.create_material_expression(material, unreal.MaterialExpressionMultiply, -350, 100)
    mel.connect_material_expressions(shape, "", first, "A")
    mel.connect_material_expressions(life, "", first, "B")
    second = mel.create_material_expression(material, unreal.MaterialExpressionMultiply, -200, 150)
    mel.connect_material_expressions(first, "", second, "A")
    mel.connect_material_expressions(strength, "", second, "B")
    mel.connect_material_property(second, "", unreal.MaterialProperty.MP_OPACITY)
    color = mel.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -350, -150)
    color.set_editor_property("parameter_name", "DentColor")
    color.set_editor_property("default_value", unreal.LinearColor(0.22, 0.16, 0.09, 1.0))
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = mel.create_material_expression(material, unreal.MaterialExpressionConstant, -350, 350)
    rough.set_editor_property("r", 1.0)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(material)
    eal.save_loaded_asset(material)


def main():
    result = "OK"
    try:
        eal.make_directory(PHYSICS)
        eal.make_directory(FX)
        sand = physical("PM_PT_Sand", 0.8)
        grass = physical("PM_PT_Grass", 0.7)
        footprint()
        for name, phys in (("MI_PT_Starter_Sand", sand), ("MI_PT_Starter_Meadow", grass)):
            instance = eal.load_asset(f"{PROPS}/{name}")
            if instance is not None:
                instance.set_editor_property("phys_material", phys)
                eal.save_loaded_asset(instance)
        log("footprints: PM_PT_Sand, PM_PT_Grass, M_PT_Footprint")
    except Exception as error:
        unreal.log_error(f"[PT] {error}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
