"""M2 S4 assets: the creature master material, the selection ring, the dev spawn table and its zone in L_Dev; and (S4c)
the prop material with the interactable highlight (ADR-014), the sign and chest dressed in it, the test NPC, and the
test area's trees and grass around the zone.

Idempotent. Committed assets only (nothing here touches /Game/_LocalPlaceholder). Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m2s4_creature_assets.py" -unattended -nullrhi
or in the editor (Output Log > Python): py "C:/games/TamerOnline/Tools/unreal/m2s4_creature_assets.py"
Run it before m2s3_import_placeholders.py: the placeholder material instances are children of M_PT_Creature.

M_PT_Creature (docs/gdd/criaturas.md §10):
- textures BaseColor, Normal, Emissive (default black);
- EmissiveStrength, EmissiveFromBaseColor (0 = the Emissive texture glows, 1 = the base color glows, e.g. a flame),
  VitalityEmissive (0 = fixed glow, 1 = the glow follows HP);
- Custom Primitive Data index 2 = HitFlash (a white flash when hit), index 3 = Fade (DitherFade: a dithered opacity
  mask, so the material is Masked; 0 = solid).
- Custom Primitive Data index 0 = Vitality (HP fraction, default 1), written by UPTCreatureVisualComponent. The code only
  writes the number; the material instance decides what dims;
- Custom Primitive Data index 5 = Shadow (0 or 1): a dark body with a purple rim (the possessed boss, the Shadow captain);
- Custom Primitive Data index 1 = Highlight (0 or 1): the warm rim of the hovered hostile creature (ADR-013), written by
  UPTTargetableComponent.
PT_M2S4_ONLY=creature_material (or spawn_table, prop_material) rebuilds only that asset (no level changes).
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import math

import os
import unreal

MATERIAL_DIR = "/Game/TamerOnline/Materials/Creatures"
CREATURE_MATERIAL = f"{MATERIAL_DIR}/M_PT_Creature"
WHITE_TEXTURE = "/Engine/EngineResources/WhiteSquareTexture"
BLACK_TEXTURE = "/Engine/EngineResources/Black"
DEFAULT_NORMAL = "/Engine/EngineMaterials/DefaultNormal"
VITALITY_CPD_INDEX = 0  # = PTCreatureVisuals::VitalityCpdIndex (C++)
TARGET_HIGHLIGHT_CPD_INDEX = 1  # = PTCreatureVisuals::HighlightCpdIndex (C++)
HIT_FLASH_CPD_INDEX = 2  # = PTCreatureVisuals::HitFlashCpdIndex (C++): 0..1, a quick white flash when hit (Vol. 2 ch. 2)
FADE_CPD_INDEX = 3  # = PTCreatureVisuals::FadeCpdIndex (C++): 0 = solid, 1 = gone (DitherFade, Vol. 2 ch. 2)
HIT_FLASH_COLOR = unreal.LinearColor(3.0, 3.0, 3.0, 1.0)
# Shiny (Vol. 2 ch. 2): 0 or 1 per body. PROVISIONAL recolor: the painted color loses its hue and takes ShinyColor, so
# no extra texture is needed; the real one recolors four regions of a mask with the species' own shiny colors.
SHINY_CPD_INDEX = 4  # = PTCreatureVisuals::ShinyCpdIndex (C++); 2 and 3 are kept for HitFlash and Fade
SHINY_COLOR = unreal.LinearColor(1.0, 0.8, 0.28, 1.0)
# Shadow (2026-10-14: the possessed dungeon boss and the Shadow captain): 0 or 1 per body. The painted colour darkens
# toward ShadowColor and a purple rim glows, so the body reads as "possessed" from the game camera; its aura is Niagara.
SHADOW_CPD_INDEX = 5  # = PTCreatureVisuals::ShadowCpdIndex (C++)
SHADOW_COLOR = unreal.LinearColor(0.16, 0.08, 0.22, 1.0)
SHADOW_RIM_COLOR = unreal.LinearColor(0.7, 0.15, 1.0, 1.0)
SHADOW_RIM_INTENSITY = 2.5
SHINY_BRIGHTNESS = 1.6
# The vinyl surface (arte.md §3): PROVISIONAL, judged at the gameplay camera. History: 0.7 / 0.5 (plastic), then
# 0.85 / 0.2 (too matte), now the middle (the user's night block 6) with a soft rim light for reading from above.
CREATURE_ROUGHNESS = 0.65
CREATURE_SPECULAR = 0.35
CREATURE_RIM_STRENGTH = 0.12  # Fresnel x base color added to the emissive (Vol. 2 ch. 2 RimStrength)
# The hovered hostile creature (ADR-013): a warm white-red rim, distinct from the cyan of usable things (arte.md §6).
TARGET_HIGHLIGHT_COLOR = unreal.LinearColor(1.0, 0.35, 0.25, 1.0)
TARGET_HIGHLIGHT_INTENSITY = 3.0

RING_MATERIAL = "/Game/TamerOnline/Materials/M_PT_SelectionRing"
RING_BP = "/Game/TamerOnline/Core/BP_SelectionRing"
RING_MESH = "/Engine/BasicShapes/Plane"  # 100 x 100 cm (APTSelectionRing::MeshDiameter)
CONTROLLER_BP = "/Game/TamerOnline/Core/BP_PTPlayerController"
CREATURE_CLASS = "/Game/TamerOnline/Core/BP_Creature_Base.BP_Creature_Base_C"
MAP_PATH = "/Game/TamerOnline/Maps/L_Dev"

# The dev test area (M2 S4): 3 Charizards, 1 Creature004 and 1 Creature005 to compare scale, far from the PlayerStarts
# (x = 0) and from the relevance test point (1700, 1700). Species ids only: nothing here points at placeholder art.
SPAWN_DIR = "/Game/TamerOnline/Data/Spawning"
SPAWN_TABLE = f"{SPAWN_DIR}/DA_PT_Spawn_DevTestArea"
# (species id, weight, min alive, Leader chance). Normal wild creatures are Passive; a Leader is Aggressive (ADR-019):
# about one Creature006 in three is rolled a Leader, at most DEV_SPAWN_MAX_LEADERS at once.
DEV_SPAWN_ENTRIES = ((6, 1.0, 3, 0.34), (4, 0.0, 1, 0.0), (5, 0.0, 1, 0.0))
DEV_SPAWN_MAX_LEADERS = 1
DEV_SPAWN_MAX_ALIVE = 5
DEV_SPAWN_RESPAWN_DELAY = 8.0
DEV_SPAWN_SHINY_CHANCE = 0.02  # Vol. 2 ch. 9: a small chance per spawn, set per zone (PROVISIONAL)
ZONE_LABEL = "SpawnZone_DevTestArea"
ZONE_TAG = "PT_M2S4Generated"
ZONE_LOCATION = unreal.Vector(1500.0, -1500.0, 0.0)
ZONE_RADIUS = 450.0

# --- S4c: props, the highlight (ADR-014), the test NPC and the test area (all ours, committed) ---
PROP_DIR = "/Game/TamerOnline/Materials/Props"
PROP_MATERIAL = f"{PROP_DIR}/M_PT_Prop"
HIGHLIGHT_CPD_INDEX = 0  # = PTInteraction::HighlightCpdIndex (C++)
HIGHLIGHT_COLOR = unreal.LinearColor(1.0, 0.8, 0.1, 1.0)  # yellow marks usable things (the user, 2026-10-03; ADR-020)
HIGHLIGHT_INTENSITY = 4.0
# name -> (linear base color, roughness, metallic). arte.md §5-6: routes in desaturated warm tones; dark steel fittings.
PROP_COLORS = {
    "Bark": ((0.16, 0.11, 0.07), 0.9, 0.0),
    "Leaves": ((0.15, 0.21, 0.08), 0.85, 0.0),
    "LeavesDark": ((0.10, 0.16, 0.07), 0.85, 0.0),
    "Grass": ((0.24, 0.27, 0.11), 0.9, 0.0),
    "SignWood": ((0.30, 0.22, 0.15), 0.8, 0.0),
    "ChestWood": ((0.33, 0.20, 0.11), 0.75, 0.0),
    "ChestMetal": ((0.08, 0.09, 0.10), 0.45, 0.7),
    "NpcCloth": ((0.42, 0.38, 0.30), 0.8, 0.0),
    "NpcSkin": ((0.55, 0.42, 0.33), 0.6, 0.0),
}
SIGN_BP = "/Game/TamerOnline/Interaction/BP_PT_Sign"
CHEST_BP = "/Game/TamerOnline/Interaction/BP_PT_Chest"
NPC_BP = "/Game/TamerOnline/Interaction/BP_PT_Npc"
CYLINDER = "/Engine/BasicShapes/Cylinder"
SPHERE = "/Engine/BasicShapes/Sphere"
CONE = "/Engine/BasicShapes/Cone"
AREA_TAG = "PT_M2S4cGenerated"
FLOOR_HALF = 2000.0  # L_Dev's floor is 40 x 40 m around the origin
# Trees around the zone, outside its creatures' radius (450): (dx, dy from the zone, round canopy).
TREES = ((-650.0, 0.0, True), (-460.0, 460.0, False), (0.0, 650.0, True), (330.0, 560.0, False),
         (-480.0, -380.0, False), (-900.0, 650.0, True), (-150.0, 950.0, False))
GRASS_TUFTS = 24
GRASS_RADIUS = 850.0
# The test NPC, beside the area, facing the PlayerStarts (its front, +X, is where it is used from).
NPC_LOCATION = unreal.Vector(900.0, -1000.0, 0.0)
NPC_YAW = 135.0

eal = unreal.EditorAssetLibrary
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def error(msg):
    unreal.log_error(f"[PT] {msg}")


def load(path):
    return eal.load_asset(path) if eal.does_asset_exist(path) else None


def split(path):
    folder, name = path.rsplit("/", 1)
    return folder, name


def new_or_existing(path, cls, factory):
    asset = load(path)
    if asset is None:
        folder, name = split(path)
        asset = asset_tools.create_asset(name, folder, cls, factory)
        if asset is None:
            raise StageFailed(f"could not create {path}")
        log(f"created {path}")
    return asset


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


# --- M_PT_Creature -------------------------------------------------------------------------------------------------
def build_creature_material():
    material = new_or_existing(CREATURE_MATERIAL, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(material)

    def expr(cls, x, y):
        return mel.create_material_expression(material, cls, x, y)

    def texture_param(param, texture, sampler, x, y):
        node = expr(unreal.MaterialExpressionTextureSampleParameter2D, x, y)
        node.set_editor_property("parameter_name", param)
        node.set_editor_property("texture", unreal.load_asset(texture))  # engine content: not always in the registry headless
        node.set_editor_property("sampler_type", sampler)
        return node

    def scalar_param(param, value, x, y, cpd_index=None):
        node = expr(unreal.MaterialExpressionScalarParameter, x, y)
        node.set_editor_property("parameter_name", param)
        node.set_editor_property("default_value", value)
        if cpd_index is not None:
            node.set_editor_property("use_custom_primitive_data", True)
            node.set_editor_property("primitive_data_index", cpd_index)
        return node

    def lerp(a, a_out, b, b_out, alpha, alpha_out, x, y):
        node = expr(unreal.MaterialExpressionLinearInterpolate, x, y)
        if a is not None:
            mel.connect_material_expressions(a, a_out, node, "A")
        if b is not None:
            mel.connect_material_expressions(b, b_out, node, "B")
        mel.connect_material_expressions(alpha, alpha_out, node, "Alpha")
        return node

    def multiply(a, a_out, b, b_out, x, y):
        node = expr(unreal.MaterialExpressionMultiply, x, y)
        mel.connect_material_expressions(a, a_out, node, "A")
        mel.connect_material_expressions(b, b_out, node, "B")
        return node

    color = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
    base = texture_param("BaseColor", WHITE_TEXTURE, color, -1400, -400)
    # Base color = lerp(painted, gray(painted) x ShinyColor x ShinyBrightness, Shiny from CPD).
    gray = expr(unreal.MaterialExpressionDesaturation, -1150, -700)
    mel.connect_material_expressions(base, "RGB", gray, "")
    shiny_color = expr(unreal.MaterialExpressionVectorParameter, -1150, -900)
    shiny_color.set_editor_property("parameter_name", "ShinyColor")
    shiny_color.set_editor_property("default_value", SHINY_COLOR)
    shiny_tint = multiply(multiply(gray, "", shiny_color, "", -950, -800), "", scalar_param("ShinyBrightness", SHINY_BRIGHTNESS, -950, -950), "", -750, -850)
    shiny = scalar_param("Shiny", 0.0, -750, -1000, cpd_index=SHINY_CPD_INDEX)
    base_shiny = lerp(base, "RGB", shiny_tint, "", shiny, "", -550, -700)
    # Shadow (CPD 5): the colour goes dark, keeping a trace of the painting.
    shadow = scalar_param("Shadow", 0.0, -550, -1000, cpd_index=SHADOW_CPD_INDEX)
    shadow_color = expr(unreal.MaterialExpressionVectorParameter, -550, -1150)
    shadow_color.set_editor_property("parameter_name", "ShadowColor")
    shadow_color.set_editor_property("default_value", SHADOW_COLOR)
    shadow_tint = multiply(base_shiny, "", shadow_color, "", -350, -900)
    base_final = lerp(base_shiny, "", shadow_tint, "", shadow, "", -200, -700)
    mel.connect_material_property(base_final, "", unreal.MaterialProperty.MP_BASE_COLOR)

    normal = texture_param("Normal", DEFAULT_NORMAL, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, -1400, -100)
    mel.connect_material_property(normal, "RGB", unreal.MaterialProperty.MP_NORMAL)

    # Emissive = lerp(EmissiveTex, BaseColor, EmissiveFromBaseColor) x EmissiveStrength x lerp(1, Vitality, VitalityEmissive)
    emissive_tex = texture_param("Emissive", BLACK_TEXTURE, color, -1400, 200)
    from_base = scalar_param("EmissiveFromBaseColor", 0.0, -1400, 450)
    source = lerp(emissive_tex, "RGB", base, "RGB", from_base, "", -1000, 250)
    strength = scalar_param("EmissiveStrength", 1.0, -1000, 500)
    vitality = scalar_param("Vitality", 1.0, -1000, 650, cpd_index=VITALITY_CPD_INDEX)
    follows = scalar_param("VitalityEmissive", 0.0, -1000, 800)
    factor = lerp(None, "", vitality, "", follows, "", -700, 650)
    factor.set_editor_property("const_a", 1.0)
    glow = multiply(multiply(source, "", strength, "", -700, 300), "", factor, "", -400, 400)

    # + a soft rim light (Vol. 2 ch. 2 RimStrength): Fresnel x BaseColor x RimStrength, so the silhouette reads from above.
    rim_fresnel = expr(unreal.MaterialExpressionFresnel, -1000, 1350)
    rim_fresnel.set_editor_property("exponent", 4.0)
    rim_light = multiply(multiply(rim_fresnel, "", base, "RGB", -700, 1350), "", scalar_param("RimStrength", CREATURE_RIM_STRENGTH, -700, 1500), "", -450, 1400)

    # + the hover rim: Fresnel x TargetHighlightColor x TargetHighlightIntensity x Highlight (CPD 1, 0 or 1).
    fresnel = expr(unreal.MaterialExpressionFresnel, -1000, 950)
    rim_color = expr(unreal.MaterialExpressionVectorParameter, -1000, 1100)
    rim_color.set_editor_property("parameter_name", "TargetHighlightColor")
    rim_color.set_editor_property("default_value", TARGET_HIGHLIGHT_COLOR)
    rim = multiply(multiply(fresnel, "", rim_color, "", -700, 1000), "", scalar_param("TargetHighlightIntensity", TARGET_HIGHLIGHT_INTENSITY, -700, 1150), "", -450, 1050)
    lit = multiply(rim, "", scalar_param("Highlight", 0.0, -450, 1200, cpd_index=TARGET_HIGHLIGHT_CPD_INDEX), "", -250, 1100)
    emissive = expr(unreal.MaterialExpressionAdd, -150, 600)
    mel.connect_material_expressions(glow, "", emissive, "A")
    mel.connect_material_expressions(lit, "", emissive, "B")
    # + the Shadow rim: Fresnel x ShadowRimColor x ShadowRimIntensity x Shadow (CPD 5).
    shadow_fresnel = expr(unreal.MaterialExpressionFresnel, -1000, 1700)
    shadow_fresnel.set_editor_property("exponent", 2.5)
    shadow_rim_color = expr(unreal.MaterialExpressionVectorParameter, -1000, 1850)
    shadow_rim_color.set_editor_property("parameter_name", "ShadowRimColor")
    shadow_rim_color.set_editor_property("default_value", SHADOW_RIM_COLOR)
    shadow_rim = multiply(multiply(shadow_fresnel, "", shadow_rim_color, "", -700, 1750), "",
                          scalar_param("ShadowRimIntensity", SHADOW_RIM_INTENSITY, -700, 1900), "", -450, 1800)
    shadow_lit = multiply(shadow_rim, "", shadow, "", -250, 1800)
    rims = expr(unreal.MaterialExpressionAdd, -150, 1500)
    mel.connect_material_expressions(rim_light, "", rims, "A")
    mel.connect_material_expressions(shadow_lit, "", rims, "B")
    emissive_all = expr(unreal.MaterialExpressionAdd, -50, 800)
    mel.connect_material_expressions(emissive, "", emissive_all, "A")
    mel.connect_material_expressions(rims, "", emissive_all, "B")
    # HitFlash (CPD 2): the emissive goes to HitFlashColor for an instant when the body is hit.
    flash_color = expr(unreal.MaterialExpressionVectorParameter, 100, 1000)
    flash_color.set_editor_property("parameter_name", "HitFlashColor")
    flash_color.set_editor_property("default_value", HIT_FLASH_COLOR)
    flash = scalar_param("HitFlash", 0.0, 100, 1200, cpd_index=HIT_FLASH_CPD_INDEX)
    emissive_flash = lerp(emissive_all, "", flash_color, "", flash, "", 350, 850)
    mel.connect_material_property(emissive_flash, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    # DitherFade (CPD 3): Fade 0 = solid, 1 = gone. A dithered opacity mask: no translucency, no sorting (budgets.md).
    fade = scalar_param("Fade", 0.0, 100, 1400, cpd_index=FADE_CPD_INDEX)
    solid = expr(unreal.MaterialExpressionOneMinus, 350, 1400)
    mel.connect_material_expressions(fade, "", solid, "")
    dither_mask(material, solid, 550, 1400)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)

    # Matte vinyl toy (arte.md §3, the user's block 6): broad soft roughness and low specular, no wet shine.
    mel.connect_material_property(scalar_param("Roughness", CREATURE_ROUGHNESS, -400, 0), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(scalar_param("Metallic", 0.0, -400, 100), "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(scalar_param("Specular", CREATURE_SPECULAR, -400, 200), "", unreal.MaterialProperty.MP_SPECULAR)

    material.set_editor_property("used_with_skeletal_mesh", True)
    mel.recompile_material(material)
    eal.save_asset(CREATURE_MATERIAL, only_if_is_dirty=False)
    errors = unreal.PTEditorLevelLibrary.get_material_compile_errors(material) if os.environ.get("PT_CHECK_COMPILE") == "1" else ""
    if errors:
        raise StageFailed(f"{CREATURE_MATERIAL} did not compile: {errors}")
    log(f"{CREATURE_MATERIAL}: BaseColor/Normal/Emissive, Vitality from CPD {VITALITY_CPD_INDEX}, "
        f"hover Highlight from CPD {TARGET_HIGHLIGHT_CPD_INDEX}, HitFlash from CPD {HIT_FLASH_CPD_INDEX}, "
        f"Fade (dither mask) from CPD {FADE_CPD_INDEX}, roughness {CREATURE_ROUGHNESS}, specular "
        f"{CREATURE_SPECULAR}, rim {CREATURE_RIM_STRENGTH}")
    return material


# --- Selection ring (ADR-013) --------------------------------------------------------------------------------------
def build_ring_material():
    material = new_or_existing(RING_MATERIAL, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(material)

    def expr(cls, x, y):
        return mel.create_material_expression(material, cls, x, y)

    def constant(value, x, y):
        node = expr(unreal.MaterialExpressionConstant, x, y)
        node.set_editor_property("r", value)
        return node

    def binary(cls, a, b, x, y):
        node = expr(cls, x, y)
        mel.connect_material_expressions(a, "", node, "A")
        mel.connect_material_expressions(b, "", node, "B")
        return node

    def saturate(a, x, y):
        node = expr(unreal.MaterialExpressionSaturate, x, y)
        mel.connect_material_expressions(a, "", node, "")
        return node

    # d = distance from the plane's centre in [0, 1] (0.5 UV = edge); ring = saturate((d - Inner) x 20) x saturate((1 - d) x 20)
    uv = expr(unreal.MaterialExpressionTextureCoordinate, -1400, 0)
    centred = binary(unreal.MaterialExpressionSubtract, uv, constant(0.5, -1400, 150), -1200, 0)
    length = expr(unreal.MaterialExpressionLength, -1000, 0)
    mel.connect_material_expressions(centred, "", length, "")
    d = binary(unreal.MaterialExpressionMultiply, length, constant(2.0, -1000, 150), -850, 0)
    inner = expr(unreal.MaterialExpressionScalarParameter, -850, 200)
    inner.set_editor_property("parameter_name", "Inner")
    inner.set_editor_property("default_value", 0.8)
    sharp = constant(20.0, -850, 350)
    outer_edge = saturate(binary(unreal.MaterialExpressionMultiply, binary(unreal.MaterialExpressionSubtract, d, inner, -650, 100), sharp, -500, 100), -350, 100)
    inner_edge = saturate(binary(unreal.MaterialExpressionMultiply, binary(unreal.MaterialExpressionSubtract, constant(1.0, -650, 300), d, -500, 300), sharp, -350, 300), -200, 300)
    ring = binary(unreal.MaterialExpressionMultiply, outer_edge, inner_edge, -100, 200)

    color = expr(unreal.MaterialExpressionVectorParameter, -400, -200)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(1.0, 0.25, 0.1, 1.0))
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(ring, "", unreal.MaterialProperty.MP_OPACITY_MASK)

    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    mel.recompile_material(material)
    eal.save_asset(RING_MATERIAL, only_if_is_dirty=False)
    log(f"{RING_MATERIAL}: unlit masked ring")
    return material


def build_ring_blueprint(material):
    bp = load(RING_BP)
    if bp is None:
        factory = unreal.BlueprintFactory()
        factory.set_editor_property("parent_class", unreal.PTSelectionRing)
        folder, name = split(RING_BP)
        bp = asset_tools.create_asset(name, folder, unreal.Blueprint, factory)
        if bp is None:
            raise StageFailed(f"could not create {RING_BP}")
        log(f"created {RING_BP}")
    cdo = unreal.get_default_object(bp.generated_class())
    mesh = cdo.get_editor_property("mesh")
    mesh.set_editor_property("static_mesh", eal.load_asset(RING_MESH))
    mesh.set_material(0, material)
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    eal.save_asset(RING_BP, only_if_is_dirty=False)
    return bp


def wire_controller(ring_bp):
    bp = load(CONTROLLER_BP)
    if bp is None:
        raise StageFailed(f"{CONTROLLER_BP} not found")
    cdo = unreal.get_default_object(bp.generated_class())
    selection = cdo.get_editor_property("target_selection")
    if selection is None:
        raise StageFailed("BP_PTPlayerController has no TargetSelection component: rebuild the C++ first")
    selection.set_editor_property("ring_class", ring_bp.generated_class())
    eal.save_asset(CONTROLLER_BP, only_if_is_dirty=False)
    log(f"{CONTROLLER_BP}: TargetSelection.RingClass = {ring_bp.get_name()}")


# --- The dev spawn table and its zone in L_Dev ---------------------------------------------------------------------
def build_spawn_table():
    table = new_or_existing(SPAWN_TABLE, unreal.PTSpawnTable, data_asset_factory(unreal.PTSpawnTable))
    entries = []
    for species_id, weight, min_alive, leader_chance in DEV_SPAWN_ENTRIES:
        entry = unreal.PTSpawnEntry()
        entry.set_editor_property("species_id", species_id)
        entry.set_editor_property("weight", weight)
        entry.set_editor_property("min_alive", min_alive)
        entry.set_editor_property("leader_chance", leader_chance)
        entries.append(entry)
    table.set_editor_property("entries", entries)
    table.set_editor_property("max_alive", DEV_SPAWN_MAX_ALIVE)
    table.set_editor_property("max_leaders", DEV_SPAWN_MAX_LEADERS)
    # Variants by kill count (Vol. 2 ch. 9), low on purpose in the dev zone so they can be tested by hand:
    # the third defeat of a species brings its mini-boss, the sixth defeat in the zone the Shadow captain.
    table.set_editor_property("mini_boss_kills", 3)
    table.set_editor_property("captain_shadow_kills", 6)
    table.set_editor_property("respawn_delay", DEV_SPAWN_RESPAWN_DELAY)
    table.set_editor_property("shiny_chance", DEV_SPAWN_SHINY_CHANCE)
    eal.save_asset(SPAWN_TABLE, only_if_is_dirty=False)
    log(f"{SPAWN_TABLE}: {DEV_SPAWN_ENTRIES}, max {DEV_SPAWN_MAX_ALIVE}, respawn {DEV_SPAWN_RESPAWN_DELAY} s")
    return table


def data_asset_factory(cls):
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", cls)
    return factory


def place_zone(table):
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if world is None or world.get_path_name().split(".")[0] != MAP_PATH:
        if not level_sub.load_level(MAP_PATH):
            raise StageFailed(f"could not load {MAP_PATH}")
    existing = [a for a in actors_sub.get_all_level_actors() if a.actor_has_tag(ZONE_TAG)]
    zone = existing[0] if existing else actors_sub.spawn_actor_from_class(unreal.PTSpawnZone, ZONE_LOCATION, unreal.Rotator(0, 0, 0))
    if zone is None:
        raise StageFailed("could not place the spawn zone")
    for extra in existing[1:]:
        actors_sub.destroy_actor(extra)
    zone.set_actor_location(ZONE_LOCATION, False, False)
    zone.set_actor_label(ZONE_LABEL)
    zone.set_folder_path("M2/Creatures")
    if ZONE_TAG not in [str(t) for t in zone.tags]:
        zone.tags = list(zone.tags) + [ZONE_TAG]
    zone.set_editor_property("table", table)
    zone.set_editor_property("creature_class", unreal.load_class(None, CREATURE_CLASS))
    zone.set_editor_property("radius", ZONE_RADIUS)
    if not level_sub.save_current_level():
        raise StageFailed(f"could not save {MAP_PATH}")
    log(f"{ZONE_LABEL} at {ZONE_LOCATION}, radius {ZONE_RADIUS} cm")


# --- S4c: M_PT_Prop, the highlight (ADR-014), the test NPC, the test area's trees and grass -------------------------
def build_prop_material():
    """Props and interactables: a flat PBR color, and the highlight rim (Fresnel x HighlightColor x CPD Highlight)."""
    material = new_or_existing(PROP_MATERIAL, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(material)

    def expr(cls, x, y):
        return mel.create_material_expression(material, cls, x, y)

    def scalar(param, value, x, y, cpd_index=None):
        node = expr(unreal.MaterialExpressionScalarParameter, x, y)
        node.set_editor_property("parameter_name", param)
        node.set_editor_property("default_value", value)
        if cpd_index is not None:
            node.set_editor_property("use_custom_primitive_data", True)
            node.set_editor_property("primitive_data_index", cpd_index)
        return node

    def multiply(a, b, x, y):
        node = expr(unreal.MaterialExpressionMultiply, x, y)
        mel.connect_material_expressions(a, "", node, "A")
        mel.connect_material_expressions(b, "", node, "B")
        return node

    color = expr(unreal.MaterialExpressionVectorParameter, -900, -300)
    color.set_editor_property("parameter_name", "BaseColor")
    color.set_editor_property("default_value", unreal.LinearColor(0.4, 0.38, 0.34, 1.0))
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(scalar("Roughness", 0.75, -900, -100), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(scalar("Metallic", 0.0, -900, 0), "", unreal.MaterialProperty.MP_METALLIC)

    fresnel = expr(unreal.MaterialExpressionFresnel, -900, 200)
    fresnel.set_editor_property("exponent", 3.0)
    rim_color = expr(unreal.MaterialExpressionVectorParameter, -900, 350)
    rim_color.set_editor_property("parameter_name", "HighlightColor")
    rim_color.set_editor_property("default_value", HIGHLIGHT_COLOR)
    rim = multiply(multiply(fresnel, rim_color, -650, 250), scalar("HighlightIntensity", HIGHLIGHT_INTENSITY, -650, 450), -450, 300)
    lit = multiply(rim, scalar("Highlight", 0.0, -450, 500, cpd_index=HIGHLIGHT_CPD_INDEX), -250, 350)
    # + a glow of its own (EmissiveColor x EmissiveStrength, default none): lava, crystals, inlays (the user's block 8).
    glow_color = expr(unreal.MaterialExpressionVectorParameter, -900, 650)
    glow_color.set_editor_property("parameter_name", "EmissiveColor")
    glow_color.set_editor_property("default_value", unreal.LinearColor(0.0, 0.0, 0.0, 1.0))
    glow = multiply(glow_color, scalar("EmissiveStrength", 0.0, -900, 800), -650, 700)
    emissive = expr(unreal.MaterialExpressionAdd, -150, 450)
    mel.connect_material_expressions(lit, "", emissive, "A")
    mel.connect_material_expressions(glow, "", emissive, "B")
    mel.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    material.set_editor_property("used_with_instanced_static_meshes", True)
    mel.recompile_material(material)
    eal.save_asset(PROP_MATERIAL, only_if_is_dirty=False)
    log(f"{PROP_MATERIAL}: BaseColor, Roughness, Metallic, EmissiveColor x EmissiveStrength; Highlight from CPD "
        f"{HIGHLIGHT_CPD_INDEX} (yellow Fresnel rim)")
    return material


def build_prop_instances(master):
    instances = {}
    for name, (color, roughness, metallic) in PROP_COLORS.items():
        path = f"{PROP_DIR}/MI_PT_Prop_{name}"
        instance = new_or_existing(path, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(instance, master)
        mel.set_material_instance_vector_parameter_value(instance, "BaseColor", unreal.LinearColor(*color, 1.0))
        mel.set_material_instance_scalar_parameter_value(instance, "Roughness", roughness)
        mel.set_material_instance_scalar_parameter_value(instance, "Metallic", metallic)
        mel.update_material_instance(instance)
        eal.save_asset(path, only_if_is_dirty=False)
        instances[name] = instance
    log(f"{len(instances)} prop material instances in {PROP_DIR}")
    return instances


def set_shape(component, mesh, material, scale, location):
    component.set_editor_property("static_mesh", unreal.load_asset(mesh))
    component.set_material(0, material)
    component.set_editor_property("relative_scale3d", unreal.Vector(*scale))
    component.set_editor_property("relative_location", unreal.Vector(*location))


def dress_interactables(props):
    """The sign and the chest get prop instances (wood, dark steel), so the highlight shows on them (ADR-014)."""
    for path, parts in ((SIGN_BP, (("mesh", "SignWood"),)), (CHEST_BP, (("base", "ChestWood"), ("lid", "ChestMetal")))):
        bp = load(path)
        if bp is None:
            raise StageFailed(f"{path} not found (run m1c13_interaction_assets.py first)")
        cdo = unreal.get_default_object(bp.generated_class())
        for component_name, material in parts:
            cdo.get_editor_property(component_name).set_material(0, props[material])
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        eal.save_asset(path, only_if_is_dirty=False)
    log("BP_PT_Sign and BP_PT_Chest use M_PT_Prop instances")


def build_npc_blueprint(props):
    bp = load(NPC_BP)
    if bp is None:
        factory = unreal.BlueprintFactory()
        factory.set_editor_property("parent_class", unreal.PTNpcActor)
        folder, name = split(NPC_BP)
        bp = asset_tools.create_asset(name, folder, unreal.Blueprint, factory)
        if bp is None:
            raise StageFailed(f"could not create {NPC_BP}")
        log(f"created {NPC_BP}")
    cdo = unreal.get_default_object(bp.generated_class())
    # A graybox person: a 160 cm body and a head, about 2 m tall (arte.md §4 proportions come with the real NPCs).
    set_shape(cdo.get_editor_property("body"), CYLINDER, props["NpcCloth"], (0.5, 0.5, 1.6), (0.0, 0.0, 80.0))
    set_shape(cdo.get_editor_property("head"), SPHERE, props["NpcSkin"], (0.4, 0.4, 0.4), (0.0, 0.0, 182.0))
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    eal.save_asset(NPC_BP, only_if_is_dirty=False)
    return bp


def spawn_tagged(actor_class, label, location, rotation=unreal.Rotator(0, 0, 0)):
    actor = actors_sub.spawn_actor_from_class(actor_class, location, rotation)
    if actor is None:
        raise StageFailed(f"could not place {label}")
    actor.set_actor_label(label)
    actor.set_folder_path("M2/TestArea")
    actor.tags = list(actor.tags) + [AREA_TAG]
    return actor


def place_shape(label, mesh, material, location, scale, collides):
    actor = spawn_tagged(unreal.StaticMeshActor, label, unreal.Vector(*location))
    component = actor.static_mesh_component
    component.set_static_mesh(unreal.load_asset(mesh))
    component.set_material(0, material)
    component.set_mobility(unreal.ComponentMobility.STATIC)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    # Trunks block bodies but never the navmesh (it is built in the editor; spawn points and AI paths stay valid).
    component.set_collision_profile_name("BlockAll" if collides else "NoCollision")
    component.set_editor_property("can_ever_affect_navigation", False)
    component.set_editor_property("cast_shadow", True)
    return actor


def build_test_area(props, npc_bp):
    """Trees and grass around the dev spawn zone, and the test NPC beside it. Engine shapes only: our own, committed."""
    removed = 0
    for actor in actors_sub.get_all_level_actors():
        if actor.actor_has_tag(AREA_TAG):
            actors_sub.destroy_actor(actor)
            removed += 1
    zx, zy = ZONE_LOCATION.x, ZONE_LOCATION.y
    trees = 0
    for index, (dx, dy, round_canopy) in enumerate(TREES):
        x, y = zx + dx, zy + dy
        place_shape(f"Tree_{index}_Trunk", CYLINDER, props["Bark"], (x, y, 100.0), (0.35, 0.35, 2.0), True)
        if round_canopy:
            place_shape(f"Tree_{index}_Canopy", SPHERE, props["Leaves"], (x, y, 300.0), (2.0, 2.0, 1.8), False)
        else:
            place_shape(f"Tree_{index}_Canopy", CONE, props["LeavesDark"], (x, y, 330.0), (2.2, 2.2, 2.6), False)
        trees += 1
    # Grass tufts on a golden-angle spiral (even spread, no randomness to log): three thin cones each.
    tufts = 0
    for index in range(GRASS_TUFTS):
        angle = index * 2.39996
        radius = GRASS_RADIUS * math.sqrt((index + 0.5) / GRASS_TUFTS)
        cx, cy = zx + radius * math.cos(angle), zy + radius * math.sin(angle)
        if abs(cx) > FLOOR_HALF - 50.0 or abs(cy) > FLOOR_HALF - 50.0:
            continue
        for blade, (ox, oy, height) in enumerate(((0.0, 0.0, 0.35), (12.0, 8.0, 0.28), (-10.0, 10.0, 0.25))):
            place_shape(f"Grass_{index}_{blade}", CONE, props["Grass"], (cx + ox, cy + oy, height * 50.0), (0.12, 0.12, height), False)
        tufts += 1
    npc = spawn_tagged(npc_bp.generated_class(), "Npc_TestArea", NPC_LOCATION, unreal.Rotator(0, 0, NPC_YAW))
    log(f"test area: {trees} trees, {tufts} grass tufts, the NPC at {NPC_LOCATION.x:.0f}, {NPC_LOCATION.y:.0f} "
        f"(removed {removed} actors of the previous run)")
    return npc


def main():
    result = "OK"
    # PT_M2S4_ONLY=creature_material (or spawn_table, prop_material) rebuilds that asset alone (no level changes).
    only = os.environ.get("PT_M2S4_ONLY")
    builders = {"creature_material": (CREATURE_MATERIAL, build_creature_material), "spawn_table": (SPAWN_TABLE, build_spawn_table),
                "prop_material": (PROP_MATERIAL, build_prop_material)}
    if only in builders:
        try:
            path, build = builders[only]
            build()
            if not eal.does_asset_exist(path):
                raise StageFailed(f"{path} was not written")
        except StageFailed as failure:
            error(str(failure))
            result = "FAILED"
        log(f"RESULT: {result}")
        return
    try:
        eal.make_directory(MATERIAL_DIR)
        build_creature_material()
        ring_bp = build_ring_blueprint(build_ring_material())
        wire_controller(ring_bp)
        eal.make_directory(SPAWN_DIR)
        table = build_spawn_table()
        place_zone(table)
        eal.make_directory(PROP_DIR)
        props = build_prop_instances(build_prop_material())
        dress_interactables(props)
        build_test_area(props, build_npc_blueprint(props))
        if not level_sub.save_current_level():
            raise StageFailed(f"could not save {MAP_PATH}")
        for path in (CREATURE_MATERIAL, RING_MATERIAL, RING_BP, SPAWN_TABLE, PROP_MATERIAL, NPC_BP):
            if not eal.does_asset_exist(path):
                raise StageFailed(f"{path} was not written")
    except StageFailed as failure:
        error(str(failure))
        result = "FAILED"
    log(f"RESULT: {result}")


main()
